/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2011-2016 Nostalrius <https://nostalrius.org>
 * Copyright (C) 2016-2017 Elysium Project <https://elysium-project.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "CharacterCreation.h"
#include "Common.h"
#include "Database/DatabaseEnv.h"
#include "Database/DBCStores.h"
#include "SharedDefines.h"
#include "World.h"
#include "WorldSession.h"
#include "ObjectMgr.h"
#include "AccountMgr.h"
#include "Player.h"
#include "Util.h"
#include "Log.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"

// Synchronous character creation extracted from WorldSession::HandleCharCreateOpcode, as Tortoise did with its
// CharacterCreation.cpp: the same validation in the same order and the same response codes, so the packet handler
// becomes an adapter and a module (the bots' hire, seller account and random bots) creates a character without a
// client packet.
//
// Differences from the Tortoise file, each forced by this core:
//  - no IsFactionImbalanced / IncreaseActivePlayersCount: ObjectMgr has no faction balance here;
//  - no DeletePlayerNameFromCache on a stale name: this core's name check is GetPlayerGuidByName alone (as its handler);
//  - appearance validation (Player::ValidateAppearance) is kept: it is a step of this core's handler, Tortoise has none
//    (failure reason InvalidAppearance, appended to the enum);
//  - the character is written by Player::SaveNewPlayer (a direct row insert with the starting-item cache string, the
//    world mask, the tutorials and MasterPlayer), not by Player::Create + SaveToDB; outfitId is carried but unused,
//    as in this core's packet path;
//  - no SetCinematic / AT_LOGIN_FIRST / skip-cinematics modes (CONFIG_UINT32_SKIP_CINEMATICS does not exist here);
//  - the challenge mask reaches modules through MCM_HOOK_CHAR_CREATE_EXTRA (no PlayerVariables::PendingChallengeMask);
//  - no PLAYERHOOK_ON_CREATE and no sDBLogger.LogCharAction: neither is called from this core's packet path either;
//  - the per-realm count limit and the realmcharacters row use the same SQL as the handler;
//  - the anticheat log severity stays CHEAT_ACTION_LOG (the adapter in CharacterHandler.cpp).

namespace CharacterCreation
{
    CharacterCreateOutcome CreateCharacter(uint32 accountId, CharacterCreateInfo const& info)
    {
        CharacterCreateOutcome outcome;

        if (!accountId)
        {
            outcome.result = uint8(CHAR_CREATE_ERROR);
            return outcome;
        }

        AccountTypes const sec = sAccountMgr.GetSecurity(accountId);
        std::string const effectiveIP = info.remoteAddress.empty() ? std::string("127.0.0.1") : info.remoteAddress;

        if (sec == SEC_PLAYER)
        {
            if (uint32 mask = sWorld.getConfig(CONFIG_UINT32_CHARACTERS_CREATING_DISABLED))
            {
                bool disabled = false;

                Team team = Player::TeamForRace(info.race);
                switch (team)
                {
                    case ALLIANCE:
                        disabled = mask & (1 << 0);
                        break;
                    case HORDE:
                        disabled = mask & (1 << 1);
                        break;
                }

                if (disabled)
                {
                    outcome.result = uint8(CHAR_CREATE_DISABLED);
                    return outcome;
                }
            }
        }

        ChrClassesEntry const* classEntry = sChrClassesStore.LookupEntry(info.class_);
        ChrRacesEntry const* raceEntry = sChrRacesStore.LookupEntry(info.race);

        if (!classEntry || !raceEntry)
        {
            outcome.result = uint8(CHAR_CREATE_FAILED);
            outcome.failureReason = CharacterCreateFailureReason::InvalidClassOrRace;
            return outcome;
        }

        if (raceEntry->HasFlag(CHRRACES_FLAGS_NOT_PLAYABLE))
        {
            outcome.result = uint8(CHAR_CREATE_DISABLED);
            outcome.failureReason = CharacterCreateFailureReason::NonPlayableRace;
            return outcome;
        }

        if (!Player::ValidateAppearance(info.race, info.gender, info.hairStyle, info.hairColor, info.face, info.facialHair, info.skin))
        {
            outcome.result = uint8(CHAR_CREATE_FAILED);
            outcome.failureReason = CharacterCreateFailureReason::InvalidAppearance;
            return outcome;
        }

        std::string safeName = info.name;

        // prevent character creating with invalid name
        if (!normalizePlayerName(safeName))
        {
            outcome.result = uint8(CHAR_NAME_NO_NAME);
            outcome.failureReason = CharacterCreateFailureReason::InvalidName;
            return outcome;
        }

        // check name limitations
        uint8 res = ObjectMgr::CheckPlayerName(safeName, true);
        if (res != CHAR_NAME_SUCCESS)
        {
            outcome.result = res;
            return outcome;
        }

        if (sec == SEC_PLAYER && sObjectMgr.IsReservedName(safeName))
        {
            outcome.result = uint8(CHAR_NAME_RESERVED);
            return outcome;
        }

        if (sObjectMgr.GetPlayerGuidByName(safeName))
        {
            outcome.result = uint8(CHAR_CREATE_NAME_IN_USE);
            return outcome;
        }

        uint32 charCount = info.currentRealmCharacterCount;
        if (!info.currentRealmCharacterCountProvided)
        {
            // module caller: count synchronously, fail closed
            std::unique_ptr<QueryResult> countResult = CharacterDatabase.PQuery("SELECT COUNT(`guid`) FROM `characters` WHERE `account` = '%u'", accountId);
            if (!countResult)
            {
                outcome.result = uint8(CHAR_CREATE_ERROR);
                return outcome;
            }
            charCount = (*countResult)[0].GetUInt32();
        }

        if (charCount >= sWorld.getConfig(CONFIG_UINT32_CHARACTERS_PER_REALM))
        {
            outcome.result = uint8(CHAR_CREATE_SERVER_LIMIT);
            return outcome;
        }

        bool const allowTwoSideAccounts = !sWorld.IsPvPRealm() || sWorld.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_ACCOUNTS) || sec > SEC_PLAYER;

        if (!allowTwoSideAccounts)
        {
            std::vector<PlayerCacheData const*> characters;
            sObjectMgr.GetPlayerDataForAccount(accountId, characters);

            if (!characters.empty())
            {
                PlayerCacheData const* cData = characters.front();
                Team const team = Player::TeamForRace(info.race);

                uint8 const accRace = cData->uiRace;

                // need to check team only for first character
                if (accRace == 0 || Player::TeamForRace(accRace) != team)
                {
                    outcome.result = uint8(CHAR_CREATE_PVP_TEAMS_VIOLATION);
                    return outcome;
                }
            }
        }

        // transient session: not registered in World, no socket; SaveNewPlayer only reads the account id, the security
        // and the session's log identity from it
        WorldSession dummySession(accountId, nullptr, sec, 0, LOCALE_enUS, effectiveIP, 0, SessionTransport::Headless);

        uint32 const guidLow = sObjectMgr.GeneratePlayerLowGuid();
        if (!Player::SaveNewPlayer(&dummySession, guidLow, safeName, info.race, info.class_, info.gender, info.skin, info.face, info.hairStyle, info.hairColor, info.facialHair))
        {
            outcome.result = uint8(CHAR_CREATE_ERROR);
            return outcome;
        }

        outcome.newCharactersCount = charCount + 1;
        outcome.guid = ObjectGuid(HIGHGUID_PLAYER, guidLow);
        outcome.result = uint8(CHAR_CREATE_SUCCESS);

        LoginDatabase.PExecute("REPLACE INTO `realmcharacters` (`numchars`, `acctid`, `realmid`) VALUES (%u, %u, %u)", outcome.newCharactersCount, accountId, realmID);

        // MCM: modules learn the new character and the create-screen challenge mask (MCM_HOOK_CHAR_CREATE_EXTRA, Mcm/McmHooks.h)
        {
            McmHookCharCreateExtra mcmHook;
            mcmHook.size = sizeof(mcmHook);
            mcmHook.id = MCM_HOOK_CHAR_CREATE_EXTRA;
            mcmHook.account_id = accountId;
            mcmHook.guid_low = guidLow;
            mcmHook.challenge_mask = info.challengeMask;
            ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { script->OnMcmHook(mcmHook.id, &mcmHook); });
        }

        return outcome;
    }
}
