/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) vMaNGOS contributors <https://github.com/vmangos/core>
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

// MCM tier R: the loaders of the rows layer that no module path needs (aura events, instance hooks, polygons, event ids, map player
// scripts, generic area triggers). A build without the rows layer loads nothing from these tables.
#include "McmTwDefine.h"
#include "McmProfile.h"
#include "ScriptMgr.h"
#include "McmTwGenericInstance.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "ScriptObjects.h"
#include "WaypointManager.h"
#include "World.h"
#include "GossipDef.h"
#include "SpellAuras.h"
#include "SpellEntry.h"
#include "Conditions.h"
#include "GameEventMgr.h"
#include "CreatureGroups.h"
#include "GridSearchers.h"                                  // AllCreaturesInRange, CreatureListSearcher
#include <memory>
#ifdef ENABLE_ELUNA
#include "LuaEngine.h"
#endif
#include "InstanceData.h"
#include "ScriptedInstance.h"                              // McmGenericInstanceData::MAX_SLOTS, the SET_EVENT_TIMER slot bound
#include "TemporarySummon.h"
#include "MapManager.h"                                     // module load/unload: sMapMgr
#include "LootMgr.h"                                       // ExistsRefLootTemplate
#include <algorithm>
#include <mutex>
#include <set>
#include <tuple>

#if MCM_ROWS_LAYER

// A world database without the module's tables (a clean upstream install before modules/mod-tortoise-db-scripts/sql/module_tables.sql) loads 0 rows of them without a query error.
static bool ModuleTableExists(char const* name)
{
    std::unique_ptr<QueryResult> table(WorldDatabase.PQuery("SHOW TABLES LIKE '%s'", name));
    return table != nullptr;
}

void McmTwScripts::LoadAreaTriggerGenericScripts()
{
    m_areaTriggerGenericScripts.clear();

    if (!ModuleTableExists("areatrigger_generic_script"))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 area trigger generic scripts (no `areatrigger_generic_script` table)");
        return;
    }
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `trigger_id`, `script_id`, `condition_id`, `flags` FROM `areatrigger_generic_script`"));
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 area trigger generic scripts");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();

        uint32 triggerId = fields[0].GetUInt32();
        AreaTriggerGenericScript row;
        row.scriptId = fields[1].GetUInt32();
        row.conditionId = fields[2].GetUInt32();
        row.flags = fields[3].GetUInt32();

        if (!sObjectMgr.GetAreaTrigger(triggerId))
        {
            if (!sObjectMgr.IsExistingAreaTriggerId(triggerId))
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `areatrigger_generic_script` has area trigger %u not in `areatrigger_template`, skipped.", triggerId);
            continue;
        }
        if (sGenericScripts.find(row.scriptId) == sGenericScripts.end())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `areatrigger_generic_script` has script %u for area trigger %u, not in `generic_scripts`, skipped.", row.scriptId, triggerId);
            continue;
        }
        if (row.conditionId && !sConditionStorage.LookupEntry<ConditionEntry>(row.conditionId))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `areatrigger_generic_script` has condition %u for area trigger %u, not in `conditions`, skipped.", row.conditionId, triggerId);
            continue;
        }
        if (row.flags & ~uint32(AT_GENERIC_ALIVE_ONLY | AT_GENERIC_NOT_GM))
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `areatrigger_generic_script` has unknown flags %u for area trigger %u.", row.flags, triggerId);

        m_areaTriggerGenericScripts.emplace(triggerId, row);
        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u area trigger generic scripts", count);
}

void McmTwScripts::LoadMapPlayerScripts()
{
    m_mapPlayerScripts.clear();
    m_mapPlayerTickScripts.clear();

    // `interval` (ms) is the tick's (event 2). A row without one reads as interval 0.
    if (!ModuleTableExists("map_player_script"))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 map player scripts (no `map_player_script` table)");
        return;
    }
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `map_id`, `event`, `script_id`, `condition_id`, `flags`, `interval` FROM `map_player_script`"));
    if (!result)
        result = WorldDatabase.Query("SELECT `map_id`, `event`, `script_id`, `condition_id`, `flags`, 0 FROM `map_player_script`");
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 map player scripts");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();

        uint32 mapId = fields[0].GetUInt32();
        uint32 event = fields[1].GetUInt32();
        AreaTriggerGenericScript row;
        row.scriptId = fields[2].GetUInt32();
        row.conditionId = fields[3].GetUInt32();
        row.flags = fields[4].GetUInt32();
        row.interval = fields[5].GetUInt32();

        if (!sMapStorage.LookupEntry<MapEntry>(mapId))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has map %u not in `map_template`, skipped.", mapId);
            continue;
        }
        if (event != MAP_PLAYER_ENTER && event != MAP_PLAYER_LEAVE && event != MAP_PLAYER_TICK)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has event %u for map %u, not 0 (enter), 1 (leave) or 2 (tick), skipped.", event, mapId);
            continue;
        }
        // a tick without a period would run on every update
        if (event == MAP_PLAYER_TICK && !row.interval)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has the tick event (2) for map %u, script %u with interval 0 -- ms between two ticks, above 0 -- skipped.", mapId, row.scriptId);
            continue;
        }
        auto const script = sGenericScripts.find(row.scriptId);
        if (script == sGenericScripts.end())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has script %u for map %u, not in `generic_scripts`, skipped.", row.scriptId, mapId);
            continue;
        }
        if (row.conditionId && !sConditionStorage.LookupEntry<ConditionEntry>(row.conditionId))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has condition %u for map %u, not in `conditions`, skipped.", row.conditionId, mapId);
            continue;
        }
        if (row.flags & ~uint32(AT_GENERIC_ALIVE_ONLY | AT_GENERIC_NOT_GM | AT_GENERIC_FIRST_ONLY))
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has unknown flags %u for map %u.", row.flags, mapId);
        if ((row.flags & AT_GENERIC_FIRST_ONLY) && event != MAP_PLAYER_TICK)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has flag 0x4 (first player only) with event %u for map %u, script %u -- only the tick (2) reads it, skipped.", event, mapId, row.scriptId);
            continue;
        }
        if (event != MAP_PLAYER_TICK && row.interval)
            row.interval = 0;                               // events 0 and 1 ignore the column
        // A leaving player is on another map by a later step's time: those steps would not find him.
        if (event == MAP_PLAYER_LEAVE && script->second.rbegin()->first != 0)
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `map_player_script` has script %u for a player leaving map %u with steps after a delay: only the steps at once run.", row.scriptId, mapId);

        if (event == MAP_PLAYER_TICK)
            m_mapPlayerTickScripts[mapId].push_back(row);
        else
            m_mapPlayerScripts.emplace(mapId * 2 + event, row);
        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u map player scripts", count);
}

// one row of event 4 (a dispel) or 6 (a dispel, run after the removal). The dispel is of a holder, not of an effect, as the module hook
// it stands for (OnDispel) is: eff_index must be 0, and the spell needs an aura effect on any index.
bool McmTwScripts::LoadAuraDispelRow(SpellEntry const* spell, uint32 effIndex, uint32 scriptId, bool afterRemoval)
{
    if (effIndex != 0)
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has effect %u for the dispel event (%u) of spell %u, it is one per aura: 0 only, skipped.", effIndex, afterRemoval ? 6u : 4u, spell->Id);
        return false;
    }
    bool hasAuraEffect = false;
    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        hasAuraEffect = hasAuraEffect || spell->EffectApplyAuraName[i];
    if (!hasAuraEffect)
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has the dispel event (%u) for spell %u, which has no aura effect, skipped.", afterRemoval ? 6u : 4u, spell->Id);
        return false;
    }
    if (sGenericScripts.find(scriptId) == sGenericScripts.end())
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has script %u for spell %u, not in `generic_scripts`, skipped.", scriptId, spell->Id);
        return false;
    }
    (afterRemoval ? m_auraDispelAfterScripts : m_auraDispelScripts).emplace(spell->Id, scriptId);
    return true;
}

void McmTwScripts::LoadAuraEventScripts()
{
    m_auraEventScripts.clear();
    m_auraDispelScripts.clear();
    m_auraDispelAfterScripts.clear();

    if (!ModuleTableExists("aura_event_script"))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 aura event scripts (no `aura_event_script` table)");
        return;
    }
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `spell_id`, `eff_index`, `event`, `script_id` FROM `aura_event_script`"));
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 aura event scripts");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();

        uint32 spellId = fields[0].GetUInt32();
        uint32 effIndex = fields[1].GetUInt32();
        uint32 event = fields[2].GetUInt32();
        uint32 scriptId = fields[3].GetUInt32();

        SpellEntry const* spell = sSpellMgr.GetSpellEntry(spellId);
        if (!spell)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has spell %u not in `spell_template`, skipped.", spellId);
            continue;
        }
        if (event == AURA_EVENT_DISPEL || event == AURA_EVENT_DISPEL_AFTER)
        {
            if (LoadAuraDispelRow(spell, effIndex, scriptId, event == AURA_EVENT_DISPEL_AFTER))
                ++count;
            continue;
        }
        if (effIndex >= MAX_EFFECT_INDEX || !spell->EffectApplyAuraName[effIndex])
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has effect %u for spell %u, not an aura effect, skipped.", effIndex, spellId);
            continue;
        }
        if (event > AURA_EVENT_REMOVE_NOT_DISPEL)   // 6 was taken above
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has event %u for spell %u, not 0 to 6, skipped.", event, spellId);
            continue;
        }
        if (sGenericScripts.find(scriptId) == sGenericScripts.end())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has script %u for spell %u, not in `generic_scripts`, skipped.", scriptId, spellId);
            continue;
        }
        if (event == AURA_EVENT_PERIODIC && !spell->EffectAmplitude[effIndex])
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `aura_event_script` has a periodic event for spell %u effect %u with no amplitude: it ticks only if C++ makes it.", spellId, effIndex);

        m_auraEventScripts.emplace(AuraEventKey(spellId, effIndex, event), scriptId);
        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u aura event scripts", count);
}

// instance_hook_script, the hooks of a dungeon's C++ instance script (OnCreatureCreate, OnCreatureDeath,
// CustomSpellCasted, OnPlayerDeath, OnGameObjectCreate) as rows, run by McmGenericInstanceData -- the store a dungeon gets when no instance script is loaded.
void McmTwScripts::LoadInstanceHookScripts()
{
    m_instanceHookScripts.clear();

    if (!ModuleTableExists("instance_hook_script"))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 instance hook scripts (no `instance_hook_script` table)");
        return;
    }
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `map`, `event`, `entry`, `script_id`, `condition_id` FROM `instance_hook_script` ORDER BY `map`, `event`, `entry`, `script_id`"));
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 instance hook scripts");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();

        uint32 mapId = fields[0].GetUInt32();
        uint32 event = fields[1].GetUInt32();
        uint32 entry = fields[2].GetUInt32();
        InstanceHookScript row;
        row.scriptId = fields[3].GetUInt32();
        row.conditionId = fields[4].GetUInt32();

        MapEntry const* mapEntry = sMapStorage.LookupEntry<MapEntry>(mapId);
        if (!mapEntry)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has map %u not in `map_template`, skipped.", mapId);
            continue;
        }
        // McmGenericInstanceData is made for a dungeon or a raid only (Map::CreateInstanceData).
        if (!mapEntry->IsDungeon())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has map %u, not a dungeon or raid (no McmGenericInstanceData runs on it), skipped.", mapId);
            continue;
        }
        if (event >= INSTANCE_HOOK_MAX)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has event %u for map %u, not 0 (creature create), 1 (creature death), 2 (custom spell cast), 3 (player death), 4 (gameobject create) or 5 (lab encounter done), skipped.", event, mapId);
            continue;
        }
        if (event == INSTANCE_HOOK_PLAYER_DEATH)
        {
            // any player that dies; there is no entry to key by
            if (entry)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has entry %u for map %u, event 3 (player death), which needs entry 0, skipped.", entry, mapId);
                continue;
            }
        }
        else if (event == INSTANCE_HOOK_LAB_ENCOUNTER_DONE)
        {
            // the lab's encounter done: the entry is a slot of the generic store
            if (entry >= McmGenericInstanceData::MAX_SLOTS)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has slot %u for map %u (event 5, lab encounter done), not 0 to %u, skipped.", entry, mapId, McmGenericInstanceData::MAX_SLOTS - 1);
                continue;
            }
        }
        else if (event == INSTANCE_HOOK_SPELL_CAST)
        {
            if (!sSpellMgr.GetSpellEntry(entry))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has spell %u for map %u (event 2), not in `spell_template`, skipped.", entry, mapId);
                continue;
            }
        }
        else if (event == INSTANCE_HOOK_GAMEOBJECT_CREATE)
        {
            if (!sObjectMgr.GetGameObjectTemplate(entry))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has gameobject %u for map %u (event 4), not in `gameobject_template`, skipped.", entry, mapId);
                continue;
            }
        }
        else if (!sObjectMgr.GetCreatureTemplate(entry))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has creature %u for map %u (event %u), not in `creature_template`, skipped.", entry, mapId, event);
            continue;
        }
        if (sGenericScripts.find(row.scriptId) == sGenericScripts.end())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has script %u for map %u, event %u, entry %u, not in `generic_scripts`, skipped.", row.scriptId, mapId, event, entry);
            continue;
        }
        if (row.conditionId && !sConditionStorage.LookupEntry<ConditionEntry>(row.conditionId))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_hook_script` has condition %u for map %u, event %u, entry %u, not in `conditions`, skipped.", row.conditionId, mapId, event, entry);
            continue;
        }

        m_instanceHookScripts[InstanceHookKey(mapId, event, entry)].push_back(row);
        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u instance hook scripts", count);
}

void McmTwScripts::LoadScriptPolygons()
{
    m_scriptPolygons.clear();

    // a world without the table has no polygons; a step that names one is refused when the script tables load
    std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'script_polygon'"));
    if (!table)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 script polygons (no `script_polygon` table)");
        return;
    }

    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `id`, `point`, `x`, `y` FROM `script_polygon` ORDER BY `id`, `point`"));
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 script polygons");
        return;
    }

    std::set<uint32> refused;
    do
    {
        Field* fields = result->Fetch();

        uint32 const id = fields[0].GetUInt32();
        uint32 const point = fields[1].GetUInt32();
        // DOUBLE columns: the text keeps every digit, so the float is the nearest one to the value written
        float const x = fields[2].GetFloat();
        float const y = fields[3].GetFloat();

        // a step names its polygon in its o, a FLOAT whose text keeps 6 digits
        if (!id || id > 999999)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `script_polygon` has id %u (point %u), not 1 to 999999, skipped.", id, point);
            continue;
        }
        if (!MaNGOS::IsValidMapCoord(x, y))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `script_polygon` has invalid coordinates (X: %f Y: %f) at polygon %u point %u, the polygon is skipped.", x, y, id, point);
            refused.insert(id);
            continue;
        }

        ScriptPolygon& polygon = m_scriptPolygons[id];
        polygon.xs.push_back(x);
        polygon.ys.push_back(y);
    }
    while (result->NextRow());

    for (uint32 const id : refused)
        m_scriptPolygons.erase(id);

    for (auto itr = m_scriptPolygons.begin(); itr != m_scriptPolygons.end();)
    {
        ScriptPolygon& polygon = itr->second;
        if (polygon.xs.size() < 3)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `script_polygon` has %u point(s) for polygon %u, a polygon needs 3 or more, skipped.", uint32(polygon.xs.size()), itr->first);
            itr = m_scriptPolygons.erase(itr);
            continue;
        }
        polygon.minX = *std::min_element(polygon.xs.begin(), polygon.xs.end());
        polygon.maxX = *std::max_element(polygon.xs.begin(), polygon.xs.end());
        polygon.minY = *std::min_element(polygon.ys.begin(), polygon.ys.end());
        polygon.maxY = *std::max_element(polygon.ys.begin(), polygon.ys.end());
        ++itr;
    }

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u script polygons", uint32(m_scriptPolygons.size()));
}

#else

bool McmTwScripts::LoadAuraDispelRow(SpellEntry const* /*spell*/, uint32 /*effIndex*/, uint32 /*scriptId*/, bool /*afterRemoval*/)
{
    return false;
}

void McmTwScripts::LoadAuraEventScripts()
{
}

void McmTwScripts::LoadInstanceHookScripts()
{
}

void McmTwScripts::LoadScriptPolygons()
{
}

void McmTwScripts::LoadEventIdScripts()
{
}

void McmTwScripts::LoadMapPlayerScripts()
{
}

void McmTwScripts::LoadAreaTriggerGenericScripts()
{
}

#endif
