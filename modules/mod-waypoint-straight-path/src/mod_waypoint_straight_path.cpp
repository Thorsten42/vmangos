// SPDX-License-Identifier: GPL-2.0-or-later
// Waypoint nodes that must be walked in a straight line (creature_movement.straight_path = 1): the module adds MOVE_STRAIGHT_PATH to the
// move options of those nodes (MCM_HOOK_WAYPOINT_MOVE_OPTIONS), so the spline skips the navmesh. Guid paths only (creature_movement).
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include "Movement/WaypointManager.h"
#include "Movement/MotionMaster.h"
#include <memory>

#include <set>
#include <utility>

namespace
{
    std::set<std::pair<uint32, uint32>> g_nodes;    // (creature guid, point - 1)

    void Load()
    {
        g_nodes.clear();
        std::unique_ptr<QueryResult> column(WorldDatabase.Query("SHOW COLUMNS FROM `creature_movement` LIKE 'straight_path'"));
        if (!column)
            return;
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `id`, `point` FROM `creature_movement` WHERE `straight_path` != 0 AND `point` > 0"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            g_nodes.insert({ fields[0].GetUInt32(), fields[1].GetUInt32() - 1 });
        } while (result->NextRow());
        sLog.outString("Loaded %u straight-path waypoints.", uint32(g_nodes.size()));
    }

    class ModWaypointStraightPathWorld : public WorldScript
    {
    public:
        ModWaypointStraightPathWorld() : WorldScript("mod-waypoint-straight-path_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}

        void OnLoadCustomDatabaseTable() override { Load(); }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_WAYPOINT_MOVE_OPTIONS || !args || args->size < sizeof(McmHookWaypointMoveOptions) || g_nodes.empty())
                return false;
            auto* hook = const_cast<McmHookWaypointMoveOptions*>(static_cast<McmHookWaypointMoveOptions const*>(args));
            if (hook->path_origin != PATH_FROM_GUID)
                return false;
            Creature* creature = static_cast<Creature*>(hook->creature);
            if (!creature || !g_nodes.count({ creature->GetDBTableGUIDLow(), hook->point_id }))
                return false;
            hook->move_options |= MOVE_STRAIGHT_PATH;
            hook->move_options &= ~uint32(MOVE_PATHFINDING);
            return true;
        }
    };
}

void Addmod_waypoint_straight_pathScripts()
{
    new ModWaypointStraightPathWorld();
}
