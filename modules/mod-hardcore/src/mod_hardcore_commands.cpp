// SPDX-License-Identifier: GPL-2.0-or-later
// mod-hardcore: the commands, the hardcore chat, the GM commands that would kill a hardcore
// character, .pinfo and a lost socket.
#include "mod_hardcore_internal.h"
#include "Language.h"
#include "SocialMgr.h"
#include <cctype>
#include <limits>
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace mod_hardcore
{
    namespace
    {
        // the chat type the client sends for the hardcore chat
        constexpr uint32 CHAT_MSG_HARDCORE_CHANNEL = 0x5E;
        // `characters`.`extra_flags`: the hardcore chat is off
        constexpr uint32 EXTRA_FLAG_HC_CHAT_OFF = 0x1000;

        bool IsHcChatOn(Player const* player)
        {
            return !player->HasExtraFlag(EXTRA_FLAG_HC_CHAT_OFF);
        }

        char const* StatusName(uint8 status)
        {
            switch (status)
            {
                case HARDCORE_STATUS_NONE:     return "None";
                case HARDCORE_STATUS_ALIVE:    return "Alive";
                case HARDCORE_STATUS_IMMORTAL: return "Immortal";
                case HARDCORE_STATUS_DEAD:     return "Dead";
                case HARDCORE_STATUS_INFERNO:  return "HC60";
            }
            return "Unknown";
        }

        // ChatHandler::ExtractInt32
        bool ExtractInt32(char** args, int32& val)
        {
            if (!*args || !**args)
                return false;

            char* tail = *args;
            long valRaw = strtol(*args, &tail, 10);
            if (tail != *args && isWhiteSpace(*tail))
                *(tail++) = '\0';
            else if (tail && *tail)
                return false;

            if (valRaw < std::numeric_limits<int32>::min() || valRaw > std::numeric_limits<int32>::max())
                return false;

            val = int32(valRaw);
            *args = tail;
            return true;
        }

        // ChatHandler::SetSentErrorMessage is protected; its member pointer is reachable through a derived class
        struct ChatAccess : ChatHandler
        {
            static void MarkErrorSent(ChatHandler* handler)
            {
                void (ChatHandler::*mark)(bool) = &ChatAccess::SetSentErrorMessage;
                (handler->*mark)(true);
            }
        };

        // ChatHandler::GetSelectedPlayer: the selected player, the player itself without a selection
        Player* SelectedPlayer(ChatHandler* handler)
        {
            Player* self = handler->GetSession()->GetPlayer();
            ObjectGuid const guid = self->GetSelectionGuid();
            if (!guid)
                return self;
            return sObjectMgr.GetPlayer(guid);
        }

        // from which level on hardcore announcements are shown (in steps of ten)
        bool HandleHCMessages(ChatHandler* handler, char* args)
        {
            int32 minLevel = -1;
            if (!*args || !ExtractInt32(&args, minLevel))
            {
                handler->SendSysMessage("Syntax: .hcmessages <minlevel>");
                return false;
            }

            if (minLevel > 100 || minLevel <= 0)
            {
                handler->SendSysMessage("Enter a valid level.");
                return false;
            }

            minLevel = std::max(1, minLevel / 10 * 10);

            handler->PSendSysMessage("Minimum level for Hardcore messages is now: %d", minLevel);
            SetMessageLevel(handler->GetSession()->GetPlayer(), minLevel);
            return true;
        }

        // the hardcore chat on or off
        bool HandleHCChat(ChatHandler* handler, char* /*args*/)
        {
            Player* player = handler->GetSession()->GetPlayer();
            player->SetExtraFlag(EXTRA_FLAG_HC_CHAT_OFF, IsHcChatOn(player));
            handler->PSendSysMessage("HC Chat is now %s", IsHcChatOn(player) ? "on" : "off");
            return true;
        }

        // Inferno mode on or off for the selected player
        bool HandleToggleInferno(ChatHandler* handler, char* /*args*/)
        {
            Player* player = SelectedPlayer(handler);
            if (!player)
            {
                handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
                ChatAccess::MarkErrorSent(handler);
                return false;
            }

            bool const isInferno = IsHcInferno(player);
            ChangeStatus(player, isInferno ? (player->GetLevel() == PLAYER_MAX_LEVEL ? HARDCORE_STATUS_IMMORTAL : HARDCORE_STATUS_ALIVE) : HARDCORE_STATUS_INFERNO);
            handler->PSendSysMessage("Inferno mode is now %s", isInferno ? "OFF" : "ON");
            return true;
        }

        ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
        {
            ChatCommand c(name, sec, console, nullptr, help, nullptr);
            c.ModuleHandler = fn;
            return c;
        }

        class HardcoreCommands : public CommandScript
        {
        public:
            HardcoreCommands() : CommandScript("mod-hardcore_commands") {}
            std::vector<ChatCommand> GetCommands() const override
            {
                return {
                    Row("hcmessages", SEC_PLAYER, false, &HandleHCMessages, ""),
                    Row("hcchat", SEC_PLAYER, false, &HandleHCChat, ""),
                    Row("toggleinferno", SEC_DEVELOPER, false, &HandleToggleInferno, ""),
                };
            }
        };

        // the hardcore chat: to hardcore and Inferno characters and GMs who have it on and do not ignore the sender
        void OnChat(McmHookPlayerChatUnknownType* hook)
        {
            if (hook->type != CHAT_MSG_HARDCORE_CHANNEL)
                return;
            hook->handled = 1;

            Player* player = static_cast<Player*>(hook->player);
            WorldSession* self = player->GetSession();
            if (!IsHc(player) && !IsHcInferno(player) && self->GetSecurity() <= SEC_PLAYER)
            {
                self->SendNotification("You must be Hardcore to join this channel.");
                return;
            }

            WorldPacket data;
            ChatHandler::BuildChatPacket(data, ChatMsg(CHAT_MSG_HARDCORE_CHANNEL), hook->message, Language(hook->lang), player->GetChatTag(), player->GetObjectGuid(), player->GetName());
            for (auto const& itr : sWorld.GetAllSessions())
            {
                WorldSession* session = itr.second;
                if (!session)
                    continue;

                if (session == self)
                {
                    session->SendPacket(&data);
                    continue;
                }

                Player* other = session->GetPlayer();
                if (other && other->IsInWorld() && IsHcChatOn(other) &&
                    (IsHc(other) || IsHcInferno(other) || session->GetSecurity() > SEC_PLAYER) &&
                    !(other->GetSocial() && other->GetSocial()->HasIgnore(player->GetObjectGuid())))
                    session->SendPacket(&data);
            }
        }

        // a kick in a fight would kill a hardcore character; "force" after the name does it anyway
        void OnGmCommand(McmHookGmCommandTarget* hook)
        {
            Unit* target = static_cast<Unit*>(hook->target);
            if (!IsHc(target))
                return;

            char const* text = nullptr;
            std::string const command = hook->command ? hook->command : "";
            if (command == "kick")
            {
                if (!(hook->args && strstr(hook->args, "force")))
                    text = "Cannot kick a Hardcore Character.";
            }
            else if (command == "damage")
                text = "Cannot damage a Hardcore Character.";
            else if (command == "die")
                text = "Cannot kill a Hardcore Character.";
            else if (command == "fear")
                text = "Cannot fear a Hardcore Character.";

            if (!text)
                return;
            static_cast<ChatHandler*>(hook->handler)->SendSysMessage(text);
            hook->result = 1;
        }

        void OnPinfo(McmHookPinfoExtraLine* hook)
        {
            static_cast<ChatHandler*>(hook->handler)->PSendSysMessage("Hardcore status: %s", StatusName(StatusOfGuid(ObjectGuid(hook->target_guid).GetCounter())));
        }
    }

    void RegisterCommands()
    {
        McmWantHook(MCM_HOOK_PLAYER_CHAT_UNKNOWN_TYPE);
        McmWantHook(MCM_HOOK_GM_COMMAND_TARGET);
        McmWantHook(MCM_HOOK_PINFO_EXTRA_LINE);
        McmWantHook(MCM_HOOK_PLAYER_DISCONNECT_TIMER);
        new HardcoreCommands();
    }

    bool OnCommandsHook(uint32 id, McmHookArgs const* args)
    {
        switch (id)
        {
            case MCM_HOOK_PLAYER_CHAT_UNKNOWN_TYPE:
                if (auto* hook = HookArgs<McmHookPlayerChatUnknownType>(args))
                    OnChat(hook);
                return true;
            case MCM_HOOK_GM_COMMAND_TARGET:
                if (auto* hook = HookArgs<McmHookGmCommandTarget>(args))
                    OnGmCommand(hook);
                return true;
            case MCM_HOOK_PINFO_EXTRA_LINE:
                if (auto* hook = HookArgs<McmHookPinfoExtraLine>(args))
                    OnPinfo(hook);
                return true;
            case MCM_HOOK_PLAYER_DISCONNECT_TIMER:
                // a lost socket: a hardcore character leaves the world sooner
                if (auto* hook = HookArgs<McmHookPlayerDisconnectTimer>(args))
                    if (IsHc(static_cast<Player const*>(hook->player)))
                        hook->timer_ms = 10000;
                return true;
            default:
                return false;
        }
    }
}
