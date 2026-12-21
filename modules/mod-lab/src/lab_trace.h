// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
/*
 * mod-lab: the server trace and the test mechanics that share its switch (.trace, .lab ...). The implementation of the core's
 * observation seam (ServerTrace::ITraceSink, ServerTrace.h); installed by Install() when the module loads.
 *
 * Every function here is in namespace LabTrace; the core's ServerTrace:: functions are the seam inline no-ops/forwarders.
 */

#pragma once

#include "Common.h"
#include "Chat.h"
#include "Player.h"
#include "Creature.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "ServerTrace.h"
#include "ServerTraceTest.h"

#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

class ChatHandler;

// The per-map state of the trace; kept by the trace itself in a table keyed by the Map (nothing of it sits in Map). The ServerTrace functions are the only users.
// The pull state (pullOn .. pull2AtMs) is read and written without `lock`. That is safe: a dungeon map is updated by one
// thread at a time, and the world-thread commands (.trace on|off|mark) never overlap a map update (World::Update runs
// UpdateSessions, then sMapMgr.Update, then the CLI commands, one after the other).
struct MapTrace
{
    std::mutex   lock;                      // guards buf, the counters and fp
    std::string  buf;                       // reserve(64 KiB) at the first line; cap 4 MiB
    FILE*        fp = nullptr;              // opened at the first flush that has bytes
    uint64       written = 0, dropped = 0, bytes = 0;
    uint64       droppedReported = 0;       // the part of `dropped` a `drop` line has told already
    bool         capped = false, wantOn = false;
    bool         openFailed = false;        // fopen failed: logged once, nothing more is written until .trace off resets it
    bool         inited = false, registered = false;
    // identity of the map, filled at the first line (the file name is a pure function of these)
    uint32       mapId = 0, instanceId = 0, createMs = 0;
    time_t       createTime = 0;
    // pull state
    bool         pullOn = false;
    uint32       pullStartMs = 0;
    ObjectGuid   pullFirstBoss;             // the boss that started the pull clock
    std::vector<ObjectGuid> bossesInCombat; // tiny: 1-4 entries
    ObjectGuid   pull2Boss;
    uint32       pull2AtMs = 0;
};

namespace LabTrace
{
    using ServerTrace::Ref;

    void LoadD6();          // the newest row of the world DB's d6_applied, read once at the load (a world that never ran apply-d6 has no table)
    void Install();         // the module's load: the sink goes to the core, the gate follows the conf (the d6 row is read later, by LoadD6)

    // the conf (also on .reload config, through the sink): ServerTrace.Enable/Dir/BossEntries
    void OnConfig();
    // the gate follows ServerTrace.Enable.
    void ConfigureTest(bool on);

    // ---- what .trace state reports ----
    // mangosd: the module lists, once the dynamic modules are loaded. Stored whatever the gate says; prints nothing.
    void NoteModules(char const* built, char const* dynamic, std::vector<std::string> const& loaded);
    // World::SetInitialWorldSettings, only when TestOn(): the newest row of the world DB's d6_applied. No call = d6 null.
    void NoteD6(uint32 id, std::string const& rev, int32 files, std::string const& applied);
    // Unit::Kill, creature died branch, only when TestOn(): counts the kill for the victim's instance. Pets and other
    // player-controlled creatures are not counted.
    void NoteKill(Creature const* victim);
    // MapManager::CreateInstance, the branch that makes a new instance id, only when TestOn().
    void NoteNewInstance(uint32 mapId, uint32 instanceId);

    // .trace state [<entry>|g<guid>] ... : one JSON, sent as numbered chat pieces. false = the arguments were refused and
    // a message was sent (the caller then marks the error as sent).
    bool StateReply(ChatHandler& chat, Player* gm, char* args);

    // ---- .trace scene / clear / at. Each returns false after it sent a refusal (the caller marks the error as sent). ----
    // World::Update, right after UpdateSessions: steps the running scenes. One TestOn() load and one empty-list test when none runs.
    void TestTick(uint32 diff);
    // .trace scene <entry>|g<guid> [clear=trash|none] [fresh=1] [r=<yd>] [dist=<yd>] [party=0]: answers "started" at once, the result when the scene ends
    bool SceneStart(ChatHandler& chat, Player* gm, char* args);
    // .trace clear [r=<yd>] [<x> <y> [<z>]]
    bool ClearReply(ChatHandler& chat, Player* gm, char* args);
    // .trace at creature|creature_entry|gameobject|gameobject_entry <n> [dist=<yd>]
    bool AtReply(ChatHandler& chat, Player* gm, char* args);

    Ref MakeRef(WorldObject const* obj);    // nullptr -> no object

    // The ScriptInfo::trace_table values: 0 is a ScriptInfo built in C++ ("code").
    uint8 TableOf(char const* tablename);

    // World::LoadConfigSettings: stores the dir and the boss list and sets the flag from the conf.
    void Configure(bool on, std::string const& dir, std::string const& bossEntries);
    // .trace on|off. false (and *err set) when the trace dir cannot be made; the flag is then left as it was (still on when
    // it was on, still off when it was off).
    bool SetOn(bool on, std::string* err);
    std::string StatusText();
    std::string Dir();

    bool IsBoss(Creature const* c);

    // ---- script steps ----
    void Step(Map* map, Ref const& who, Ref const& whom, ScriptInfo const& script, char const* result, bool queue);

    // ---- CreatureEventAI ----
    // outcome: "fire", "chance" or "aborted"; chosen is the index of the random action, or -1
    void EventAI(Creature* c, WorldObject* invoker, CreatureEventAIHolder const& holder, char const* outcome, int chosen, uint8 phaseAtFire);
    void EventAITimer(Creature* c, uint32 eventId, uint32 ms, bool chain);
    void Phase(Creature* c, uint8 oldPhase, uint8 newPhase, char const* cause);

    // ---- creature cast attempts (the tries a Spell never saw: refused before it was built) ----
    // path "ai" = CreatureAI::DoCastSpellIfCan, "try" = Creature::TryToCast (the code is a SpellCastResult on both).
    // One line per attempt, the result as a stable word: ok, no_target, in_progress, out_of_range, too_close, no_los, no_power, state,
    // aura_present, refused:<code>.
    void CastTry(Creature* c, Unit* target, uint32 spell, char const* path, uint32 code);

    // ---- `.lab castfail`: a forced refusal of a creature's cast attempt (the abort paths, with nobody walking) ----
    // A table of (caster entry, spell, result word, tries left). CastFailTake is consulted before a cast attempt is decided: on a match it returns true and
    // the SpellCastResult of the refusal, the attempt is refused without a Spell being built, the try's `cast_try`
    // line carries the word and a `lab_castfail` line says it was forced. Words: out_of_range, too_close, no_los, no_power, state, in_progress, aura_present.
    bool CastFailSet(uint32 entry, uint32 spell, std::string const& word, uint32 tries, std::string& err, uint64 key = 0);     // key: McmLabInstanceKey, 0 = every map     // tries 0 = until cleared
    void CastFailClear(uint64 key = 0);     // one scope's rows: key 0 = those that hold everywhere, a key = that instance's
    void CastFailDropInstance(uint64 key);
    std::string CastFailList();
    bool CastFailTake(Creature* c, uint32 spell, bool ai, uint32& code);

    // ---- `.lab walk`: a real spline walker (its IsMoving() is true) ----
    // One `lab_walk` line per start, leg (each turn of the to-and-fro) and stop; the walker is the actor, word = start|leg|stop, then
    // `moving <0|1>` (IsMoving() when the line is written; at a leg before the leg's own launch) and `reissue <n>` (how often the lab put the walk back after
    // something else, a bot's own AI, cancelled the spline: 0 = nobody cancelled it).
    void LabWalk(Unit* walker, char const* word, bool moving, uint32 reissues);
    // ---- `.lab selector`: a `lab_selector` line per unit set-up and per draw, a `lab_selector_sum` line per round (the text is built by the command, tab separated) ----
    void LabSelector(Unit* source, char const* text);
    void LabSelectorSum(Unit* source, char const* text);
    // ---- `note`: a free word and two numbers a lab-only hook of a module wants in the trace (`note by <entry> <word> <a> <b>`) ----
    void Note(Creature* c, char const* word, uint32 a, uint32 b);

    // ---- spells and auras ----
    void SpellStart(Spell const* spell);
    void SpellFail(Spell const* spell, uint32 result);
    void SpellGo(Spell const* spell);
    void SpellHit(Spell const* spell, Unit* unit, uint32 missInfo, uint32 effectMask);
    void SpellEnd(Spell const* spell, char const* word);
    void AuraAdd(Unit* target, SpellAuraHolder const* holder);
    void AuraStack(SpellAuraHolder const* holder, uint32 oldStacks, uint32 newStacks);
    void AuraRemove(Unit* target, SpellAuraHolder const* holder, uint32 mode);

    // ---- creature state ----
    void CombatEnter(Creature* c, Unit* enemy);
    void Pull(Creature* c, Unit* enemy);
    void CombatLeave(Unit* u);
    // Unit::SetCombatTimer (rows command 158 and any module): `combat_timer` on the unit, ms, and 1/0 whether it was in combat when the timer was set.
    void CombatTimer(Unit* u, uint32 ms, bool wasInCombat);
    void Evade(Unit const* u, char const* reason);
    void Died(Creature* c);
    void Despawn(Creature* c);                                              // Creature::RemoveFromWorld: ends the pull this creature owns

    // ---- boss threat ----
    void ThreatAdd(Unit* owner, Unit* victim, float threat);
    void ThreatStatus(Unit* owner, ObjectGuid const& victim, float threat, bool online);
    void ThreatRemove(Unit* owner, ObjectGuid const& victim, float threat);
    void ThreatClear(Unit* owner, uint32 refs);
    void ThreatTop(Unit* owner, ObjectGuid const& newTop, float threat, ObjectGuid const& oldTop);

    // ---- .trace mark ----
    enum MarkResult { MARK_OK, MARK_OFF, MARK_NOT_TRACED, MARK_FAILED };
    // fileOrReason: the file name on MARK_OK, the reason on MARK_FAILED (the file is capped, not open or failed)
    MarkResult Mark(Map* map, Player* gm, Unit* selection, std::string const& text, std::string& fileOrReason);

    // ---- file handling ----
    void FlushMap(Map* m);
    void CloseMap(Map* m);
    void OnMapCreated(Map* m);
    void OnMapDestroyed(Map* m);
    MapTrace* FindMapTrace(Map const* m);       // the map's trace if it has one yet, else null (the tests' read)
    void EmergencyFlush();
}
