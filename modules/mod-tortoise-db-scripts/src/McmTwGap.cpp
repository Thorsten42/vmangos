// SPDX-License-Identifier: GPL-2.0-or-later
// Definitions of the McmTw:: gap helpers declared in McmTwCompat.h that map onto upstream vmangos or live in the module store.
// Family 2 (default B): cooldown writes are inert here, the core's cooldown map is not reachable through a neutral member.
#include "McmTwDefine.h"
#include "McmTwCompat.h"
#include "McmTwCore.h"
#include "McmTwConstants.h"
#include "McmTwConditionConsts.h"
#include <mutex>
#include <set>
#include <string>
#include "Creature.h"
#include "CreatureEventAI.h"
#include "ThreatManager.h"
#include "ScriptMgr.h"
#include "../../mod-hardcore/src/mod_hardcore_api.h"
#include "Map.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "Spells/Spell.h"
#include "GridNotifiersImpl.h"
#include "Conditions.h"
#include <cmath>
#include <ctime>

namespace McmTw
{
    void NoteInertUse(char const* feature)
    {
        static std::mutex lock;
        static std::set<std::string> seen;
        std::lock_guard<std::mutex> g(lock);
        if (seen.insert(feature).second)
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] inert feature used: %s", feature);
    }

    bool isOnThreatList(ThreatManager& tm, Unit* u)
    {
        if (!u)
            return false;
        for (HostileReference* ref : tm.getThreatList())
            if (ref->getTarget() == u)
                return true;
        return false;
    }

    void SetPhase(CreatureEventAI* ai, uint32 phase, char const* /*why*/)
    {
        if (ai && phase < 32)
            ai->m_Phase = uint8(phase);
    }

    uint32 GetHold(Creature const* c) { return c ? uint32(c->GetHold()) : 0; }
    void SetHold(Creature* c, uint32 hold) { if (c) c->SetHold(CreatureHold(hold)); }
    bool IsVisibilityHold(Creature const* c) { return GetHold(c) == HOLD_HIDDEN; }

    void AddSpellCooldown(Unit* /*u*/, uint32 /*spellId*/, uint32 /*itemId*/, time_t /*expiry*/) {}
    void RemoveAllSpellCooldown(Unit* /*u*/) {}

    // ---- gaps with an upstream equivalent
    bool IsScriptLoaded(uint32 id)
    {
        // upstream keeps names only: a script id is loaded when it names a script
        char const* name = sScriptMgr.GetScriptName(id);
        return id && name && *name;
    }
    time_t GetMapTime(Map const* /*m*/) { return sWorld.GetGameTime(); }

    // CONDITION_NEARBY_PLAYER with a minimum count: alive non-GM players in range; mode 1 hostile and attackable, 2 friendly
    uint32 CountNearbyPlayers(WorldObject const* o, float range, uint32 mode)
    {
        std::list<Player*> players;
        MaNGOS::AnyPlayerInObjectRangeCheck check(o, range);
        MaNGOS::PlayerListSearcher<MaNGOS::AnyPlayerInObjectRangeCheck> searcher(players, check);
        Cell::VisitWorldObjects(o, searcher, range);

        uint32 count = 0;
        for (Player* player : players)
        {
            if (player == o || player->IsGameMaster())
                continue;
            if (mode == 1 && !(o->IsHostileTo(player) && o->IsValidAttackTarget(player)))
                continue;
            if (mode == 2 && !o->IsFriendlyTo(player))
                continue;
            ++count;
        }
        return count;
    }
    bool isFacing(WorldObject const* o, Position const& p)
    {
        // WorldObject::isFacing of the TW core with its default tolerance (pi / 2)
        constexpr float tolerance = M_PI_F / 2.0f;
        float const required = atan2(p.y - o->GetPositionY(), p.x - o->GetPositionX());
        float minAngle = required - tolerance;
        if (minAngle < 0)
            minAngle += (M_PI_F * 2);
        float maxAngle = required + tolerance;
        if (maxAngle > (M_PI_F * 2))
            maxAngle -= M_PI_F;
        float const orientation = o->GetOrientation();
        if (maxAngle < minAngle)
            return orientation <= maxAngle || orientation >= minAngle;
        return orientation <= maxAngle && orientation >= minAngle;
    }

    // ---- inert (no upstream data): the rows layer inert list. A condition on these answers "no".
    bool peekStoredThreat(ThreatManager& /*tm*/, ObjectGuid /*guid*/, uint32 /*slot*/, float& out) { out = 0.0f; return false; }
    // The same answer as HasChallenge of mod-challenge-modes (not included: its enum names clash with McmTwConstants.h): the
    // challenge ids are the Tortoise ones, a challenge is on while its spell is known, hardcore is the core's mortality status.
    bool HasChallenge(Player const* p, uint32 challenge)
    {
        static constexpr uint32 spells[] = { 50000, 50004, 50008, 0, 50014, 50071, 57738, 57736, 57746, 57846 };
        if (!p || challenge >= sizeof(spells) / sizeof(spells[0]))
            return false;
        if (challenge == 3)
            return mod_hardcore::IsHardcore(p);
        return p->HasSpell(spells[challenge]);
    }
    bool IsHardcore(Player const* p) { return mod_hardcore::IsHardcore(p); }
    uint32 GetContentPhase(World const& /*w*/) { return 0; }
}

namespace
{
    struct AllCreaturesInRangeCheck
    {
        AllCreaturesInRangeCheck(WorldObject const* o, float r) : i_obj(o), i_range(r) {}
        WorldObject const& GetFocusObject() const { return *i_obj; }
        bool operator()(Creature* c) { return i_obj->IsWithinDistInMap(c, i_range); }
        WorldObject const* i_obj;
        float i_range;
    };
}

bool IsMeleeReachClassEligible(Unit const* pUnit, uint32 mask)
{
    if (!pUnit)
        return false;
    if (!(mask & MELEE_REACH_CLASS_MASK))
        mask = MELEE_REACH_CLASS_MASK;
    if (pUnit->IsPlayer())
        return (mask & MELEE_REACH_PLAYER) && !pUnit->ToPlayer()->IsGameMaster();
    if (pUnit->IsPet())
        return (mask & (MELEE_REACH_PET | MELEE_REACH_OTHER)) != 0;
    return (mask & MELEE_REACH_OTHER) != 0;
}

void CollectUnitsPassingCondition(WorldObject* pSource, Map* pMapArg, uint32 radius, uint32 flags, uint32 conditionId, WorldObject const* pConditionSource, ConditionSource conditionSourceType, std::vector<std::pair<Unit*, float> >& passing)
{
    Map* pMap = pSource ? pSource->GetMap() : pMapArg;
    if (!pMap || (pSource && !pSource->IsInWorld()))
        return;
    if (!pSource && (radius || (flags & (UPC_THREAT_LIST | UPC_NEAREST | UPC_FARTHEST | UPC_NOT_VICTIM))))
        return;
    bool const anyKind = !(flags & (UPC_PLAYERS | UPC_CREATURES)) || (flags & (UPC_PLAYERS | UPC_CREATURES)) == (UPC_PLAYERS | UPC_CREATURES);
    bool const wantPlayers = anyKind || (flags & UPC_PLAYERS);
    bool const wantOthers = anyKind || (flags & UPC_CREATURES);
    float const range = float(radius);

    std::vector<std::pair<Unit*, float> > candidates;
    if (flags & UPC_THREAT_LIST)
    {
        Unit* pUnitSource = pSource ? pSource->ToUnit() : nullptr;
        if (!pUnitSource || !pUnitSource->CanHaveThreatList())
            return;
        for (HostileReference* ref : pUnitSource->GetThreatManager().getThreatList())
            if (Unit* pUnit = pMap->GetUnit(ref->getUnitGuid()))
                candidates.push_back(std::make_pair(pUnit, ref->getThreat()));
    }
    else
    {
        if (wantPlayers)
            for (auto const& ref : pMap->GetPlayers())
                if (Player* pPlayer = ref.getSource())
                    candidates.push_back(std::make_pair(static_cast<Unit*>(pPlayer), 0.0f));
        if (wantOthers && radius && pSource)
        {
            std::list<Creature*> creatures;
            AllCreaturesInRangeCheck check(pSource, range);
            MaNGOS::CreatureListSearcher<AllCreaturesInRangeCheck> searcher(creatures, check);
            Cell::VisitGridObjects(pSource, searcher, range);
            for (Creature* pCreature : creatures)
                candidates.push_back(std::make_pair(static_cast<Unit*>(pCreature), 0.0f));
        }
    }

    for (auto const& candidate : candidates)
    {
        Unit* pUnit = candidate.first;
        if (!pUnit->IsInWorld())
            continue;
        bool const isPlayer = pUnit->IsPlayer();
        if (isPlayer ? !wantPlayers : !wantOthers)
            continue;
        if (isPlayer && (flags & UPC_NO_GM) && static_cast<Player*>(pUnit)->IsGameMaster())
            continue;
        if (radius && pSource && ((flags & UPC_FARTHEST) ? pSource->GetDistance(pUnit) > range : !pSource->IsWithinDistInMap(pUnit, range)))
            continue;
        if (!IsConditionSatisfied(conditionId, pUnit, pMap, pConditionSource, conditionSourceType))
            continue;
        passing.push_back(candidate);
    }
}

// THREAT_STORE: remembered threat, keyed by (the source's threat manager, the target's guid or none, slot). The manager's list being empty is how a wipe shows:
// the entries of a manager found with an empty list are dropped (TW forgets them with the list).
#include <map>
#include <tuple>
namespace McmTw
{
namespace
{
    std::mutex g_threatStoreLock;
    std::map<std::tuple<void const*, uint64, uint32>, float> g_threatStore;

    void DropWiped(ThreatManager& manager)
    {
        if (!manager.isThreatListEmpty())
            return;
        for (auto it = g_threatStore.begin(); it != g_threatStore.end();)
            it = (std::get<0>(it->first) == &manager) ? g_threatStore.erase(it) : std::next(it);
    }
}

bool takeStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot, float& threat)
{
    std::lock_guard<std::mutex> lock(g_threatStoreLock);
    DropWiped(manager);
    auto const it = g_threatStore.find(std::make_tuple(&manager, key.GetRawValue(), slot));
    if (it == g_threatStore.end())
        return false;
    threat = it->second;
    g_threatStore.erase(it);
    return true;
}

void setStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot, float threat)
{
    std::lock_guard<std::mutex> lock(g_threatStoreLock);
    DropWiped(manager);
    g_threatStore[std::make_tuple(&manager, key.GetRawValue(), slot)] = threat;
}

void forgetStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot)
{
    std::lock_guard<std::mutex> lock(g_threatStoreLock);
    g_threatStore.erase(std::make_tuple(&manager, key.GetRawValue(), slot));
}
}
