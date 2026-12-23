// SPDX-License-Identifier: GPL-2.0-or-later
// Requests of the 1.18.1 client's own addons that no other module answers. They arrive as addon messages
// "<prefix>\t<request>" in guild, party or raid chat (PLAYERHOOK_ON_ADDON_MESSAGE); a request that is answered here is
// not passed on to the guild or group.
//   TW_TIME                                 the client's clock asks for the server's time
//   TW_UI\tREQUEST_PLAYER_CHALLENGES;<guid> the target frame and tooltip ask for a nearby player's leveling challenges
//   TW_CHAT_MSG_WHISPER<Name>\t<text>       an addon message for one player (talents, transmogs, spell tooltips)
//   TWT_UDTSv4...                           the TWThreat addon asks for the threat list of the selected elite
// Ported from Thorsten42/vmangos (tortoise-1181), where they are core code; the behaviour is TortoiseWoW's.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "WorldSession.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Group.h"
#include "ThreatManager.h"
#include "HostileRefManager.h"
#include "Config/Config.h"
#include "../../mod-challenge-modes/src/mod_challenge_modes_api.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

namespace mod_tortoise_client
{
    // Whether an addon message "<prefix>\t<request>" has this prefix. Only the prefix names the addon: the request of
    // another one may hold any of the names.
    bool HasAddonPrefix(std::string const& msg, char const* prefix)
    {
        size_t const length = strlen(prefix);
        return msg.compare(0, length, prefix) == 0 && (msg.size() == length || msg[length] == '\t');
    }

    // TortoiseWoW's Player::SendAddonMessage: "PREFIX\tmessage" as a guild chat line in the addon language, from the
    // player itself or from another one.
    void SendAddonMessage(Player* to, std::string const& prefix, std::string const& message, Player* from = nullptr)
    {
        if (!from)
            from = to;
        WorldPacket data;
        std::string const text = prefix + "\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, from->GetChatTag(), from->GetObjectGuid(), from->GetName());
        to->GetSession()->SendPacket(&data);
    }

    // "TW_TIME\t<hour>:<minute>": the client shows the difference to its local clock.
    void SendServerTime(Player* player)
    {
        time_t const now = time(nullptr);
        tm local;
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        char text[8];
        snprintf(text, sizeof(text), "%02d:%02d", local.tm_hour, local.tm_min);
        SendAddonMessage(player, "TW_TIME", text);
    }

    // "TW_UI\tREQUEST_PLAYER_CHALLENGES;<guid>" with the guid as the client writes it. The answer is
    // "RESPONSE_PLAYER_CHALLENGES\t<guid>:<mask>", one bit per challenge in the client's order
    // (Turtle_AvailableChallenges).
    void SendPlayerChallenges(Player* player, std::string const& msg)
    {
        static char const request[] = "TW_UI\tREQUEST_PLAYER_CHALLENGES;";
        if (msg.compare(0, sizeof(request) - 1, request) != 0)
            return;

        std::string const guidText = msg.substr(sizeof(request) - 1);
        char* end = nullptr;
        uint64 const rawGuid = strtoull(guidText.c_str(), &end, 16);
        if (guidText.empty() || *end != '\0')
            return;

        Player* target = player->GetMap()->GetPlayer(ObjectGuid(rawGuid));
        if (!target || !target->IsVisibleGloballyFor(player))
            return;

        static Challenges const clientOrder[] =
        {
            CHALLENGE_SLOW_AND_STEADY, CHALLENGE_EXHAUSTION_MODE, CHALLENGE_WAR_MODE, CHALLENGE_HARDCORE,
            CHALLENGE_VAGRANT_MODE, CHALLENGE_BOARING_MODE, CHALLENGE_LUNATIC, CHALLENGE_CRAFTMASTER,
            CHALLENGE_BREWMASTER, CHALLENGE_HEROIC,
        };
        uint32 mask = 0;
        for (uint32 i = 0; i < sizeof(clientOrder) / sizeof(clientOrder[0]); ++i)
            if (HasChallenge(target, clientOrder[i]))
                mask |= 1 << i;
        SendAddonMessage(player, "RESPONSE_PLAYER_CHALLENGES", guidText + ':' + std::to_string(mask));
    }

    // "TW_CHAT_MSG_WHISPER<Name>\t<text>" reaches Name alone, as "TW_CHAT_MSG_WHISPER\t\t<text>" from this player. The
    // client asks another one for its talents, its transmogs or the tooltip of a linked spell this way, and that
    // client answers the same way. A player the sender cannot see (an invisible game master) is not found.
    void SendAddonWhisper(Player* player, std::string const& msg, size_t prefixLength)
    {
        size_t const nameEnd = msg.find('>', prefixLength);
        if (nameEnd == std::string::npos || nameEnd == prefixLength || nameEnd + 1 == msg.size())
        {
            SendAddonMessage(player, "TW_CHAT_MSG_WHISPER", "SyntaxError:WrongDestination");
            return;
        }

        std::string to = msg.substr(prefixLength, nameEnd - prefixLength);
        if (!normalizePlayerName(to))
            return;

        Player* target = ObjectAccessor::FindPlayerByName(to.c_str());
        if (target && target->GetSession() && target->IsVisibleGloballyFor(player))
            SendAddonMessage(target, "TW_CHAT_MSG_WHISPER", msg.substr(nameEnd + 1), player);
        else
            SendAddonMessage(player, "TW_CHAT_MSG_WHISPER", "Error:CantFindPlayer:" + to);
    }

    // The threat list of an elite in combat for the TWThreat addon: "TWT \tTWTv4=<name>:<tanking>:<threat>:<percent>:
    // <melee>;..." with at most `limit` rows (the requester's own row always among them), and in tank mode
    // "#TMTv1=<creature>:<guid>:<next in line>:<percent>;..." for the creatures around the requester that attack it.
    // The answer goes to the requester alone, as a party or raid addon message.
    void SendDetailedThreatSituation(Creature* creature, Player* requester, int limit, bool tankMode)
    {
        if (!creature || !creature->IsInCombat() || !creature->IsElite() || !creature->IsAlive() || !creature->CanHaveThreatList())
            return;
        if (!requester->IsAlive() || !requester->GetGroup())
            return;

        ThreatManager& threatManager = creature->GetThreatManager();
        Unit* tank = threatManager.getHostileTarget();
        if (!tank || threatManager.isThreatListEmpty())
            return;

        int const tankThreat = int(std::round(threatManager.getThreat(tank)));
        if (tankThreat <= 0)
            return;

        auto percentOf = [](float threat, int aggroThreat, bool melee)
        {
            float percent = threat * 100 / (aggroThreat * (melee ? 1.1f : 1.3f));
            percent = float(int(percent * 10 + .5f)) / 10;
            return std::min(percent, 100.0f);
        };

        ThreatList const& threatList = threatManager.getThreatList();

        // The requester's place; past the end of the list it counts as the last.
        int myPos = -1;
        for (HostileReference* ref : threatList)
        {
            ++myPos;
            if (ref->getTarget() == requester)
                break;
        }

        std::string message = "TWTv4=";
        int position = -1;
        for (HostileReference* ref : threatList)
        {
            ++position;
            if (myPos < limit && position >= limit)
                continue;
            if (myPos >= limit && position > limit - 2 && position != myPos)
                continue;

            int const threat = int(std::round(ref->getThreat()));
            if (threat <= 0)
                continue;

            Unit* target = ref->getTarget();
            bool const tanking = target == tank;
            bool const melee = creature->CanReachWithMeleeAutoAttack(target);
            float const percent = tanking ? 100.0f : percentOf(float(threat), tankThreat, melee);

            message += target->GetName();
            message += ':' + std::to_string(int(tanking));
            message += ':' + std::to_string(threat);
            message += ':' + std::to_string(percent);
            message += ':' + std::to_string(int(melee));
            message += ';';
        }

        if (message.length() > 3096)
            return;
        message.pop_back(); // the last row separator, or the '=' of an empty list as on TortoiseWoW

        if (tankMode)
        {
            // The creatures that have the requester on their threat list and stand within 5 yards of it.
            std::vector<Creature*> nearCreatures;
            for (HostileReference* ref = requester->GetHostileRefManager().getFirst(); ref; ref = ref->next())
            {
                Unit* owner = ref->getSourceUnit();
                if (owner && owner->IsCreature() && owner->IsAlive() && owner->IsWithinDistInMap(requester, 5.0f))
                    nearCreatures.push_back(static_cast<Creature*>(owner));
            }

            std::vector<std::string> rows;
            if (nearCreatures.size() >= 2)
            {
                for (Creature* nearCreature : nearCreatures)
                {
                    if (rows.size() >= 5)
                        break;
                    if (!nearCreature->CanHaveThreatList() || !nearCreature->IsElite() || !nearCreature->IsInCombat())
                        continue;

                    ThreatManager& nearThreat = nearCreature->GetThreatManager();
                    if (nearThreat.getHostileTarget() != requester || nearThreat.isThreatListEmpty())
                        continue;

                    ThreatList const& nearList = nearThreat.getThreatList();
                    if (nearList.size() < 2)
                        continue;

                    // The one next in line: the first that is not the requester.
                    HostileReference* next = nearList.front();
                    if (next->getTarget() == requester)
                        next = *std::next(nearList.begin());

                    int const myThreat = int(std::round(nearThreat.getThreat(requester)));
                    if (myThreat <= 0)
                        continue;

                    bool const melee = nearCreature->CanReachWithMeleeAutoAttack(next->getTarget());
                    rows.push_back(std::string(nearCreature->GetName()) + ':' + std::to_string(nearCreature->GetGUIDLow()) + ':' +
                                   next->getTarget()->GetName() + ':' + std::to_string(percentOf(next->getThreat(), myThreat, melee)));
                }
            }

            if (rows.size() > 1)
            {
                message += "#TMTv1=";
                for (std::string const& row : rows)
                    message += row + ';';
                message.pop_back();
            }
        }

        if (message.length() > 3096)
            return;

        WorldPacket data;
        ChatHandler::BuildChatPacket(data, requester->GetGroup()->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY,
                                     ("TWT \t" + message).c_str(), LANG_ADDON, requester->GetChatTag(),
                                     requester->GetObjectGuid(), requester->GetName());
        requester->GetSession()->SendPacket(&data);
    }

    // "TWT_UDTSv4", "_TM" for tank mode, "limit=<n>" rows (4 by default, up to two digits as on TortoiseWoW).
    void HandleThreatRequest(Player* player, std::string const& msg)
    {
        if (player->IsGameMaster())
            return;

        int limit = 4;
        std::string::size_type const limitPos = msg.find("limit=");
        if (limitPos != std::string::npos)
        {
            std::string const digits = msg.substr(limitPos + 6, 2);
            if (digits.empty() || !isdigit(static_cast<unsigned char>(digits[0])))
                return;
            limit = atoi(digits.c_str());
        }
        if (limit <= 0 || limit > 15)
            return;

        Creature* creature = player->GetSelectedCreature();
        SendDetailedThreatSituation(creature, player, limit, msg.find("_TM") != std::string::npos);
    }

    class TortoiseClientPlayer : public PlayerScript
    {
    public:
        TortoiseClientPlayer() : PlayerScript("mod-tortoise-client_player", { PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        bool OnAddonMessage(Player* player, std::string const& msg) override
        {
            if (!player || !player->GetSession() || !player->IsInWorld() || msg.empty())
                return false;

            if (msg.compare(0, 10, "TWT_UDTSv4") == 0)
            {
                // only asked in party or raid chat, so only by a player in a group
                if (player->GetGroup())
                    HandleThreatRequest(player, msg);
                return true;
            }
            if (HasAddonPrefix(msg, "TW_TIME"))
            {
                SendServerTime(player);
                return true;
            }
            if (HasAddonPrefix(msg, "TW_UI"))
            {
                SendPlayerChallenges(player, msg);
                return true;
            }
            static char const whisperPrefix[] = "TW_CHAT_MSG_WHISPER<";
            if (msg.compare(0, sizeof(whisperPrefix) - 1, whisperPrefix) == 0)
            {
                SendAddonWhisper(player, msg, sizeof(whisperPrefix) - 1);
                return true;
            }
            return false;
        }
    };

    void RegisterAddonRequests()
    {
        new TortoiseClientPlayer();
    }
}
