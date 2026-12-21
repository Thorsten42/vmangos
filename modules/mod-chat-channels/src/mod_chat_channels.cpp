// SPDX-License-Identifier: GPL-2.0-or-later
// Chat channels from the world database (`chat_channels`) instead of ChatChannels.dbc: answers the core's channel lookups first
// (McmRegisterChannelLookup); the id 27 "World" channel exists only here.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include "Database/DBCStructure.h"
#include <memory>

#include <map>
#include <string>

namespace
{
    struct Channel
    {
        ChatChannelsEntry entry;
        std::string names[8];
        std::string shortcuts[8];
    };

    std::map<uint32, Channel> g_channels;    // node addresses stay valid: the entries are handed to the core

    ChatChannelsEntry const* ById(uint32 id)
    {
        auto itr = g_channels.find(id);
        return itr != g_channels.end() ? &itr->second.entry : nullptr;
    }

    ChatChannelsEntry const* ByName(std::string const& name)
    {
        for (auto const& itr : g_channels)
        {
            for (std::string const& pattern : itr.second.names)
            {
                if (pattern.empty())
                    continue;
                std::size_t marker = pattern.find("%s");
                if (marker == std::string::npos)
                {
                    if (pattern == name)
                        return &itr.second.entry;
                    continue;
                }
                std::string prefix = pattern.substr(0, marker);
                std::string suffix = pattern.substr(marker + 2);
                if (name.size() < prefix.size() + suffix.size())
                    continue;
                if (name.compare(0, prefix.size(), prefix) == 0 && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
                    return &itr.second.entry;
            }
            for (std::string const& shortcut : itr.second.shortcuts)
                if (!shortcut.empty() && shortcut == name)
                    return &itr.second.entry;
        }
        return nullptr;
    }

    void Load()
    {
        g_channels.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query(
            "SELECT `id`, `flags`, `name`, `name_loc1`, `name_loc2`, `name_loc3`, `name_loc4`, `name_loc5`, `name_loc6`, `name_loc7`, "
            "`shortcut`, `shortcut_loc1`, `shortcut_loc2`, `shortcut_loc3`, `shortcut_loc4`, `shortcut_loc5`, `shortcut_loc6`, `shortcut_loc7` FROM `chat_channels`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            Channel& c = g_channels[fields[0].GetUInt32()];
            c.entry.ChannelID = fields[0].GetUInt32();
            c.entry.flags = fields[1].GetUInt32();
            for (int i = 0; i < 8; ++i)
            {
                c.names[i] = fields[2 + i].GetCppString();
                c.shortcuts[i] = fields[10 + i].GetCppString();
                c.entry.pattern[i] = const_cast<char*>(c.names[i].c_str());
            }
        } while (result->NextRow());
        McmRegisterChannelLookup(&ById, &ByName);
        sLog.outString("Loaded %u chat channels.", uint32(g_channels.size()));
    }

    class ModChatChannelsWorld : public WorldScript
    {
    public:
        ModChatChannelsWorld() : WorldScript("mod-chat-channels_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_chat_channelsScripts()
{
    new ModChatChannelsWorld();
}
