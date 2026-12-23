// SPDX-License-Identifier: GPL-2.0-or-later
// What the 1.18.1 client and its addons ask of the server and no other module answers, part 1: chat commands of
// TortoiseWoW that the core does not have (part 2, the addon requests, is mod_tortoise_client_addons.cpp):
//   .queststatuses              the quests the character has turned in, for the 1.18.1 client's addons
//   .radio <station>            the client's Everlook Broadcasting Co. stations
//   .account email <old> <new> <new>   a player changes the account's email address
//   .guild leader [name]        a game master makes a character the leader of its guild
// Ported from Thorsten42/vmangos (tortoise-1181), where they are core commands; the behaviour is TortoiseWoW's.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "WorldSession.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "Language.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Config/Config.h"
#include <algorithm>
#include <cctype>
#include <memory>
#include <string>

namespace mod_tortoise_client
{
    void RegisterAddonRequests();   // mod_tortoise_client_addons.cpp

    // The next word of the argument text, or an empty string at its end. The core's own argument helpers are not
    // reachable from a module.
    std::string NextWord(char*& args)
    {
        if (!args)
            return std::string();
        while (*args == ' ')
            ++args;
        char* const start = args;
        while (*args && *args != ' ')
            ++args;
        return std::string(start, args);
    }

    // TortoiseWoW's Player::SendAddonMessage: "PREFIX\tmessage" as a guild chat line in the addon language.
    void SendAddonMessage(Player* player, std::string const& prefix, std::string const& message)
    {
        WorldPacket data;
        std::string const text = prefix + "\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    // The quests the character has turned in (the 1.12 protocol has no such list). The answer is addon messages
    // "TWQUEST\t<id> <id> ...": one each time the text reaches 2000 characters, then the rest. The addons take a
    // message shorter than that as the end of the list, so the last one is sent even when it is empty. A repeatable
    // quest is not in the list: rewarding it sets its status back to none.
    bool HandleQuestStatuses(ChatHandler* handler, char* /*args*/)
    {
        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!player)
            return false;

        size_t const maxMessageSize = 2000;
        std::string msg;
        msg.reserve(maxMessageSize + 16);
        for (auto const& itr : player->GetQuestStatusMap())
        {
            QuestStatusData const& status = itr.second;
            if (!status.m_rewarded || status.m_status == QUEST_STATUS_NONE || status.uState == QUEST_DELETED)
                continue;

            msg += std::to_string(itr.first);
            msg += ' ';
            if (msg.length() >= maxMessageSize)
            {
                SendAddonMessage(player, "TWQUEST", msg);
                msg.clear();
            }
        }
        SendAddonMessage(player, "TWQUEST", msg);
        return true;
    }

    // The client's radio (a minimap button) tunes in with ".radio <station>"; the station is music of the client that
    // only this player hears.
    bool HandleRadio(ChatHandler* handler, char* args)
    {
        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!player)
            return false;

        std::string const station = NextWord(args);
        if (station == "1")
            player->PlayDirectMusic(60401, player);
        else if (station == "2")
            player->PlayDirectMusic(60423, player);
        else
            return false;
        return true;
    }

    // ".account email <old> <new> <new>": the old address has to match (case aside), the new one is given twice.
    // Whether the address counts as verified does not change.
    bool HandleAccountEmail(ChatHandler* handler, char* args)
    {
        if (!handler->GetSession())
            return false;
        std::string const oldEmail = NextWord(args);
        std::string newEmail = NextWord(args);
        std::string const repeat = NextWord(args);
        if (oldEmail.empty() || newEmail.empty() || repeat.empty())
            return false;

        auto sameAddress = [](std::string a, std::string b)
        {
            std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            return a == b;
        };

        char const* error = nullptr;
        if (newEmail != repeat)
            error = "Email confirmation doesn't match.";
        else if (sameAddress(oldEmail, newEmail))
            error = "New email must be different than old.";
        else if (newEmail.find('@') == std::string::npos || newEmail.size() > 254)
            error = "New email is not valid.";
        else
        {
            std::unique_ptr<QueryResult> result(LoginDatabase.PQuery("SELECT `email` FROM `account` WHERE `id` = %u", handler->GetSession()->GetAccountId()));
            if (!result || !sameAddress(result->Fetch()[0].GetCppString(), oldEmail))
                error = "Old email doesn't match.";
        }

        if (error)
        {
            handler->SendSysMessage(error);
            return true;        // the error is told; false would add the syntax help
        }

        LoginDatabase.escape_string(newEmail);
        LoginDatabase.PExecute("UPDATE `account` SET `email` = '%s' WHERE `id` = %u", newEmail.c_str(), handler->GetSession()->GetAccountId());
        handler->SendSysMessage("Email changed.");
        return true;
    }

    // ".guild leader [name]": the named character, else the selected player, becomes the leader of its guild; the old
    // leader becomes an officer.
    bool HandleGuildLeader(ChatHandler* handler, char* args)
    {
        std::string name = NextWord(args);
        ObjectGuid targetGuid;
        Player* target = nullptr;
        if (!name.empty())
        {
            if (!normalizePlayerName(name))
                return false;
            target = ObjectAccessor::FindPlayerByName(name.c_str());
            targetGuid = target ? target->GetObjectGuid() : sObjectMgr.GetPlayerGuidByName(name);
        }
        else if (handler->GetSession())
        {
            if (Player* self = handler->GetSession()->GetPlayer())
                target = ObjectAccessor::FindPlayer(self->GetSelectionGuid());
            if (target)
            {
                targetGuid = target->GetObjectGuid();
                name = target->GetName();
            }
        }
        if (targetGuid.IsEmpty())
        {
            handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
            return true;
        }

        uint32 const guildId = target ? target->GetGuildId() : Player::GetGuildIdFromDB(targetGuid);
        Guild* guild = guildId ? sGuildMgr.GetGuildById(guildId) : nullptr;
        MemberSlot* newLeader = guild ? guild->GetMemberSlot(targetGuid) : nullptr;
        if (!newLeader)
        {
            handler->SendSysMessage(LANG_GUILD_NOT_FOUND);
            return true;
        }
        if (guild->GetLeaderGuid() == targetGuid)
        {
            handler->SendSysMessage("Player is already the guild leader.");
            return true;
        }

        MemberSlot* oldLeader = guild->GetMemberSlot(guild->GetLeaderGuid());
        guild->SetLeader(targetGuid);
        if (oldLeader)
        {
            oldLeader->ChangeRank(GR_OFFICER);
            guild->BroadcastEvent(GE_LEADER_CHANGED, oldLeader->Name.c_str(), newLeader->Name.c_str());
        }

        handler->PSendSysMessage("Leader of \"%s\" changed to %s.", guild->GetName().c_str(), name.c_str());
        return true;
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class TortoiseCommands : public CommandScript
    {
    public:
        TortoiseCommands() : CommandScript("mod-tortoise-client_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            // parents that only carry subcommands join the core's command of the same name
            static ChatCommand account[] = {
                Row("email", SEC_PLAYER, false, &HandleAccountEmail, "Syntax: .account email $old $new $new\nChanges the email address of your account. The old address has to match, the new one is given twice."),
                End() };
            static ChatCommand guild[] = {
                Row("leader", SEC_DEVELOPER, true, &HandleGuildLeader, "Syntax: .guild leader [$name]\nMakes the character (named, else selected) the leader of its guild. The old leader becomes an officer."),
                End() };
            return {
                Row("queststatuses", SEC_PLAYER, false, &HandleQuestStatuses, "Syntax: .queststatuses\nSends the quests your character has turned in to the client's addons."),
                Row("radio", SEC_PLAYER, false, &HandleRadio, "Syntax: .radio #station\nPlays station 1 or 2 of the Everlook Broadcasting Co. for you alone."),
                ChatCommand("account", SEC_PLAYER, true, nullptr, "", account),
                ChatCommand("guild", SEC_GAMEMASTER, true, nullptr, "", guild),
            };
        }
    };
}

void Addmod_tortoise_clientScripts()
{
    if (!sConfig.GetBoolDefault("mod-tortoise-client.Enable", true))
    {
        sLog.outString("[mod-tortoise-client] disabled by mod-tortoise-client.Enable");
        return;
    }
    new mod_tortoise_client::TortoiseCommands();
    mod_tortoise_client::RegisterAddonRequests();
    sLog.outString("[mod-tortoise-client] .queststatuses, .radio, .account email, .guild leader and the addon requests TW_TIME, TW_UI, TW_CHAT_MSG_WHISPER, TWT_UDTSv4 registered");
}
