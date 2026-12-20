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
// Differences from the Tortoise file. Forced ones: this core does not have the thing.
//  - no IsFactionImbalanced / IncreaseActivePlayersCount: ObjectMgr has no faction balance in this core;
//  - no DeletePlayerNameFromCache on a stale name: this core's name check is GetPlayerGuidByName alone (as its handler);
//  - no SetCinematic / AT_LOGIN_FIRST / skip-cinematics modes: CONFIG_UINT32_SKIP_CINEMATICS does not exist here;
//  - no PlayerVariables::PendingChallengeMask: the challenge mask reaches modules through MCM_HOOK_CHAR_CREATE_EXTRA.
// Chosen ones (Player::Create exists in this core, Player.cpp:408, but is not used):
//  - the character is written by Player::SaveNewPlayer (a direct row insert with the starting-item cache string, the
//    world mask, the tutorials and MasterPlayer) to keep the existing packet path of this core unchanged;
//    outfitId is carried but unused, as in this core's packet path;
//  - PLAYERHOOK_ON_CREATE exists but is not called: SaveNewPlayer builds no Player object to hand to it, so module
//    code (the bots) gets no OnCreate for a character made this way;
//  - appearance validation (Player::ValidateAppearance) is kept: it is a step of this core's handler, Tortoise has
//    none (failure reason InvalidAppearance, appended to the enum);
//  - no sDBLogger.LogCharAction: this core's packet path does not call it either; the anticheat severity of the
//    adapter stays CHEAT_ACTION_LOG;
//  - the per-realm count limit and the realmcharacters row use the same SQL as the handler.
// Observable changes of the NORMAL client path against the handler before this extraction:
//  1. the client IP is carried (info.remoteAddress = GetRemoteAddress()) into the transient session, so LOG_CHAR and
//     logs_player keep the real address; a module caller without an address logs 127.0.0.1;
//  2. the account existence check (sAccountMgr.GetName) is new, as in Tortoise;
//  3. the tutorial flags of the real session are now written at its first SaveToDB, the transient session writes its own;
//  4. the security level comes from sAccountMgr.GetSecurity(accountId), no longer from the session;
//  5. failures of the count query and of SaveNewPlayer log an error line; Tortoise's other log lines are not ported;
//  6. the gender / player-info checks run inside SaveNewPlayer after GeneratePlayerLowGuid, so a failure there has
//     used a low guid;
//  7. the anticheat log is written after the response order was flipped to Tortoise's (decision first, log after);
//  8. m_charactersCount of the session is assigned directly from the outcome (CharacterHandler.cpp);
//  9. MCM_HOOK_CHAR_CREATE_EXTRA now also fires for module-created characters (mod-hardcore, mod-challenge-modes);
// 10. the faction switch has a default: label (Tortoise has none).
// Caveats: call from the world thread only. The database writes are queued until the transaction commits, they are not
// synchronous, the character count of a module caller comes from the player cache so back-to-back creates stay exact, and a just-created character must not be
// logged in through a headless session at once.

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

        // an unknown account id would leave a security entry and a character row behind (Tortoise checks the same)
        {
            std::string accountName;
            if (!sAccountMgr.GetName(accountId, accountName))
            {
                sLog.outError("CharacterCreation: account %u does not exist, character '%s' not created", accountId, info.name.c_str());
                outcome.result = uint8(CHAR_CREATE_ERROR);
                return outcome;
            }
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
                    default:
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
            // module caller: count from the player cache. SaveNewPlayer inserts every new character into the cache at once,
            // while its rows are queued in a transaction: a COUNT on `characters` does not see a character created a moment
            // ago and let back-to-back creates write a stale numchars (devops-1454: 2 instead of 4).
            std::vector<PlayerCacheData const*> accountCharacters;
            sObjectMgr.GetPlayerDataForAccount(accountId, accountCharacters);
            charCount = uint32(accountCharacters.size());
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
            sLog.outError("CharacterCreation: SaveNewPlayer failed for '%s' on account %u (guid %u was generated)", safeName.c_str(), accountId, guidLow);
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
