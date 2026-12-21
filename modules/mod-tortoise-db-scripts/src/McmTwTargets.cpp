// SPDX-License-Identifier: GPL-2.0-or-later
// TW script target types as registered MCM target types (id = 128 + TW type - 28), for the types a resolver can answer from
// (source, target, map, param1, param2, spell) alone, and the types that read the step (28, 29, 36: the step's condition) through core patch 19's step argument.
#include "McmTwDefine.h"
#include "McmTwCompat.h"
#include "McmTwCore.h"
#include "McmTwConstants.h"
#include "McmTwConditionConsts.h"
#include "Mcm/McmExtensions.h"
#include "Creature.h"
#include "TemporarySummon.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Conditions.h"
#include "GameObject.h"
#include "Spells/Spell.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "McmScriptCommon.h"
#include <algorithm>

namespace McmTw
{
    namespace
    {
        constexpr uint8 MCMT(uint32 twType) { return uint8(128 + twType - 28); }

        // TW 30 TARGET_T_PLAYER_IN_RANGE: param1 range, param2 SPIR_* flags
        WorldObject* ResolvePlayerInRange(WorldObject* source, WorldObject*, Map*, uint32 param1, uint32 param2, SpellEntry const*)
        {
            if (!source)
                return nullptr;
            if (param2 & SPIR_THREAT_LIST)
            {
                Creature* c = source->ToCreature();
                return c ? c->GetNearestVictimInRange(0.0f, float(param1)) : nullptr;
            }
            std::list<Player*> players;
            source->GetAlivePlayerListInRange(source, players, float(param1));
            if (param2 & SPIR_NOT_VICTIM)
                if (Unit* u = source->ToUnit())
                    if (Unit* victim = u->GetVictim())
                        players.remove_if([victim](Player* p) { return p == victim; });
            if (players.empty())
                return nullptr;
            if (param2 & SPIR_RANDOM)
            {
                auto it = players.begin();
                std::advance(it, urand(0, uint32(players.size()) - 1));
                return *it;
            }
            Player* nearest = nullptr;
            float best = 0.0f;
            for (Player* p : players)
            {
                float const d = source->GetDistance(p);
                if (!nearest || d < best)
                {
                    nearest = p;
                    best = d;
                }
            }
            return nearest;
        }
        bool CheckPlayerInRange(uint32 p1, uint32 p2, char const*, uint32)
        {
            return p1 && !(p2 & ~uint32(SPIR_ALL)) && !((p2 & SPIR_THREAT_LIST) && (p2 & (SPIR_RANDOM | SPIR_NOT_VICTIM)));
        }

        // TW 33: one of the users of the nearest gameobject of entry param1 within param2 (a ritual / altar), picked at random
        WorldObject* ResolveGoUser(WorldObject* source, WorldObject* target, Map*, uint32 param1, uint32 param2, SpellEntry const*)
        {
            WorldObject* searcher = source ? source : target;
            if (!searcher || !searcher->FindMap())
                return nullptr;
            std::list<GameObject*> found;
            searcher->GetGameObjectListWithEntryInGrid(found, param1, float(param2));
            std::vector<ObjectGuid> users;
            for (GameObject* go : found)
                for (ObjectGuid const& guid : go->GetUniqueUserGuids())
                    users.push_back(guid);
            while (!users.empty())
            {
                uint32 const i = urand(0, uint32(users.size()) - 1);
                if (Player* p = searcher->GetMap()->GetPlayer(users[i]))
                    if (p->IsAlive())
                        return p;
                users.erase(users.begin() + i);
            }
            return nullptr;
        }
        bool CheckGoUser(uint32 p1, uint32 p2, char const*, uint32) { return p1 && p2; }

        // TW 31 TARGET_T_REMEMBERED_UNIT: param1 the slot (0 or 1)
        WorldObject* ResolveRemembered(WorldObject* source, WorldObject*, Map*, uint32 param1, uint32, SpellEntry const*)
        {
            Creature* c = source ? source->ToCreature() : nullptr;
            if (!c || !c->IsInWorld())
                return nullptr;
            ObjectGuid const guid = GetRememberedUnit(c, param1);
            return guid.IsEmpty() ? nullptr : c->GetMap()->GetUnit(guid);
        }
        bool CheckRemembered(uint32 p1, uint32, char const*, uint32) { return p1 <= 1; }

        // TW 32 and 41 take no parameters: a set one is logged (the step still runs), as the Tortoise loader does
        bool CheckNoParameters(uint32 p1, uint32 p2, char const* table, uint32 entry)
        {
            if (p1)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u for id %u, but this target type has no parameters.", table, p1, entry);
            if (p2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u for id %u, but this target type has no parameters.", table, p2, entry);
            return true;
        }

        // TW 41 TARGET_T_OWNING_PLAYER: the charming or owning player, else the source itself when it is a player; only one on the source's map
        WorldObject* ResolveOwningPlayer(WorldObject* source, WorldObject*, Map*, uint32, uint32, SpellEntry const*)
        {
            Unit* u = source ? source->ToUnit() : nullptr;
            if (!u)
                return nullptr;
            Player* p = u->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (p && p->IsInWorld() && p->GetMap() == u->GetMap())
                return p;
            return nullptr;
        }

        // TW 43 TARGET_T_FRIENDLY_HP_MISSING: param1 the radius (0 = 30 yd), param2 the hit points a unit must miss more than (0 = 1), not a percent
        WorldObject* ResolveFriendlyHpMissing(WorldObject* source, WorldObject*, Map*, uint32 param1, uint32 param2, SpellEntry const*)
        {
            Unit* u = source ? source->ToUnit() : nullptr;
            return u ? u->FindLowestHpFriendlyUnit(param1 ? float(param1) : 30.0f, param2 ? param2 : 1, false) : nullptr;
        }

        // TW 44 TARGET_T_RANDOM_UNFRIENDLY: param1 the radius (1 or more), param2 flags 0x1 in front, 0x2 valid attack target, 0x4 without enabling PvP, 0x8 not the victim
        WorldObject* ResolveRandomUnfriendly(WorldObject* source, WorldObject*, Map*, uint32 param1, uint32 param2, SpellEntry const*)
        {
            Unit* u = source ? source->ToUnit() : nullptr;
            if (!u)
                return nullptr;
            return u->SelectRandomUnfriendlyTarget((param2 & 0x8) ? u->GetVictim() : nullptr, float(param1), (param2 & 0x1) != 0, (param2 & 0x2) != 0, (param2 & 0x4) != 0);
        }
        bool CheckRandomUnfriendly(uint32 p1, uint32 p2, char const* table, uint32 entry)
        {
            if (!p1)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = 0 with a random-unfriendly target type for id %u, but the search radius must be 1 or more.", table, entry);
                return false;
            }
            if (p2 > 15)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with a random-unfriendly target type for id %u, but the flags are 0x1 in front, 0x2 valid attack target, 0x4 without enabling PvP and 0x8 not the source's victim.", table, p2, entry);
                return false;
            }
            return true;
        }

        // TW 32 TARGET_T_SUMMONER
        WorldObject* ResolveSummoner(WorldObject* source, WorldObject*, Map*, uint32, uint32, SpellEntry const*)
        {
            Creature* c = source ? source->ToCreature() : nullptr;
            if (!c || !c->IsTemporarySummon())
                return nullptr;
            TemporarySummon* summon = static_cast<TemporarySummon*>(c);
            // TemporarySummon::GetSummoner is not exported; it is ObjectAccessor::GetUnit(*this, m_summoner), the map lookup here
            ObjectGuid const& guid = summon->GetSummonerGuid();
            if (guid.IsEmpty() || !c->GetMap())
                return nullptr;
            if (guid.IsGameObject())
                return c->GetMap()->GetGameObject(guid);
            return c->GetMap()->GetUnit(guid);
        }

        // TW 42 TARGET_T_NTH_CREATURE_BY_GUID: param1 entry, param2 bits 0-15 range, bits 16-23 n
        WorldObject* ResolveNthCreature(WorldObject* source, WorldObject* target, Map*, uint32 param1, uint32 param2, SpellEntry const*)
        {
            WorldObject* searcher = source ? source : target;
            if (!searcher || !searcher->FindMap())
                return nullptr;
            std::list<Creature*> found;
            searcher->GetCreatureListWithEntryInGrid(found, param1, float(param2 & 0xFFFF));
            uint32 const nth = (param2 >> 16) & 0xFF;
            if (!nth || found.size() < nth)
                return nullptr;
            std::vector<Creature*> ordered(found.begin(), found.end());
            std::sort(ordered.begin(), ordered.end(), [](Creature const* a, Creature const* b) { return a->GetGUIDLow() < b->GetGUIDLow(); });
            return ordered[nth - 1];
        }
        bool CheckNthCreature(uint32 p1, uint32 p2, char const*, uint32)
        {
            uint32 const range = p2 & 0xFFFF;
            uint32 const nth = (p2 >> 16) & 0xFF;
            return sObjectMgr.GetCreatureTemplate(p1) && !(p2 & 0xFF000000) && range >= 1 && range <= 1000 && nth >= 1;
        }

        // ---- types that read the step (patch 19)
        struct AnyCreatureInRange
        {
            AnyCreatureInRange(WorldObject const* o, float r) : i_obj(o), i_range(r) {}
            WorldObject const& GetFocusObject() const { return *i_obj; }
            bool operator()(Creature* c) { return i_obj->IsWithinDistInMap(c, i_range); }
            WorldObject const* i_obj;
            float i_range;
        };

        // TW 28 / 29: the nearest gameobject / creature of the entry (29: entry 0 = any) within param2 that passes the step's condition
        WorldObject* ResolveNearestGoWithCondition(WorldObject* source, WorldObject* target, Map*, uint32 param1, uint32 param2, SpellEntry const*, ScriptInfo const* step)
        {
            WorldObject* searcher = source ? source : target;
            if (!searcher || !searcher->FindMap() || !step || !step->condition)
                return nullptr;
            std::list<GameObject*> found;
            searcher->GetGameObjectListWithEntryInGrid(found, param1, float(param2));
            GameObject* best = nullptr;
            float bestDist = 0.0f;
            for (GameObject* go : found)
            {
                if (!IsConditionSatisfied(step->condition, go, searcher->GetMap(), searcher, CONDITION_FROM_DBSCRIPTS))
                    continue;
                float const d = searcher->GetDistance(go);
                if (!best || d < bestDist)
                {
                    best = go;
                    bestDist = d;
                }
            }
            return best;
        }
        WorldObject* ResolveNearestCreatureWithCondition(WorldObject* source, WorldObject* target, Map*, uint32 param1, uint32 param2, SpellEntry const*, ScriptInfo const* step)
        {
            WorldObject* searcher = source ? source : target;
            if (!searcher || !searcher->FindMap() || !step || !step->condition)
                return nullptr;
            std::list<Creature*> found;
            if (param1)
                searcher->GetCreatureListWithEntryInGrid(found, param1, float(param2));
            else
            {
                AnyCreatureInRange check(searcher, float(param2));
                MaNGOS::CreatureListSearcher<AnyCreatureInRange> s(found, check);
                Cell::VisitGridObjects(searcher, s, float(param2));
            }
            Creature* best = nullptr;
            float bestDist = 0.0f;
            for (Creature* c : found)
            {
                if (c == searcher || !IsConditionSatisfied(step->condition, c, searcher->GetMap(), searcher, CONDITION_FROM_DBSCRIPTS))
                    continue;
                float const d = searcher->GetDistance(c);
                if (!best || d < bestDist)
                {
                    best = c;
                    bestDist = d;
                }
            }
            return best;
        }
        bool CheckNearestGo(uint32 p1, uint32 p2, char const*, uint32) { return (sObjectMgr.GetGameObjectTemplate(p1) || sObjectMgr.IsExistingGameObjectId(p1)) && p2; }
        bool CheckNearestCreature(uint32 p1, uint32 p2, char const*, uint32) { return (!p1 || sObjectMgr.GetCreatureTemplate(p1)) && p2; }

        // TW 36 TARGET_T_UNIT_PASSING_CONDITION: param1 radius (0 = the map), param2 UPC_* flags, the step's condition the test.
        // The units earlier steps picked (SF_GENERAL_DISTINCT_TARGETS) are not left out: the core keeps no such list.
        WorldObject* ResolveUnitPassingCondition(WorldObject* source, WorldObject* target, Map* map, uint32 param1, uint32 param2, SpellEntry const*, ScriptInfo const* step)
        {
            if (!step || !step->condition)
                return nullptr;
            WorldObject* pSource = source ? source : target;
            Unit* pLeftOut = nullptr;
            if (param2 & UPC_NOT_VICTIM)
            {
                Unit* u = pSource ? pSource->ToUnit() : nullptr;
                if (!u)
                    return nullptr;
                pLeftOut = u->GetVictim();
            }
            WorldObject* const pConditionSource = ((param2 & UPC_STEP_SOURCE_CONDITION) && source) ? source : pSource;
            std::vector<std::pair<Unit*, float> > passing;
            CollectUnitsPassingCondition(pSource, map, param1, param2, step->condition, pConditionSource, CONDITION_FROM_DBSCRIPTS, passing);
            uint32 const keep = (param2 & UPC_COUNT_MASK) >> UPC_COUNT_SHIFT;
            if (keep && passing.size() > keep)
                passing.resize(keep);
            if (pLeftOut)
                passing.erase(std::remove_if(passing.begin(), passing.end(), [pLeftOut](std::pair<Unit*, float> const& e) { return e.first == pLeftOut; }), passing.end());
            if (passing.empty())
                return nullptr;
            if (param2 & UPC_RANDOM)
                return passing[urand(0, uint32(passing.size()) - 1)].first;
            std::pair<Unit*, float> const* best = &passing.front();
            if (param2 & (UPC_TOP_THREAT | UPC_NEAREST | UPC_FARTHEST | UPC_MOST_HEALTH))
                for (auto const& c : passing)
                {
                    if (param2 & UPC_TOP_THREAT) { if (c.second > best->second) best = &c; }
                    else if (param2 & UPC_MOST_HEALTH) { if (c.first->GetHealth() > best->first->GetHealth()) best = &c; }
                    else if (param2 & UPC_FARTHEST) { if (pSource->GetDistance(c.first) > pSource->GetDistance(best->first)) best = &c; }
                    else if (pSource->GetDistance(c.first) < pSource->GetDistance(best->first)) best = &c;
                }
            return best->first;
        }
        bool CheckUnitPassing(uint32 p1, uint32 p2, char const*, uint32)
        {
            if (p2 & ~uint32(UPC_MASK))
                return false;
            uint32 const sel = p2 & UPC_SELECT_MASK;
            if (sel & (sel - 1))
                return false;
            if (((p2 & UPC_COUNT_MASK) || (p2 & UPC_TOP_THREAT)) && !(p2 & UPC_THREAT_LIST))
                return false;
            return p1 || (p2 & UPC_THREAT_LIST) || (p2 & (UPC_PLAYERS | UPC_CREATURES)) == UPC_PLAYERS;
        }
    }

    void RegisterTargets()
    {
        McmRegisterTargetTypeStep(MCMT(28), &ResolveNearestGoWithCondition, &CheckNearestGo);
        McmRegisterTargetTypeStep(MCMT(29), &ResolveNearestCreatureWithCondition, &CheckNearestCreature);
        McmRegisterTargetTypeStep(MCMT(36), &ResolveUnitPassingCondition, &CheckUnitPassing);
        McmRegisterTargetType(MCMT(30), &ResolvePlayerInRange, &CheckPlayerInRange);
        McmRegisterTargetType(MCMT(31), &ResolveRemembered, &CheckRemembered);
        McmRegisterTargetType(MCMT(32), &ResolveSummoner, &CheckNoParameters);
        McmRegisterTargetType(MCMT(33), &ResolveGoUser, &CheckGoUser);
        McmRegisterTargetType(MCMT(42), &ResolveNthCreature, &CheckNthCreature);
        McmRegisterTargetType(MCMT(41), &ResolveOwningPlayer, &CheckNoParameters);
        McmRegisterTargetType(MCMT(43), &ResolveFriendlyHpMissing);
        McmRegisterTargetType(MCMT(44), &ResolveRandomUnfriendly, &CheckRandomUnfriendly);
    }
}
