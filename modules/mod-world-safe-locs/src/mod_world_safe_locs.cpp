// SPDX-License-Identifier: GPL-2.0-or-later
// WorldSafeLocs aliases: TortoiseWoW's WorldSafeLocs.dbc numbers the locations 1..174, while the core's battlegrounds use the
// 1.12 ids (battleground_template start points 610/611, 769/770, 889/890 and the fixed graveyard ids of WS, AB and AV). Every
// row of `world_safe_locs_alias` gives such an id the record of the data set's own id, before the battleground templates load.
#include "scriptPCH.h"
#include "Config/Config.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include <memory>

namespace
{
    void LoadAliases()
    {
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `id`, `target_id` FROM `world_safe_locs_alias`"));
        if (!result)
        {
            sLog.outString("[mod-world-safe-locs] no rows in world_safe_locs_alias");
            return;
        }

        uint32 added = 0;
        do
        {
            Field* fields = result->Fetch();
            uint32 const id = fields[0].GetUInt32();
            uint32 const targetId = fields[1].GetUInt32();
            if (McmAddWorldSafeLocAlias(id, targetId))
                ++added;
            else
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `world_safe_locs_alias`: id %u -> %u refused (the target is not in WorldSafeLocs.dbc or the id already has a record), skipped.", id, targetId);
        } while (result->NextRow());

        sLog.outString("[mod-world-safe-locs] Loaded %u WorldSafeLocs aliases.", added);
    }

    // ids the dbc uses for another place: the core's lookups that expect the location on map_id get target_id's record
    void LoadMapAliases()
    {
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `id`, `map_id`, `target_id` FROM `world_safe_locs_map_alias`"));
        if (!result)
        {
            sLog.outString("[mod-world-safe-locs] no rows in world_safe_locs_map_alias");
            return;
        }

        uint32 added = 0;
        do
        {
            Field* fields = result->Fetch();
            uint32 const id = fields[0].GetUInt32();
            uint32 const mapId = fields[1].GetUInt32();
            uint32 const targetId = fields[2].GetUInt32();
            if (McmAddWorldSafeLocMapAlias(id, mapId, targetId))
                ++added;
            else
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `world_safe_locs_map_alias`: id %u on map %u -> %u refused (the target is not in WorldSafeLocs.dbc or not on that map, or the pair is listed twice), skipped.", id, mapId, targetId);
        } while (result->NextRow());

        sLog.outString("[mod-world-safe-locs] Loaded %u WorldSafeLocs map aliases.", added);
    }

    class ModWorldSafeLocsWorld : public WorldScript
    {
    public:
        ModWorldSafeLocsWorld() : WorldScript("mod-world-safe-locs_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}

        // runs after the dbc stores and before BattleGroundMgr::CreateInitialBattleGrounds
        void OnLoadCustomDatabaseTable() override
        {
            LoadAliases();
            LoadMapAliases();
        }
    };
}

void Addmod_world_safe_locsScripts()
{
    if (!sConfig.GetBoolDefault("mod-world-safe-locs.Enable", true))
    {
        sLog.outString("[mod-world-safe-locs] disabled by mod-world-safe-locs.Enable");
        return;
    }
    new ModWorldSafeLocsWorld();
}
