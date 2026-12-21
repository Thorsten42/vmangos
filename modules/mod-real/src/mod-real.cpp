// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
#include "ScriptObjects.h"
#include "Log.h"
#include "Config/Config.h"
#include "ObjectMgr.h"
#include "Mcm/McmExtensions.h"
#include "Mcm/McmStore.h"
#include "Mcm/McmHooks.h"
#include "Map.h"
#include "Creature.h"
#include "Unit.h"

namespace
{
    // The keyed module store, end to end: per-map state of this module, created on first use, destroyed by the core with the map.
    struct MapCounter
    {
        uint32 updates = 0;
        ~MapCounter() { sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] map data released after %u updates", updates); }
    };

    bool RunNothing(Map*, ScriptInfo const&, WorldObject*, WorldObject*) { return true; }
    // The refusals below are proofs of the registry guards, and each one logs an ERROR line by design. A normal boot must not carry them:
    // they run only on a lab that sets mod-real.GuardSelfTest = 1.
    static bool GuardSelfTest() { return sConfig.GetBoolDefault("mod-real.GuardSelfTest", false); }

    class RealWorldScript : public WorldScript
    {
    public:
        RealWorldScript() : WorldScript("mod_real_world", { WORLDHOOK_ON_STARTUP, WORLDHOOK_ON_SHUTDOWN, WORLDHOOK_ON_UPDATE }) {}
        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            // a field is read only when the core's struct covers it; an id this module does not know is not its business
            if (id != MCM_HOOK_WORLD_STARTED || args->size < sizeof(McmHookWorldStarted))
                return false;
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] hook %u: %u world scripts", id, static_cast<McmHookWorldStarted const*>(args)->world_scripts);
            return true;
        }
        void OnUpdate(uint32) override
        {
            if (m_ticked)
                return;
            m_ticked = true;
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] first world tick");
            if (GuardSelfTest())
                McmRegisterScriptCommand(1003, RunNothing);   // after start-up: refused, the registries are sealed
        }
        bool m_ticked = false;
        void OnShutdown() override
        {
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] shutdown hook");
            if (GuardSelfTest())
                McmRegisterScriptCommand(1002, RunNothing);   // after start-up: refused, the registries are sealed
        }
        void OnStartup() override
        {
            // engine call 1: a non-inline ObjectMgr member; engine call 2: an MCM registry function
            CreatureInfo const* ci = sObjectMgr.GetCreatureTemplate(1);
            McmRegisterScriptCommand(1001, RunNothing);
            if (GuardSelfTest())
            {
                McmRegisterScriptCommand(1001, RunNothing);   // the same id again: refused, the first stands
                McmRegisterScriptCommand(9999, RunNothing);   // the core's disabled-row marker: refused, the id is reserved
            }
            if (ci && ci->entry == 0xFFFFFFFF) { Unit* u = nullptr; u->CastSpell(u, 1u, true); u->SetHealth(1); }
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] template %p", (void const*)ci);

            // the keyed store on an object, end to end: an unplaced creature (no map needed) carries data of this module and the core
            // destroys it with the object
            Creature* probe = new Creature(CREATURE_SUBTYPE_GENERIC);
            McmObjectData<MapCounter>(probe, "mod-real.counter").updates = 7;
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] object data found again: %u", McmObjectData<MapCounter>(probe, "mod-real.counter").updates);
            delete probe;
        }
    };

    class RealMapScript : public AllMapScript
    {
    public:
        RealMapScript() : AllMapScript("mod_real_maps") {}
        void OnCreateMap(Map* map) override
        {
            McmMapData<MapCounter>(map, "mod-real.counter");
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-real] map %u: data attached", map->GetId());
        }
        void OnMapUpdate(Map* map, uint32) override { ++McmMapData<MapCounter>(map, "mod-real.counter").updates; }
    };
}

void Addmod_realScripts() { new RealWorldScript(); new RealMapScript(); }
