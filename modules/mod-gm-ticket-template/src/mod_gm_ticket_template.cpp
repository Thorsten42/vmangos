// SPDX-License-Identifier: GPL-2.0-or-later
// GM ticket templates: a GM's addon asks "GM_ADDON ... GET_TEMPLATES" on guild chat and gets the rows of `gm_ticket_template` back.
// Reply: GM_ADDON\ttickets;;start, one GM_ADDON\ttickets;;<id>;;<name>;;<text> per row, GM_ADDON\ttickets;;end. `.tickettemplates reload` rereads the table.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "WorldSession.h"
#include <cstring>
#include <memory>

#include <map>
#include <string>

namespace
{
    std::map<uint32, std::pair<std::string, std::string>> g_templates;

    void Load()
    {
        g_templates.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `id`, `name`, `text` FROM `gm_ticket_template`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            g_templates[fields[0].GetUInt32()] = { fields[1].GetCppString(), fields[2].GetCppString() };
        } while (result->NextRow());
        sLog.outString("Loaded %u GM ticket templates.", uint32(g_templates.size()));
    }

    void SendAddon(Player* player, std::string const& message)
    {
        WorldPacket data;
        std::string text = "GM_ADDON\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    bool HandleReload(ChatHandler* handler, char* /*args*/)
    {
        Load();
        handler->PSendSysMessage("GM ticket templates reloaded: %u.", uint32(g_templates.size()));
        return true;
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class ModGmTicketTemplateWorld : public WorldScript
    {
    public:
        ModGmTicketTemplateWorld() : WorldScript("mod-gm-ticket-template_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };

    class ModGmTicketTemplatePlayer : public PlayerScript
    {
    public:
        ModGmTicketTemplatePlayer() : PlayerScript("mod-gm-ticket-template_player", { PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            if (!from || !from->GetSession() || from->GetSession()->GetSecurity() <= SEC_PLAYER)
                return false;
            if (!strstr(msg.c_str(), "GM_ADDON") || !strstr(msg.c_str(), "GET_TEMPLATES"))
                return false;
            SendAddon(from, "tickets;;start");
            for (auto const& itr : g_templates)
                SendAddon(from, "tickets;;" + std::to_string(itr.first) + ";;" + itr.second.first + ";;" + itr.second.second);
            SendAddon(from, "tickets;;end");
            return true;
        }
    };

    class ModGmTicketTemplateCommands : public CommandScript
    {
    public:
        ModGmTicketTemplateCommands() : CommandScript("mod-gm-ticket-template_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand sub[] = { Row("reload", SEC_ADMINISTRATOR, true, &HandleReload, "Syntax: .tickettemplates reload"), End() };
            static ChatCommand top[] = { ChatCommand("tickettemplates", SEC_ADMINISTRATOR, true, nullptr, "", sub), End() };
            return { top[0] };
        }
    };
}

void Addmod_gm_ticket_templateScripts()
{
    new ModGmTicketTemplateWorld();
    new ModGmTicketTemplatePlayer();
    new ModGmTicketTemplateCommands();
}
