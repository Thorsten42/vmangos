// SPDX-License-Identifier: GPL-2.0-or-later
// module-private slice of ScriptMgr: the rows layer's script tables and loaders (polygons, instance hooks, aura events, area trigger / map
// player rows). In the Tortoise core they are members of ScriptMgr; upstream ScriptMgr has none of them.
#pragma once
#include <unordered_map>
#include <vector>
#include <map>
#include <string>
#include "Common.h"
#include "ObjectGuid.h"
class Player; class Map; class Aura; class Unit; class SpellAuraHolder; class WorldObject; struct SpellEntry;

enum InstanceDataSlotFlags
{
    INSTANCE_SLOT_RESET_IN_PROGRESS = 0x1, INSTANCE_SLOT_ENCOUNTER = 0x2, INSTANCE_SLOT_TRANSIENT = 0x4,
    INSTANCE_SLOT_ENCOUNTER_SPECIAL = 0x8, INSTANCE_SLOT_SAVE_ON_DONE = 0x10, INSTANCE_SLOT_FLAGS_ALL = 0x1F
};
struct InstanceDataSlot { uint32 flags; std::string name; };
class McmTwScripts
{
    public:
        void LoadAreaTriggerGenericScripts();
        void LoadMapPlayerScripts();
        void LoadAuraEventScripts();
        bool LoadAuraDispelRow(SpellEntry const* spell, uint32 effIndex, uint32 scriptId, bool afterRemoval);
        // an area trigger's rows -- generic scripts started with the player stepping in
        // as source and target, where no C++ took the trigger.
        void StartAreaTriggerGenericScripts(Player* pPlayer, uint32 triggerId) const;

        // a map's rows for a player entering or leaving it -- generic scripts started with
        // the player as source and target, beside the instance's C++ (OnPlayerEnter, OnPlayerLeave).
        enum MapPlayerScriptEvent
        {
            MAP_PLAYER_ENTER = 0,                           // at Map::Add, the player in the world
            MAP_PLAYER_LEAVE = 1,                           // at Map::Remove, the player still on it: the steps at once only
            MAP_PLAYER_TICK  = 2,                           // every `interval` ms of the map's own clock, for each player in the map (Map::Update)
        };
        void StartMapPlayerScripts(Player* pPlayer, Map* pMap, MapPlayerScriptEvent event) const;
        // the tick rows of a map. `timers` is the map's own: one countdown per row, in the order of the rows, started when the map first
        // updates and put back at `interval` when it runs out. Nothing to do for a map with no tick rows.
        void UpdateMapPlayerTicks(Map* pMap, std::vector<uint32>& timers, uint32 diff) const;

        // an aura's rows (aura_event_script) -- generic scripts started with the aura's target as
        // source and its caster (if found) as target, where no module's aura script is bound to the spell.
        enum AuraEvent
        {
            AURA_EVENT_APPLY    = 0,                        // an effect applied
            AURA_EVENT_REMOVE   = 1,                        // an effect removed, any mode
            AURA_EVENT_EXPIRE   = 2,                        // an effect removed by its duration running out
            AURA_EVENT_PERIODIC = 3,                        // end of a periodic tick
            AURA_EVENT_DISPEL   = 4,                        // a holder dispelled (SPELL_EFFECT_DISPEL); per holder, eff_index 0; own map, not StartAuraEventScripts
            AURA_EVENT_REMOVE_NOT_DISPEL = 5,               // an effect removed in any mode but AURA_REMOVE_BY_DISPEL (a module's OnRemove that is skipped when the aura was dispelled)
            AURA_EVENT_DISPEL_AFTER = 6,                    // as AURA_EVENT_DISPEL, run once the dispel has removed the holder (a script that kills the holder then finds no aura left to fire event 5 with); own map
        };
        // the one key of an aura event row, spell id * 24 + effect index * 8 + event (events 0-5 fit the 8; 4 and 6 have their own maps).
        // The loader, StartAuraEventScripts and HasAuraEventScript all build it here.
        static uint32 AuraEventKey(uint32 spellId, uint32 effIndex, uint32 event) { return spellId * 24 + effIndex * 8 + event; }
        void StartAuraEventScripts(Aura* aura, AuraEvent event) const;
        // event 4, where the dispel effect calls OnDispel of a module's aura script -- before the holder is removed.
        void StartAuraDispelScripts(SpellAuraHolder* holder) const;
        void StartAuraDispelAfterScripts(uint32 spellId, Unit* target, ObjectGuid casterGuid) const;
        void RunAuraDispelRange(std::unordered_multimap<uint32, uint32>::const_iterator first, std::unordered_multimap<uint32, uint32>::const_iterator last, Unit* firstTarget, ObjectGuid casterGuid) const;
        bool HasAuraEventScript(uint32 spellId, uint32 effIndex, AuraEvent event) const
        {
            return m_auraEventScripts.find(AuraEventKey(spellId, effIndex, event)) != m_auraEventScripts.end();
        }

        // an instance's hooks as rows (instance_hook_script) -- generic scripts started by
        // GenericInstanceData's ZoneScript hooks, the dungeon's store when no C++ instance script is loaded.
        enum InstanceHookEvent
        {
            INSTANCE_HOOK_CREATURE_CREATE = 0,              // OnCreatureCreate: a creature added to the map (once per object life, not on respawn); source and target the creature
            INSTANCE_HOOK_CREATURE_DEATH  = 1,              // OnCreatureKilled: source the creature, target its killer, else itself
            INSTANCE_HOOK_SPELL_CAST      = 2,              // CustomSpellCasted: source the caster, target the spell's target; only spells whose core code calls it
            INSTANCE_HOOK_PLAYER_DEATH    = 3,              // OnPlayerDeath: a player died in the dungeon; source and target the dead player; the row's entry is 0 (any player)
            INSTANCE_HOOK_GAMEOBJECT_CREATE = 4,            // OnGameObjectCreate: a gameobject added to the map (spawned at grid load or summoned; once per object life, not on respawn); source and target the object; the row's condition sees it before IsInWorld is set
            INSTANCE_HOOK_LAB_ENCOUNTER_DONE = 5,           // the lab's `.lab instance done <slot>` (fired when the game master runs it, every build loads it): the entry is the slot; source and target the game master
            INSTANCE_HOOK_MAX
        };
        bool HasInstanceHookScripts(uint32 mapId, uint32 event, uint32 entry) const
        {
            return m_instanceHookScripts.find(InstanceHookKey(mapId, event, entry)) != m_instanceHookScripts.end();
        }
        // InstanceHookKey gives the event 3 bits (bits 32-34), so a ninth event would overlap the map id
        static_assert(INSTANCE_HOOK_MAX <= 8, "InstanceHookKey keeps the hook event in 3 bits: INSTANCE_HOOK_MAX must stay at 8 or below");
        void LoadInstanceHookScripts();
        // The rows of (map, event, entry): each whose condition (target, the map, source) holds starts its generic
        // script. Creature and gameobject create schedule all steps (run from the map's next update: an object may be added during
        // a grid load); death and spell cast run the steps at once now and schedule the later ones.
        void StartInstanceHookScripts(Map* pMap, InstanceHookEvent event, uint32 entry, WorldObject* source, WorldObject* target) const;

        // a polygon of script_polygon in the x, y plane: its vertices in point order and their bounding box.
        // A TEMP_SUMMON_CREATURE step with SCRIPT_POSITION_POLYGON draws its point in it.
        struct ScriptPolygon
        {
            std::vector<float> xs;
            std::vector<float> ys;
            float minX = 0.0f;
            float maxX = 0.0f;
            float minY = 0.0f;
            float maxY = 0.0f;
        };
        // before the script tables: their loaders check that a polygon a step names exists
        void LoadScriptPolygons();
        // nullptr when the id has no polygon (no rows, or rows the loader refused)
        ScriptPolygon const* GetScriptPolygon(uint32 id) const
        {
            auto const itr = m_scriptPolygons.find(id);
            return itr != m_scriptPolygons.end() ? &itr->second : nullptr;
        }
        // whether (x, y) is inside the polygon by the even-odd rule: a ray toward +x crosses its edges an odd number of times
        // (computed in float, the closing edge from the last point to the first). A point on an edge may fall either way.
        static bool IsInsideScriptPolygon(ScriptPolygon const& polygon, float x, float y);

        void LoadInstanceDataSlots();
        std::map<uint32, InstanceDataSlot> const* GetInstanceDataSlots(uint32 mapId) const
        {
            auto itr = m_instanceDataSlots.find(mapId);
            return itr != m_instanceDataSlots.end() ? &itr->second : nullptr;
        }
    private:
        std::unordered_map<uint32, std::map<uint32, InstanceDataSlot>> m_instanceDataSlots;
        struct AreaTriggerGenericScript
        {
            uint32 scriptId;
            uint32 conditionId;
            uint32 flags;
            uint32 interval = 0;                            // ms between two ticks (map_player_script event 2); 0 for the other rows
        };
        std::unordered_multimap<uint32, AreaTriggerGenericScript> m_areaTriggerGenericScripts;
        // A map's rows, keyed map id * 2 + event; the flags are the area trigger's.
        std::unordered_multimap<uint32, AreaTriggerGenericScript> m_mapPlayerScripts;
        // the tick rows (event 2) of a map, keyed map id, in the order they were read.
        std::unordered_map<uint32, std::vector<AreaTriggerGenericScript>> m_mapPlayerTickScripts;
        // An aura's rows, keyed by AuraEventKey (spell id * 24 + effect index * 8 + event): a generic script id each.
        std::unordered_multimap<uint32, uint32> m_auraEventScripts;
        std::unordered_multimap<uint32, uint32> m_auraDispelScripts;     // spell id -> generic script id (event 4)
        std::unordered_multimap<uint32, uint32> m_auraDispelAfterScripts;// spell id -> generic script id (event 6)
        // an instance's hook rows, keyed InstanceHookKey(map, event, entry), in script id order.
        struct InstanceHookScript
        {
            uint32 scriptId;
            uint32 conditionId;
        };
        static uint64 InstanceHookKey(uint32 mapId, uint32 event, uint32 entry) { return (uint64(mapId) << 35) | (uint64(event) << 32) | entry; }
        std::unordered_map<uint64, std::vector<InstanceHookScript>> m_instanceHookScripts;
        // script_polygon, keyed by id
        std::unordered_map<uint32, ScriptPolygon> m_scriptPolygons;
};

#define sMcmTw (*McmTwScriptsInstance())
McmTwScripts* McmTwScriptsInstance();
