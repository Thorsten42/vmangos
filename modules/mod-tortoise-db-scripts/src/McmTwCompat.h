// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
// Members the Tortoise core has on its own classes and upstream has not, as rows layer free functions (call: McmTw::Name(object, args)).
// "mapped": an upstream equivalent exists. "gap": declared only, no upstream equivalent (patch 14 or module-private state decides; the link
// step lists them).
#include "Common.h"
#include "Unit.h"
#include "Creature.h"
#include "Pet.h"
#include "Player.h"
#include "Threat/ThreatManager.h"
#include "Spells/SpellMgr.h"
#include "Conditions.h"
#include "World.h"
#include <ctime>
class CreatureEventAI;
#define DEBUG_LOG(...) sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, __VA_ARGS__)
namespace McmTw
{
    // ---- mapped
    inline bool HasSpellCooldown(Unit const* u, uint32 spellId)
    {
        SpellEntry const* e = sSpellMgr.GetSpellEntry(spellId);
        return e && !u->IsSpellReady(e);
    }
    inline PetType getPetType(Pet const* p) { return p->GetPetType(); }
    inline bool IsTotem(WorldObject const* o) { return o->IsCreature() && static_cast<Creature const*>(o)->IsTotem(); }
    // ---- gap
    bool isOnThreatList(ThreatManager& tm, Unit* u);
    bool IsScriptLoaded(uint32 id);
    bool peekStoredThreat(ThreatManager& tm, ObjectGuid guid, uint32 slot, float& out);
    bool HasChallenge(Player const* p, uint32 challenge);
    bool IsHardcore(Player const* p);
    uint32 GetContentPhase(class World const& w);
    time_t GetMapTime(Map const* m);
    uint32 CountNearbyPlayers(WorldObject const* o, float range, uint32 flags);
    bool isFacing(WorldObject const* o, Position const& p);
    void AddSpellCooldown(Unit* u, uint32 spellId, uint32 itemId, time_t expiry);
    void RemoveAllSpellCooldown(Unit* u);
    uint32 GetHold(Creature const* c);
    void SetHold(Creature* c, uint32 hold);
    bool IsVisibilityHold(Creature const* c);
    void SetPhase(CreatureEventAI* ai, uint32 phase, char const* why);
}
// free functions of the TW core's Conditions.h / ScriptMgr.cpp (global, as there)
bool IsMeleeReachClassEligible(Unit const* pUnit, uint32 mask);
void CollectUnitsPassingCondition(WorldObject* pSource, Map* pMapArg, uint32 radius, uint32 flags, uint32 conditionId, WorldObject const* pConditionSource, ConditionSource conditionSourceType, std::vector<std::pair<Unit*, float> >& passing);
namespace McmTw
{
}
