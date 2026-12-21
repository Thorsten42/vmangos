// SPDX-License-Identifier: GPL-2.0-or-later
// Per-area visibility distance from `dynamic_visibility_template`: each area's current distance starts at max_vis_distance, falls by
// one yard on a world tick longer than decrease_tick_diff ms and rises by one on a tick shorter than increase_tick_diff ms, within
// [min, max]. Objects in an area with a row see that distance instead of the map's. Without rows nothing is registered.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include <algorithm>
#include <memory>

#include <atomic>
#include <unordered_map>

namespace
{
    struct AreaVisibility
    {
        uint32 minDistance;
        uint32 maxDistance;
        uint32 decreaseTickDiff;
        uint32 increaseTickDiff;
        std::atomic<float> current{ 0.0f }; // written by the world update, read by map threads
    };
    std::unordered_map<uint32, AreaVisibility> g_areas;

    float VisibilityDistance(WorldObject const* object, float mapDistance)
    {
        if (!object || g_areas.empty())
            return mapDistance;
        auto itr = g_areas.find(object->GetAreaId());
        return itr != g_areas.end() ? itr->second.current.load(std::memory_order_relaxed) : mapDistance;
    }

    void Load()
    {
        g_areas.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `area_id`, `min_vis_distance`, `max_vis_distance`, `decrease_tick_diff`, `increase_tick_diff` FROM `dynamic_visibility_template`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            AreaVisibility& a = g_areas[fields[0].GetUInt32()];
            a.minDistance = fields[1].GetUInt32();
            a.maxDistance = fields[2].GetUInt32();
            a.decreaseTickDiff = fields[3].GetUInt32();
            a.increaseTickDiff = fields[4].GetUInt32();
            a.current.store(float(a.maxDistance));
        } while (result->NextRow());
        sLog.outString("Loaded %u dynamic visibility areas.", uint32(g_areas.size()));
        if (!g_areas.empty())
            McmRegisterVisibilityDistance(&VisibilityDistance);
    }

    class ModDynamicVisibilityWorld : public WorldScript
    {
    public:
        ModDynamicVisibilityWorld() : WorldScript("mod-dynamic-visibility_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE, WORLDHOOK_ON_UPDATE }) {}

        void OnLoadCustomDatabaseTable() override { Load(); }

        void OnUpdate(uint32 diff) override
        {
            for (auto& itr : g_areas)
            {
                AreaVisibility& a = itr.second;
                if (diff > a.decreaseTickDiff)
                    a.current.store(std::max(float(a.minDistance), a.current.load() - 1.0f));
                else if (diff < a.increaseTickDiff)
                    a.current.store(std::min(float(a.maxDistance), a.current.load() + 1.0f));
            }
        }
    };
}

void Addmod_dynamic_visibilityScripts()
{
    new ModDynamicVisibilityWorld();
}
