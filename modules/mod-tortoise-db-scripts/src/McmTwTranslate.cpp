// SPDX-License-Identifier: GPL-2.0-or-later
// mod-tortoise-db-scripts: the numbering of the rows layer's tables onto the numbering of the core they run on.
// The rows were written for a core whose target types, script flags and condition types are numbered differently from this core's:
// the same ids mean other things. Without this, a row loads with the wrong meaning (a TW "owner" target type reads as "nearest hostile").
// A row whose type has no counterpart is moved to an MCM id (target types 128 + n, condition types 1000 + n) that nothing registers yet,
// so the loader refuses it by name instead of running it with a wrong meaning.
#include "McmTwDefine.h"
#include "McmTwConstants.h"
#include "Mcm/McmExtensions.h"
#include "Conditions.h"
#include "Maps/ScriptCommands.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "Common.h"
#include <map>
#include <string>
#include <cstring>
#include <memory>
#include "Database/DatabaseEnv.h"
#include <cstdio>

#include "McmTwNumberingGen.inc"   // the pure id remaps, from tools/tw_numbering.json (shared with the import tool)

namespace
{
    // TW target_type n -> this core's target_type, or 0xFF when there is none.
    uint32 MapTarget(uint32 n) { return n < 256 ? kTargetMapTw[n] : 0xFF; }

    // The movement generator numbers of the TW core above MAX_DB_MOTION_TYPE sit one lower than upstream's (upstream inserted CYCLIC at 3):
    // TW CONFUSED 4 .. DISTANCING 18 are upstream 5 .. 19. Rows carry the TW numbers.
    uint32 MapMotionType(uint32 tw) { return tw >= kMotionShiftFrom ? tw + 1 : tw; }

    // The rows package (content) is delivered by the database repository and records its version in `mcm_content_version`
    // (package 'rows'); the module is built for kContentVersion of it. A different version is reported, never fixed up here.
    // An absent table (a package from before the table, or none) is a warning: the module loads what is there, 0 rows at worst.
    constexpr uint32 kContentVersion = 1;
    void CheckContentVersion()
    {
        std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'mcm_content_version'"));
        if (!table)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] WARNING: table mcm_content_version is absent: the rows package version is unknown (this module expects content version %u)", kContentVersion);
            return;
        }
        std::unique_ptr<QueryResult> row(WorldDatabase.Query("SELECT `version` FROM `mcm_content_version` WHERE `package` = 'rows'"));
        if (!row)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] WARNING: mcm_content_version has no row for package 'rows' (this module expects content version %u)", kContentVersion);
            return;
        }
        uint32 const have = row->Fetch()[0].GetUInt32();
        if (have != kContentVersion)
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "[mod-tortoise-db-scripts] rows package content version %u in the database, this module expects %u: update the database repository or the module so both match", have, kContentVersion);
    }

    // A world database written by tools/tw_minus_upstream.py (a row in `mcm_import_state` with this numbering version) holds the rows of
    // the generic script tables and the conditions in this core's numbering already: they are passed through, not remapped a second time.
    bool ImportedNumbering()
    {
        static int state = -1;
        if (state < 0)
        {
            state = 0;
            std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'mcm_import_state'"));
            if (table)
            {
                std::unique_ptr<QueryResult> row(WorldDatabase.Query("SELECT `numbering_version` FROM `mcm_import_state` ORDER BY `numbering_version` DESC LIMIT 1"));
                if (row && row->Fetch()[0].GetUInt32() == kNumberingVersion)
                    state = 1;
                CheckContentVersion();
            }
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] script rows are read as %s", state ? "already in this core's numbering (mcm_import_state)" : "TW numbering (translated at load)");
        }
        return state == 1;
    }

    uint32 PlaceholderGameObjectEntry()
    {
        static uint32 entry = 0;
        for (uint32 e = 1; !entry && e < 400000; ++e)
            if (sObjectMgr.GetGameObjectTemplate(e))
                entry = e;
        return entry;
    }

    // The boot report's counts: every row the translator sees, by table, and what in it nothing here runs (see ReportScriptBoot)
    struct BootRowCounts { uint32 rows = 0, inertFlags = 0, inertCommand = 0, arrivalScript = 0; };
    std::map<std::string, BootRowCounts>& BootBootRowCounts()
    {
        static std::map<std::string, BootRowCounts> stats;
        return stats;
    }
    bool InertCommand(uint32 cmd) { return cmd == 95 || cmd == 98 || cmd == 109 || cmd == 110; }   // UnitState, ThreatStore, SetBaseDamage, SetLootBlock

    void TranslateScriptRow(char const* table, ScriptInfo& row)
    {
        {
            BootRowCounts& s = BootBootRowCounts()[table ? table : "?"];
            ++s.rows;
            if (row.raw.data[4] & 0x60)
                ++s.inertFlags;                                 // 0x20 0x40: no handler reads them (0x1000 and 0x4000 are read by the core scheduler)
            if (InertCommand(row.command))
                ++s.inertCommand;
            if (row.command == 3 && (row.raw.data[3] & 0x8))
                ++s.arrivalScript;                              // MOVE_TO with an arrival script: SetMoveArrivalScript is a shim
        }
        // SUMMON_OBJECT with datalong 0 (the entry comes from the source's object data, dataint2): the core's loader refuses entry 0,
        // so the row carries an existing template as a placeholder and data_flags 0x8000; the handler reads the flag, not the entry.
        if (row.command == 76 && row.summonObject.gameobject_entry == 0)
        {
            row.summonObject.gameobject_entry = PlaceholderGameObjectEntry();
            row.raw.data[4] |= SF_ENTRY_FROM_DATA;
        }
        // SF_GENERAL_UNIFORM_PICK (data_flags 0x400): the chances are 0 in rows and the module picks uniformly; the core's loader refuses a
        // script id with 0% chance, so each given id carries a chance of 1 (the module's chooser ignores the chances under the flag)
        if ((row.command == SCRIPT_COMMAND_START_SCRIPT || row.command == SCRIPT_COMMAND_START_SCRIPT_ON_GROUP) && (row.raw.data[4] & 0x400))
            for (int i = 0; i < 4; ++i)
                if (row.startScript.scriptId[i] && !row.startScript.chance[i])
                    row.startScript.chance[i] = 1;
        // The older script tables carry this core's own target numbers (10 nearest creature, 11 creature guid, 12 creature from instance data,
        // 13 nearest gameobject), not the TW ones generic_scripts and the newer tables carry: shifting them made 'attack the nearby Practice Dummy'
        // (creature_ai_scripts) and the Naxxramas Deathknight duels (creature_movement_scripts) look up an instance-data slot
        if (table)
            for (char const* name : kOwnNumberingTables)
                if (strcmp(table, name) == 0)
                    return;                                 // upstream content: its motion types are upstream's too (no MapMotionType)
        if (ImportedNumbering())
            return;                                         // the import wrote this core's numbers
        if (row.command == kCmdMovement)
            row.movement.movementType = MapMotionType(row.movement.movementType);
        // a target number inside the row's data (not target_type) is TW's too: MODIFY_THREAT's datalong (TW 6 = every attacker, upstream 8) and
        // TEMP_SUMMON_CREATURE's dataint3, the unit the summon attacks
        if (row.command == SCRIPT_COMMAND_MODIFY_THREAT)
        {
            uint32& tgt = row.modThreat.target;
            if (tgt == 6)
                tgt = SO_MODIFYTHREAT_ALL_ATTACKERS;
            else if (MapTarget(tgt) != 0xFF)
                tgt = MapTarget(tgt);
        }
        if (row.command == SCRIPT_COMMAND_TEMP_SUMMON_CREATURE && row.summonCreature.attackTarget > 0 && MapTarget(uint32(row.summonCreature.attackTarget)) != 0xFF)
            row.summonCreature.attackTarget = int32(MapTarget(uint32(row.summonCreature.attackTarget)));
        uint32 const t = row.target_type;
        uint32 const m = MapTarget(t);
        if (m != 0xFF)
            row.target_type = uint8(m);
        else
            row.target_type = uint8(MCM_TARGET_TYPE_BASE + (t - kTwOnlyFirst < kTwOnlySpan ? t - kTwOnlyFirst : 0));    // TW-only: refused by name until registered
    }

    // TW condition types whose number and meaning are the same in this core
    bool SameCondition(int32 t)
    {
        if (t < 0)
            return true;                                    // NOT / OR / AND
        // types with another meaning (11 24 44 59) and the ones TW reads more values or flags of (4 6 7 16 21 22 25 28 29 38 41 42 47 51 56) are
        // not in the list: the module's copy runs them
        for (int32 same : kConditionSame)
            if (same == t)
                return true;
        return false;
    }

    void TranslateConditionRow(uint32 /*entry*/, ConditionEntry& cond)
    {
        int32 const t = cond.McmType();
        // type 14 with a goblin or blood elf race bit: the core's validator refuses it, the module's copy (1014) takes it (any numbering)
        if (t == 14 && (cond.McmValue(1) & 0x300))
        {
            cond.McmSetRow(MCM_CONDITION_BASE + 14, int32(cond.McmValue(1)), int32(cond.McmValue(2)), int32(cond.McmValue(3)), int32(cond.McmValue(4)), cond.McmFlags());
            return;
        }
        if (t >= MCM_CONDITION_BASE || SameCondition(t) || ImportedNumbering())
            return;
        int32 v1 = int32(cond.McmValue(1));
        if (t == kConditionMotionType)                                       // CONDITION_MOTION_TYPE: value1 is a movement generator number (TW numbering)
            v1 = int32(MapMotionType(uint32(v1)));
        cond.McmSetRow(MCM_CONDITION_BASE + t, v1, int32(cond.McmValue(2)), int32(cond.McmValue(3)), int32(cond.McmValue(4)), cond.McmFlags());
    }
}

namespace McmTw
{
    // One block at the end of the script loading: per table the rows the translator saw and the ones that load but do nothing here.
    // generic_scripts also shows how many of its rows the core's loader kept (the difference was refused: see the DB errors above).
    void ReportScriptBoot()
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] script rows: table | seen | inert flags | inert command | move_to arrival");
        for (auto const& entry : BootBootRowCounts())
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts]   %-28s %7u %6u %6u %6u", entry.first.c_str(), entry.second.rows, entry.second.inertFlags, entry.second.inertCommand, entry.second.arrivalScript);
        uint32 loaded = 0;
        for (auto const& script : sGenericScripts)
            loaded += uint32(script.second.size());
        // MCM_TW_DUMP_SCRIPTS=<file>: the loaded generic script rows, one line each (for comparing a TW-numbered world with an imported one)
        if (char const* dumpPath = getenv("MCM_TW_DUMP_SCRIPTS"))
            if (FILE* dump = fopen(dumpPath, "w"))
            {
                for (auto const& script : sGenericScripts)
                    for (auto const& entry : script.second)
                    {
                        ScriptInfo const& r = entry.second;
                        fprintf(dump, "%u|%u|%u|%u", r.id, r.delay, r.command, r.condition);
                        for (uint32 v : r.raw.data)
                            fprintf(dump, "|%u", v);
                        fprintf(dump, "|%u|%u|%u|%.9g|%.9g|%.9g|%.9g\n", r.target_param1, r.target_param2, uint32(r.target_type), r.x, r.y, r.z, r.o);
                    }
                fclose(dump);
            }
        auto const generic = BootBootRowCounts().find("generic_scripts");
        if (generic != BootBootRowCounts().end())
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] generic_scripts: %u rows seen, %u kept by the core's loader, %u refused", generic->second.rows, loaded, generic->second.rows > loaded ? generic->second.rows - loaded : 0u);
    }

    void RegisterConditions();
    void RegisterTargets();

    void RegisterTranslators()
    {
        RegisterConditions();
        RegisterTargets();
        McmRegisterScriptRowTranslator(&TranslateScriptRow);
        McmRegisterConditionRowTranslator(&TranslateConditionRow);
        McmRegisterScriptFlags(0xFFE0);                     // data_flags 0x20..0x4000 of the rows layer: carried, read by its own handlers
    }
}
