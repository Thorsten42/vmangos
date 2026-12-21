// SPDX-License-Identifier: GPL-2.0-or-later
// Phase quests: a creature or gameobject listed in `creature_phase_quest` / `gameobject_phase_quest` stays hidden from a player until
// that player has been rewarded the quest (Tortoise had this as phase_quest_id on the templates). The core asks the visibility filter
// whenever it decides what a player sees; a player's view is refreshed the next time he moves or an object enters his range.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include <memory>

#include <unordered_map>

namespace
{
    std::unordered_map<uint32, uint32> g_creatures;
    std::unordered_map<uint32, uint32> g_objects;

    void Fill(std::unordered_map<uint32, uint32>& map, char const* table)
    {
        map.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.PQuery("SELECT `entry`, `quest_id` FROM `%s`", table));
        if (!result)
            return;
        do
        {
            Field* f = result->Fetch();
            map[f[0].GetUInt32()] = f[1].GetUInt32();
        } while (result->NextRow());
        sLog.outString("Loaded %u %s rows.", uint32(map.size()), table);
    }

    bool Visible(WorldObject const* object, Player const* viewer)
    {
        if (!object || !viewer || viewer->IsGameMaster())
            return true;
        std::unordered_map<uint32, uint32> const& map = object->IsCreature() ? g_creatures : g_objects;
        uint32 entry = object->GetEntry();
        auto itr = map.find(entry);
        if (itr == map.end())
            return true;
        return viewer->GetQuestRewardStatus(itr->second);
    }

    class PhaseWorld : public WorldScript
    {
    public:
        PhaseWorld() : WorldScript("mod-phase-quest_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override
        {
            Fill(g_creatures, "creature_phase_quest");
            Fill(g_objects, "gameobject_phase_quest");
        }
    };
}

void Addmod_phase_questScripts()
{
    new PhaseWorld();
    McmRegisterVisibilityFilter(&Visible);
}
