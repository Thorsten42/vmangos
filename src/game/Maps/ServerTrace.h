/*
 * server trace. One TSV file per dungeon or raid instance.
 *
 * Off by default (ServerTrace.Enable, or `.trace on`). Every hook outside this module is written as
 * `if (ServerTrace::On()) ServerTrace::X(...);` so that nothing else runs while the trace is off; all the formatting is
 * out of line in ServerTrace.cpp.
 */

#pragma once

#include "Common.h"
#include "ObjectGuid.h"
#include "McmCoreApi.h"

#include <atomic>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

class Map;
class WorldObject;
class Unit;
class Creature;
class Player;
class Spell;
class SpellAuraHolder;
class CreatureEventAI;
struct CreatureEventAI_Event;
struct CreatureEventAIHolder;
struct ScriptInfo;

namespace ServerTrace
{
    // An object as the trace names it: the entry (0 for a player) and the guid. `has` is false for "no object".
    struct Ref
    {
        bool   has = false;
        uint32 entry = 0;
        uint64 guid = 0;
    };

    // Seam: the observation hooks of the core as one interface. Null by default (no sink: every hook below is an inline no-op and
    // On() is false). A module (mod-lab) installs its sink with SetSink; a pointer test then a virtual call is all a hook costs.
    // Carries no state on Map or any game object: a sink keeps its per-map state in its own table.
    struct ITraceSink
    {
        virtual ~ITraceSink() = default;
        virtual Ref MakeRef(WorldObject const* obj) = 0;
        virtual uint8 TableOf(char const* tablename) = 0;
        virtual void Step(Map* map, Ref const& who, Ref const& whom, ScriptInfo const& script, char const* result, bool queue) = 0;
        virtual void EventAI(Creature* c, WorldObject* invoker, CreatureEventAIHolder const& holder, char const* outcome, int chosen, uint8 phaseAtFire) = 0;
        virtual void EventAITimer(Creature* c, uint32 eventId, uint32 ms, bool chain) = 0;
        virtual void Phase(Creature* c, uint8 oldPhase, uint8 newPhase, char const* cause) = 0;
        virtual void CastTry(Creature* c, Unit* target, uint32 spell, char const* path, uint32 code) = 0;
        virtual bool CastFailTake(Creature* c, uint32 spell, bool ai, uint32& code) = 0;   // a veto: true = the attempt is refused with `code`
        virtual void Note(Creature* c, char const* word, uint32 a, uint32 b) = 0;
        virtual void SpellStart(Spell const* spell) = 0;
        virtual void SpellFail(Spell const* spell, uint32 result) = 0;
        virtual void SpellGo(Spell const* spell) = 0;
        virtual void SpellHit(Spell const* spell, Unit* unit, uint32 missInfo, uint32 effectMask) = 0;
        virtual void SpellEnd(Spell const* spell, char const* word) = 0;
        virtual void AuraAdd(Unit* target, SpellAuraHolder const* holder) = 0;
        virtual void AuraStack(SpellAuraHolder const* holder, uint32 oldStacks, uint32 newStacks) = 0;
        virtual void AuraRemove(Unit* target, SpellAuraHolder const* holder, uint32 mode) = 0;
        virtual void CombatEnter(Creature* c, Unit* enemy) = 0;
        virtual void Pull(Creature* c, Unit* enemy) = 0;
        virtual void CombatLeave(Unit* u) = 0;
        virtual void CombatTimer(Unit* u, uint32 ms, bool wasInCombat) = 0;
        virtual void Evade(Unit const* u, char const* reason) = 0;
        virtual void Died(Creature* c) = 0;
        virtual void Despawn(Creature* c) = 0;
        virtual void ThreatAdd(Unit* owner, Unit* victim, float threat) = 0;
        virtual void ThreatStatus(Unit* owner, ObjectGuid const& victim, float threat, bool online) = 0;
        virtual void ThreatRemove(Unit* owner, ObjectGuid const& victim, float threat) = 0;
        virtual void ThreatClear(Unit* owner, uint32 refs) = 0;
        virtual void ThreatTop(Unit* owner, ObjectGuid const& newTop, float threat, ObjectGuid const& oldTop) = 0;
        virtual void FlushMap(Map* m) = 0;
        virtual void CloseMap(Map* m) = 0;
        virtual void MapCreated(Map* m) = 0;      // Map constructor: the sink notes the creation time
        virtual void MapDestroyed(Map* m) = 0;    // Map destructor: the sink closes the map's file and forgets it
        virtual void EmergencyFlush() = 0;
        // the lab's test mechanics that share the trace's switch (ServerTraceTest.h) and the world's life cycle
        virtual void OnConfig() = 0;                                   // World::LoadConfigSettings, also on .reload config: the conf values (ServerTrace.*, the test gate)
        virtual void NoteD6(uint32 id, std::string const& rev, int32 files, std::string const& applied) = 0;
        virtual void TestTick(uint32 diff) = 0;
        virtual void NoteModules(char const* built, char const* dynamic, std::vector<std::string> const& loaded) = 0;
        virtual void NoteKill(Creature const* victim) = 0;
        virtual void NoteNewInstance(uint32 mapId, uint32 instanceId) = 0;
    };
    extern MCM_CORE_API std::atomic<ITraceSink*> g_sink;           // null = no sink
    inline ITraceSink* Sink() { return g_sink.load(std::memory_order_acquire); }
    void SetSink(ITraceSink* sink);                                  // null removes it
    // The hot-path flag, set by the sink (mod-lab) with the trace on. A plain load on x86. No sink: false, every hook is a flag test and nothing else.
    extern MCM_CORE_API std::atomic<bool> g_on;
    inline bool On() { return g_on.load(std::memory_order_relaxed); }
    // Counts the successful off -> on switches. A hook that keeps trace state of its own (ThreatManager::m_traceTop) keeps
    // the generation with it and drops that state when the generation moved: the new files never heard of it.
    extern MCM_CORE_API std::atomic<uint32> g_gen;
    // The top the trace wrote last for a threat list, kept here (a side table keyed by the list): nothing of the trace sits in the
    // game object. Changed = the top differs from the last one written (or the entry is older than the last off -> on switch);
    // `old` then holds the previous top (empty = none). Forget drops the entry.
    bool ThreatTopChanged(void const* key, ObjectGuid const& top, ObjectGuid& old);
    void ThreatTopForget(void const* key);
    inline uint32 Generation() { return g_gen.load(std::memory_order_relaxed); }
    // the lab's world life cycle, through the sink (no sink: nothing)
    inline void OnConfig() { if (ITraceSink* s = Sink()) s->OnConfig(); }
    extern thread_local bool t_stepFailed;                       // the running script step failed (set in ScriptCommands, read by Map)
    inline Ref MakeRef(WorldObject const* o) { ITraceSink* s = Sink(); return s ? s->MakeRef(o) : Ref{}; }
    inline uint8 TableOf(char const* n) { ITraceSink* s = Sink(); return s ? s->TableOf(n) : 0; }
    inline void Step(Map* map, Ref const& who, Ref const& whom, ScriptInfo const& script, char const* result, bool queue) { if (ITraceSink* s = Sink()) s->Step(map, who, whom, script, result, queue); }
    inline void EventAI(Creature* c, WorldObject* invoker, CreatureEventAIHolder const& holder, char const* outcome, int chosen, uint8 phaseAtFire) { if (ITraceSink* s = Sink()) s->EventAI(c, invoker, holder, outcome, chosen, phaseAtFire); }
    inline void EventAITimer(Creature* c, uint32 eventId, uint32 ms, bool chain) { if (ITraceSink* s = Sink()) s->EventAITimer(c, eventId, ms, chain); }
    inline void Phase(Creature* c, uint8 oldPhase, uint8 newPhase, char const* cause) { if (ITraceSink* s = Sink()) s->Phase(c, oldPhase, newPhase, cause); }
    inline void CastTry(Creature* c, Unit* target, uint32 spell, char const* path, uint32 code) { if (ITraceSink* s = Sink()) s->CastTry(c, target, spell, path, code); }
    inline bool CastFailTake(Creature* c, uint32 spell, bool ai, uint32& code) { ITraceSink* s = Sink(); return s ? s->CastFailTake(c, spell, ai, code) : false; }
    inline void Note(Creature* c, char const* word, uint32 a, uint32 b) { if (ITraceSink* s = Sink()) s->Note(c, word, a, b); }
    inline void SpellStart(Spell const* spell) { if (ITraceSink* s = Sink()) s->SpellStart(spell); }
    inline void SpellFail(Spell const* spell, uint32 result) { if (ITraceSink* s = Sink()) s->SpellFail(spell, result); }
    inline void SpellGo(Spell const* spell) { if (ITraceSink* s = Sink()) s->SpellGo(spell); }
    inline void SpellHit(Spell const* spell, Unit* unit, uint32 missInfo, uint32 effectMask) { if (ITraceSink* s = Sink()) s->SpellHit(spell, unit, missInfo, effectMask); }
    inline void SpellEnd(Spell const* spell, char const* word) { if (ITraceSink* s = Sink()) s->SpellEnd(spell, word); }
    inline void AuraAdd(Unit* target, SpellAuraHolder const* holder) { if (ITraceSink* s = Sink()) s->AuraAdd(target, holder); }
    inline void AuraStack(SpellAuraHolder const* holder, uint32 oldStacks, uint32 newStacks) { if (ITraceSink* s = Sink()) s->AuraStack(holder, oldStacks, newStacks); }
    inline void AuraRemove(Unit* target, SpellAuraHolder const* holder, uint32 mode) { if (ITraceSink* s = Sink()) s->AuraRemove(target, holder, mode); }
    inline void CombatEnter(Creature* c, Unit* enemy) { if (ITraceSink* s = Sink()) s->CombatEnter(c, enemy); }
    inline void Pull(Creature* c, Unit* enemy) { if (ITraceSink* s = Sink()) s->Pull(c, enemy); }
    inline void CombatLeave(Unit* u) { if (ITraceSink* s = Sink()) s->CombatLeave(u); }
    inline void CombatTimer(Unit* u, uint32 ms, bool wasInCombat) { if (ITraceSink* s = Sink()) s->CombatTimer(u, ms, wasInCombat); }
    inline void Evade(Unit const* u, char const* reason) { if (ITraceSink* s = Sink()) s->Evade(u, reason); }
    inline void Died(Creature* c) { if (ITraceSink* s = Sink()) s->Died(c); }
    inline void Despawn(Creature* c) { if (ITraceSink* s = Sink()) s->Despawn(c); }
    inline void ThreatAdd(Unit* owner, Unit* victim, float threat) { if (ITraceSink* s = Sink()) s->ThreatAdd(owner, victim, threat); }
    inline void ThreatStatus(Unit* owner, ObjectGuid const& victim, float threat, bool online) { if (ITraceSink* s = Sink()) s->ThreatStatus(owner, victim, threat, online); }
    inline void ThreatRemove(Unit* owner, ObjectGuid const& victim, float threat) { if (ITraceSink* s = Sink()) s->ThreatRemove(owner, victim, threat); }
    inline void ThreatClear(Unit* owner, uint32 refs) { if (ITraceSink* s = Sink()) s->ThreatClear(owner, refs); }
    inline void ThreatTop(Unit* owner, ObjectGuid const& newTop, float threat, ObjectGuid const& oldTop) { if (ITraceSink* s = Sink()) s->ThreatTop(owner, newTop, threat, oldTop); }
    inline void FlushMap(Map* m) { if (ITraceSink* s = Sink()) s->FlushMap(m); }
    inline void CloseMap(Map* m) { if (ITraceSink* s = Sink()) s->CloseMap(m); }
    inline void OnMapCreated(Map* m) { if (ITraceSink* s = Sink()) s->MapCreated(m); }
    inline void OnMapDestroyed(Map* m) { if (ITraceSink* s = Sink()) s->MapDestroyed(m); }
    inline void EmergencyFlush() { if (ITraceSink* s = Sink()) s->EmergencyFlush(); }
}
