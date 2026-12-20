/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2017-2018 Light's Hope <https://lightshope.org>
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

// MCM tier R: the condition evaluators (the rows layer, built only with MCM_ROWS_LAYER).
#include "McmTwDefine.h"
#include "McmProfile.h"
#include "Util.h"
#include "Utilities/Random.h"
#include "McmTwGenericInstance.h"
#include "McmTwCompat.h"
#include "Conditions.h"
#include "Unit.h"
#include "Player.h"
#include "GameEventMgr.h"
#include "LocalClock.h"
#include "SpellAuras.h"
#include "InstanceData.h"
#include "HardcodedEvents.h"
#include "World.h"
#include "BattleGround.h"
#include "CreatureGroups.h"
#include "Group.h"
#include "ScriptObjects.h"
#include "ScriptMgr.h"
#include "ScriptedInstance.h"
#include <algorithm>
#include <cmath>
#include <ctime>

// Actual evaluation of the condition done here.
bool ConditionEntry::Evaluate(WorldObject const* target, Map const* map, WorldObject const* source, ConditionSource conditionSourceType) const
{
    switch (m_condition)
    {
        case CONDITION_NOT:
        {
            // Third and fourth condition are optional
            if (m_value3 && sConditionStorage.LookupEntry<ConditionEntry>(m_value3)->Meets(target, map, source, conditionSourceType))
                return true;

            if (m_value4 && sConditionStorage.LookupEntry<ConditionEntry>(m_value4)->Meets(target, map, source, conditionSourceType))
                return true;

            return !sConditionStorage.LookupEntry<ConditionEntry>(m_value1)->Meets(target, map, source, conditionSourceType);
        }
        case CONDITION_OR:
        {
            // Third and fourth condition are optional
            if (m_value3 && sConditionStorage.LookupEntry<ConditionEntry>(m_value3)->Meets(target, map, source, conditionSourceType))
                return true;
            if (m_value4 && sConditionStorage.LookupEntry<ConditionEntry>(m_value4)->Meets(target, map, source, conditionSourceType))
                return true;

            return sConditionStorage.LookupEntry<ConditionEntry>(m_value1)->Meets(target, map, source, conditionSourceType) || sConditionStorage.LookupEntry<ConditionEntry>(m_value2)->Meets(target, map, source, conditionSourceType);
        }
        case CONDITION_AND:
        {
            // Third and fourth condition are optional
            bool extraConditionsSatisfied = true;
            if (m_value3)
                extraConditionsSatisfied = extraConditionsSatisfied && sConditionStorage.LookupEntry<ConditionEntry>(m_value3)->Meets(target, map, source, conditionSourceType);

            if (m_value4)
                extraConditionsSatisfied = extraConditionsSatisfied && sConditionStorage.LookupEntry<ConditionEntry>(m_value4)->Meets(target, map, source, conditionSourceType);

            return extraConditionsSatisfied && sConditionStorage.LookupEntry<ConditionEntry>(m_value1)->Meets(target, map, source, conditionSourceType) && sConditionStorage.LookupEntry<ConditionEntry>(m_value2)->Meets(target, map, source, conditionSourceType);
        }
        case CONDITION_NONE:
        {
            return true;                                    // empty condition, always met
        }
        case CONDITION_AURA:
        {
            if (m_value2 < EFFECT_INDEX_0)
                return target->ToUnit()->HasAura(m_value1);
            else
                return target->ToUnit()->HasAura(m_value1, SpellEffectIndex(m_value2));
        }
        case CONDITION_ITEM:
        {
            return target->ToPlayer()->HasItemCount(m_value1, m_value2);
        }
        case CONDITION_ITEM_EQUIPPED:
        {
            return target->ToPlayer()->HasItemWithIdEquipped(m_value1, 1);
        }
        case CONDITION_AREAID:
        {
            uint32 zone, area;
            WorldObject const* searcher = source ? source : target;
            searcher->GetZoneAndAreaId(zone, area);
            if (m_value2 == 1)                                  // the exact area only, not the zone
                return area == m_value1;
            return (zone == m_value1 || area == m_value1);
        }
        case CONDITION_REPUTATION_RANK_MIN:
        {
            FactionEntry const* faction = sObjectMgr.GetFactionEntry(m_value1);
            return (target->ToPlayer()->GetReputationMgr().GetRank(faction) >= ReputationRank(m_value2));
        }
        case CONDITION_TEAM:
        {
            if (Player const* pPlayer = target->ToUnit()->GetOwnerPlayerOrPlayerItself())
                return (pPlayer->GetTeam() == m_value1);
            return false;
        }
        case CONDITION_SKILL:
        {
            Player const* pPlayer = target->ToPlayer();
            // value3 1 reads the value with the temporary bonus (GetSkillValue), 0 the base value
            return (pPlayer->HasSkill(m_value1) && (m_value3 ? pPlayer->GetSkillValue(m_value1) : pPlayer->GetSkillValueBase(m_value1)) >= m_value2);
        }
        case CONDITION_QUESTREWARDED:
        {
            return target->ToPlayer()->GetQuestRewardStatus(m_value1);
        }
        case CONDITION_QUESTTAKEN:
        {
            return target->ToPlayer()->IsCurrentQuest(m_value1, m_value2);
        }
        case CONDITION_AD_COMMISSION_AURA:
        {
            Unit::SpellAuraHolderMap const& auras = target->ToPlayer()->GetSpellAuraHolderMap();
            for (const auto& aura : auras)
                if ((aura.second->GetSpellProto()->Attributes & SPELL_ATTR_CASTABLE_WHILE_MOUNTED || aura.second->GetSpellProto()->Attributes & SPELL_ATTR_IS_ABILITY) && aura.second->GetSpellProto()->SpellVisual == 3580)
                    return true;
            return false;
        }
        case CONDITION_WAR_EFFORT_STAGE:
        {
            uint32 stage = sObjectMgr.GetSavedVariable(VAR_WE_STAGE, 0);
            switch (m_value2)
            {
                case 0:
                    return stage == m_value1;
                case 1:
                    return stage >= m_value1;
                case 2:
                    return stage <= m_value1;
            }
            return false;
        }
        case CONDITION_ACTIVE_GAME_EVENT:
        {
            return sGameEventMgr.IsActiveEvent(m_value1);
        }
        case CONDITION_RACE_CLASS:
        {
            Player const* pPlayer = target->ToPlayer();
            return (!m_value1 || (pPlayer->GetRaceMask() & m_value1)) && (!m_value2 || (pPlayer->GetClassMask() & m_value2));
        }
        case CONDITION_LEVEL:
        {
            Unit const* pTarget = target->ToUnit();
            switch (m_value2)
            {
                case 0:
                    return pTarget->GetLevel() == m_value1;
                case 1:
                    return pTarget->GetLevel() >= m_value1;
                case 2:
                    return pTarget->GetLevel() <= m_value1;
            }
            return false;
        }
        case CONDITION_SOURCE_ENTRY:
        {
            return source->GetEntry() == m_value1;
        }
        case CONDITION_SPELL:
        {
            Player const* pPlayer = target->ToPlayer();
            switch (m_value2)
            {
                case 0:
                    return pPlayer->HasSpell(m_value1);
                case 1:
                    return !pPlayer->HasSpell(m_value1);
            }
            return false;
        }
        case CONDITION_INSTANCE_SCRIPT:
        {
            Player const* pPlayer = target  ? target->ToPlayer() : nullptr;
            if (!map)
                map = target ? target->GetMap() : source->GetMap();

            if (InstanceData const* data = map->GetInstanceData())
                return data->CheckConditionCriteriaMeet(pPlayer, m_value1, source, m_value2);
            return false;
        }
        case CONDITION_QUESTAVAILABLE:
        {
            return target->ToPlayer()->CanTakeQuest(sObjectMgr.GetQuestTemplate(m_value1), false);
        }
        case CONDITION_NEARBY_CREATURE:
        {
            return (bool)(target->FindNearestCreature(m_value1, m_value2, !m_value3, m_value4 ? target->ToCreature() : nullptr));
        }
        case CONDITION_NEARBY_GAMEOBJECT:
        {
            // value3 > 0 is the radius in hundredths of a yard and replaces value2's whole yards
            return (bool)(target->FindNearestGameObject(m_value1, m_value3 > 0 ? float(m_value3) / 100.0f : float(m_value2)));
        }
        case CONDITION_QUEST_NONE:
        {
            Player const* pPlayer = target->ToPlayer();
            // value2 1: a failed quest still in the log does not count as none
            if ((m_value2 & 1) && pPlayer->GetQuestStatus(m_value1) == QUEST_STATUS_FAILED)
                return false;
            return !pPlayer->IsCurrentQuest(m_value1) && !pPlayer->GetQuestRewardStatus(m_value1);
        }
        case CONDITION_ITEM_WITH_BANK:
        {
            return target->ToPlayer()->HasItemCount(m_value1, m_value2, true);
        }
        case CONDITION_ESCORT:
        {
            Creature const* pSource = ToCreature(source);
            Player const* pTarget = ToPlayer(target);

            if (m_value1 & CF_ESCORT_SOURCE_DEAD)
                if (!pSource || pSource->IsDead())
                    return true;

            if (m_value1 & CF_ESCORT_GROUP)
            {
                // the group test of the escort AI: lost when every online member is dead, away or off the quest
                if (!pTarget || !pTarget->IsInWorld() || !pSource)
                    return false;

                if (Group* pGroup = const_cast<Group*>(pTarget->GetGroup()))
                {
                    uint32 numberLost = 0;
                    uint32 numberOnline = 0;
                    for (GroupReference* pRef = pGroup->GetFirstMember(); pRef != nullptr; pRef = pRef->next())
                    {
                        Player* pMember = pRef->getSource();
                        if (!pMember)
                            continue;

                        ++numberOnline;
                        // the follower rule: a member within the distance is present, dead or alive
                        bool const absent = (m_value1 & CF_ESCORT_FOLLOWER) ? false : !pMember->IsAlive();
                        if (absent || !pSource->IsWithinDistInMap(pMember, m_value2) ||
                                (m_value3 && !pMember->IsCurrentQuest(m_value3)))
                            ++numberLost;
                    }
                    return numberLost >= numberOnline;
                }
                return ((m_value1 & CF_ESCORT_FOLLOWER) ? false : !pTarget->IsAlive()) || !pSource->IsWithinDistInMap(pTarget, m_value2);
            }

            if (m_value1 & CF_ESCORT_TARGET_DEAD)
                if (!pTarget || pTarget->IsDead() || !pTarget->IsInWorld())
                    return true;

            if (m_value2)
                if (!pSource || !pTarget || !pSource->IsWithinDistInMap(pTarget, m_value2))
                    return true;

            return false;
        }
        case CONDITION_CONTENT_PHASE:
        {
            switch (m_value2)
            {
                case 0:
                    return McmTw::GetContentPhase(sWorld) == m_value1;
                case 1:
                    return McmTw::GetContentPhase(sWorld) >= m_value1;
                case 2:
                    return McmTw::GetContentPhase(sWorld) <= m_value1;
            }
            return false;
        }
        case CONDITION_ACTIVE_HOLIDAY:
        {
            return sGameEventMgr.IsActiveHoliday(HolidayIds(m_value1));
        }
        case CONDITION_GENDER:
        {
            return target->GetGender() == m_value1;
        }
        case CONDITION_SKILL_BELOW:
        {
            Player const* pPlayer = target->ToPlayer();
            if (m_value2 == 1)
                return !pPlayer->HasSkill(m_value1);
            else
                return pPlayer->HasSkill(m_value1) && (m_value3 ? pPlayer->GetSkillValue(m_value1) : pPlayer->GetSkillValueBase(m_value1)) < m_value2;
        }
        case CONDITION_REPUTATION_RANK_MAX:
        {
            FactionEntry const* faction = sObjectMgr.GetFactionEntry(m_value1);
            return (target->ToPlayer()->GetReputationMgr().GetRank(faction) <= ReputationRank(m_value2));
        }
        case CONDITION_HAS_FLAG:
        {
            if (m_value1 <= OBJECT_FIELD_ENTRY || m_value1 >= source->GetValuesCount())
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "CONDITION_HAS_FLAG call for wrong field %u (max count: %u) in object (TypeId: %u).",
                              m_value1, source->GetValuesCount(), source->GetTypeId());
                return false;
            }
            return source->HasFlag(m_value1, m_value2);
        }
        case CONDITION_LAST_WAYPOINT:
        {
            uint32 const lastReachedWp = ((Creature*)source)->GetMotionMaster()->getLastReachedWaypoint();
            switch (m_value2)
            {
                case 0:
                    return m_value1 == lastReachedWp;
                case 1:
                    return m_value1 >= lastReachedWp;
                case 2:
                    return m_value1 <= lastReachedWp;
            }
            return false;
        }
        case CONDITION_MAP_ID:
        {
            uint32 mapId = map ? map->GetId() : (source ? source->GetMapId() : target->GetMapId());

            return mapId == m_value1;
        }
        case CONDITION_INSTANCE_DATA:
        {
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());

            if (InstanceData const* data = pMap->GetInstanceData())
            {
                switch (m_value3)
                {
                    case 0:
                        return const_cast<InstanceData*>(data)->GetData(m_value1) == m_value2;
                    case 1:
                        return const_cast<InstanceData*>(data)->GetData(m_value1) >= m_value2;
                    case 2:
                        return const_cast<InstanceData*>(data)->GetData(m_value1) <= m_value2;
                }
            }

            return false;
        }
        case CONDITION_MAP_EVENT_DATA:
        {
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());

            if (ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(m_value1))
            {
                switch (m_value4)
                {
                    case 0:
                        return pEvent->GetData(m_value2) == m_value3;
                    case 1:
                        return pEvent->GetData(m_value2) >= m_value3;
                    case 2:
                        return pEvent->GetData(m_value2) <= m_value3;
                }
            }
            return false;
        }
        case CONDITION_MAP_EVENT_ACTIVE:
        {
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());
            return pMap->GetScriptedMapEvent(m_value1);
        }
        case CONDITION_LINE_OF_SIGHT:
        {
            return source->IsWithinLOSInMap(target);
        }
        case CONDITION_DISTANCE:
        {
            // Value3 0x1 measures on the ground plane (GetDistance2d); the bounding radii count in both
            // Value3 0x2 measures centre to centre (SizeFactor::None); the whole yards truncate, so <= 27 is < 28
            // Value3 0x4 compares the distance as it is, not truncated to whole yards (the C++ reads GetDistance(...) <= 40.0f)
            // Value3 0x8 (with 0x4, modes 1 and 2) compares strictly: > and < (the C++ reads GetDistance(...) > 5.0f)
            // Value3 0x10 measures in combat reach (SizeFactor::CombatReach), as WorldObject::GetCombatDistance and CreatureAI::CanCastSpell's range check do
            SizeFactor const sizeFactor = (m_value3 & 0x10) ? SizeFactor::CombatReach : (m_value3 & 0x2) ? SizeFactor::None : SizeFactor::BoundingRadius;
            float const exactDistance = (m_value3 & 0x1) ? source->GetDistance2d(target, sizeFactor) : source->GetDistance(target, sizeFactor);
            if (m_value3 & 0x4)
            {
                float const limit = float(m_value1);
                switch (m_value2)
                {
                    case 0:
                        return exactDistance == limit;
                    case 1:
                        return (m_value3 & 0x8) ? exactDistance > limit : exactDistance >= limit;
                    case 2:
                        return (m_value3 & 0x8) ? exactDistance < limit : exactDistance <= limit;
                }
                return false;
            }
            uint32 distance = uint32(exactDistance);

            switch (m_value2)
            {
                case 0:
                    return distance == m_value1;
                case 1:
                    return distance >= m_value1;
                case 2:
                    return distance <= m_value1;
                case 3:                                     // the height difference
                    return std::fabs(source->GetPositionZ() - target->GetPositionZ()) <= m_value1;
            }
            return false;
        }
        case CONDITION_IS_MOVING:
        {
            return target->IsMoving();
        }
        case CONDITION_HAS_PET:
        {
            return target->ToUnit()->GetPet();
        }
        case CONDITION_HEALTH_PERCENT:
        {
            if (m_value3 & 0x4)
            {
                // Value3 0x4 counts value1 in tenths of a percent (666 = 66.6 %): GetHealthPercent() is compared with float(value1) / 10.0f, which is the float
                // 66.6f for 666, so the test is bit for bit the C++ GetHealthPercent() < 66.6f. 0x2 makes modes 1 and 2 strict (value2 2, value1 666, value3 0x6)
                float const hpPercent = target->ToUnit()->GetHealthPercent();
                float const limit = float(m_value1) / 10.0f;
                switch (m_value2)
                {
                    case 0:
                        return hpPercent == limit;
                    case 1:
                        return (m_value3 & 0x2) ? hpPercent > limit : hpPercent >= limit;
                    case 2:
                        return (m_value3 & 0x2) ? hpPercent < limit : hpPercent <= limit;
                }
                return false;
            }

            if (m_value3 & 0x1)
            {
                // Value3 0x1 compares the percent as it is, not truncated to a whole number (the C++ reads GetHealthPercent() <= 20.0f)
                // Value3 0x2 makes modes 1 and 2 strict (> and <), as GetHealthPercent() < 60.0f
                float const hpPercent = target->ToUnit()->GetHealthPercent();
                float const limit = float(m_value1);
                switch (m_value2)
                {
                    case 0:
                        return hpPercent == limit;
                    case 1:
                        return (m_value3 & 0x2) ? hpPercent > limit : hpPercent >= limit;
                    case 2:
                        return (m_value3 & 0x2) ? hpPercent < limit : hpPercent <= limit;
                }
                return false;
            }

            uint32 hp_percent = target->ToUnit()->GetHealthPercent();

            switch (m_value2)
            {
                case 0:
                    return hp_percent == m_value1;
                case 1:
                    return hp_percent >= m_value1;
                case 2:
                    return hp_percent <= m_value1;
            }
            return false;
        }
        case CONDITION_MANA_PERCENT:
        {
            if (m_value3 & 0x1)
            {
                // Value3 0x1 compares the percent as it is, not truncated to a whole number; 0x2 makes modes 1 and 2 strict (> and <), as for the health percent.
                // A unit with no mana pool has 0.0 percent here (mana above 0.0 is the C++ GetPower(POWER_MANA) != 0)
                Unit const* unit = target->ToUnit();
                uint32 const maxMana = unit->GetMaxPower(POWER_MANA);
                float const manaPercent = maxMana ? (unit->GetPower(POWER_MANA) * 100.0f) / maxMana : 0.0f;
                float const limit = float(m_value1);
                switch (m_value2)
                {
                    case 0:
                        return manaPercent == limit;
                    case 1:
                        return (m_value3 & 0x2) ? manaPercent > limit : manaPercent >= limit;
                    case 2:
                        return (m_value3 & 0x2) ? manaPercent < limit : manaPercent <= limit;
                }
                return false;
            }

            uint32 mana_percent = target->ToUnit()->GetPowerPercent(POWER_MANA);

            switch (m_value2)
            {
                case 0:
                    return mana_percent == m_value1;
                case 1:
                    return mana_percent >= m_value1;
                case 2:
                    return mana_percent <= m_value1;
            }
            return false;
        }
        case CONDITION_IS_IN_COMBAT:
        {
            return target->ToUnit()->IsInCombat();
        }
        case CONDITION_IS_HOSTILE_TO:
        {
            if (m_value1 == 1)                              // not friendly: neutral counts as well, as an "unfriendly" unit search
                return !source->IsFriendlyTo(target);
            if (m_value1 == 2)                              // the attack test of a hostile pick (the target must be a Unit; IsValidAttackTarget needs one)
                return target->IsUnit() && source->IsValidAttackTarget(target->ToUnit());
            return target->IsHostileTo(source->ToUnit());
        }
        case CONDITION_IS_IN_GROUP:
        {
            return target->ToPlayer()->GetGroup();
        }
        case CONDITION_IS_ALIVE:
        {
            return target->ToUnit()->IsAlive();
        }
        case CONDITION_MAP_EVENT_TARGETS:
        {
            bool bSatisfied = true;
            Map* pMap = const_cast<Map*>(map ? map : (source ? source->GetMap() : target->GetMap()));
            if (ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(m_value1))
            {
                // value3 0x1: the event's main target is read as well (an unset one is skipped); value3 0x2: an object that is gone from the map fails
                if ((m_value3 & 0x1) && !pEvent->m_Target.IsEmpty())
                {
                    WorldObject* pMain = pMap->GetWorldObject(pEvent->m_Target);
                    if (pMain)
                        bSatisfied = sConditionStorage.LookupEntry<ConditionEntry>(m_value2)->Meets(pMain, map, source, conditionSourceType);
                    else if (m_value3 & 0x2)
                        bSatisfied = false;
                    if (!bSatisfied)
                        return false;
                }

                for (const auto& eventTarget : pEvent->m_vTargets)
                {
                    WorldObject* pObject = pMap->GetWorldObject(eventTarget.target);

                    if (pObject)
                        bSatisfied = bSatisfied && sConditionStorage.LookupEntry<ConditionEntry>(m_value2)->Meets(pObject, map, source, conditionSourceType);
                    else if (m_value3 & 0x2)
                        bSatisfied = false;

                    if (!bSatisfied)
                        return false;
                }
            }
            return bSatisfied;
        }
        case CONDITION_CANT_PATH_TO_VICTIM:
        {
            return source->ToUnit()->CantPathToVictim();
        }
        case CONDITION_IS_PLAYER:
        {
            // value1 2: the target is a pet or a totem, whoever owns it (Creature::IsPet() is true for a guardian too)
            if (m_value1 == IS_PLAYER_PET_OR_TOTEM)
                return target->IsCreature() && (static_cast<Creature const*>(target)->IsPet() || static_cast<Creature const*>(target)->IsTotem());
            return m_value1 ? (target->IsUnit() ? static_cast<Unit const*>(target)->IsCharmerOrOwnerPlayerOrPlayerItself() : false) : target->IsPlayer();
        }
        case CONDITION_OBJECT_IS_SPAWNED:
        {
            return target->ToGameObject()->isSpawned();
        }
        case CONDITION_OBJECT_LOOT_STATE:
        {
            return target->ToGameObject()->getLootState() == m_value1;
        }
        case CONDITION_OBJECT_FIT_CONDITION:
        {
            Map* pMap = const_cast<Map*>(map ? map : (source ? source->GetMap() : target->GetMap()));
            if (GameObjectData const* pGameObjectData = sObjectMgr.GetGOData(m_value1))
                if (GameObject* pGameObject = pMap->GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, pGameObjectData->id, uint32(m_value1))))
                    return sConditionStorage.LookupEntry<ConditionEntry>(m_value2)->Meets(pGameObject, map, source, conditionSourceType);
            return false;
        }
        case CONDITION_PVP_RANK:
        {
            int8 visualRank = target->ToPlayer()->GetHonorMgr().GetRank().visualRank;
            switch (m_value2)
            {
                case 0:
                    return visualRank == int8(m_value1);
                case 1:
                    return visualRank >= int8(m_value1);
                case 2:
                    return visualRank <= int8(m_value1);
            }
            return false;
        }
        case CONDITION_DB_GUID:
        {
            if (GameObject const* pGo = source->ToGameObject())
            {
                if (uint32 dbGuid = pGo->GetDBTableGUIDLow())
                    return (dbGuid == m_value1) || (dbGuid == m_value2) || (dbGuid == m_value3) || (dbGuid == m_value4);
            }
            else if (Creature const* pCreature = source->ToCreature())
            {
                if (uint32 dbGuid = pCreature->GetDBTableGUIDLow())
                    return (dbGuid == m_value1) || (dbGuid == m_value2) || (dbGuid == m_value3) || (dbGuid == m_value4);
            }
            return false;
        }
        case CONDITION_LOCAL_TIME:
        {
            time_t rawtime;

            if (map)
                rawtime = McmTw::GetMapTime(map);
            else
                time(&rawtime);

            std::tm const tmv = LocalClock::Local(rawtime);

            return (tmv.tm_hour >= m_value1) &&
                   ((tmv.tm_hour > m_value1) || (tmv.tm_min >= m_value2)) &&
                   (tmv.tm_hour <= m_value3) &&
                   ((tmv.tm_hour < m_value3) || (tmv.tm_min <= m_value4));
        }
        case CONDITION_DISTANCE_TO_POSITION:
        {
            return target->GetDistance3dToCenter(m_value1, m_value2, m_value3) <= m_value4;
        }
        case CONDITION_OBJECT_GO_STATE:
        {
            return target->ToGameObject()->GetGoState() == m_value1;
        }
#if 0   // GAP: id 11 is upstream's own CONDITION_SAVED_VARIABLE (different semantics); the TW sum form is not registered on the upstream core
        case CONDITION_SAVED_VARIABLE:
        {
            // the sum of up to three saved variables (an unset one counts 0) reaches the threshold; the reverse flag asks for "below"
            uint64 sum = sObjectMgr.GetSavedVariable(uint32(m_value1), 0);
            if (m_value2)
                sum += sObjectMgr.GetSavedVariable(uint32(m_value2), 0);
            if (m_value3)
                sum += sObjectMgr.GetSavedVariable(uint32(m_value3), 0);
            return sum >= uint64(m_value4);
        }
#endif
        case CONDITION_SAVED_VARIABLE_BIT:
        {
            // IsValid keeps value2 within 0 to 31 and value3 within 0 to 1; the variable is a uint32 and an unset one counts 0
            bool const bitSet = ((sObjectMgr.GetSavedVariable(uint32(m_value1), 0) >> uint32(m_value2)) & 1) != 0;
            return m_value3 ? !bitSet : bitSet;
        }
        case CONDITION_THREAT_LIST_COUNT:
        {
            // trt TE-M4 / MCM-1053: the same list size the Twins' C++ reads (boss_twinemperors.cpp, GetPlayerInP2PRange)
            uint32 const count = uint32(source->ToUnit()->GetThreatManager().getThreatList().size());
            return m_value2 ? count > uint32(m_value1) : count <= uint32(m_value1);
        }
        case CONDITION_HAS_AURA_TYPE:
        {
            // IsValid keeps value1 within 1 to TOTAL_AURAS - 1; the target is a Unit (CONDITION_REQ_TARGET_UNIT)
            return target->ToUnit()->HasAuraType(AuraType(m_value1));
        }
        case CONDITION_IMMUNE_TO_DAMAGE:
        {
            // IsValid keeps value1 a mask within the seven schools; the target is a Unit (CONDITION_REQ_TARGET_UNIT). No spell info
            return target->ToUnit()->IsImmuneToDamage(SpellSchoolMask(m_value1));
        }
        case CONDITION_IS_CHARMED:
        {
            // no values; the target is a Unit (CONDITION_REQ_TARGET_UNIT)
            return target->ToUnit()->IsCharmed();
        }
        case CONDITION_AURA_STACKS:
        {
            // IsValid keeps value1 an existing spell, value2 at least 0 and value3 within 0-2; the target is a Unit (CONDITION_REQ_TARGET_UNIT). No holder is 0 stacks.
            SpellAuraHolder const* pHolder = target->ToUnit()->GetSpellAuraHolder(uint32(m_value1));
            int32 const stacks = pHolder ? int32(pHolder->GetStackAmount()) : 0;
            switch (m_value3)
            {
                case 0:
                    return stacks == m_value2;
                case 1:
                    return stacks >= m_value2;
                case 2:
                    return stacks <= m_value2;
            }
            return false;
        }
        case CONDITION_SIDE_OF_LINE:
        {
            // IsValid keeps the two points apart; the same cross product as Geometry::IsPointLeftOfLine, the values in hundredths of a yard
            float const x1 = float(m_value1) / 100.0f;
            float const y1 = float(m_value2) / 100.0f;
            float const x2 = float(m_value3) / 100.0f;
            float const y2 = float(m_value4) / 100.0f;
            return (x2 - x1) * (target->GetPositionY() - y1) - (y2 - y1) * (target->GetPositionX() - x1) > 0.0f;
        }
        case CONDITION_PLAYER_STATE:
        {
            // IsValid keeps value1 within ConditionPlayerState; the target is a Player (CONDITION_REQ_TARGET_PLAYER)
            Player const* pPlayer = target->ToPlayer();
            switch (m_value1)
            {
                case PLAYER_STATE_GAME_MASTER:
                    return pPlayer->IsGameMaster();
                case PLAYER_STATE_TELEPORTING:
                    return pPlayer->IsBeingTeleported();
                case PLAYER_STATE_LAUNCHED_FALLING:
                    return pPlayer->IsLaunched() && pPlayer->IsFalling();
                case PLAYER_STATE_GOD:
                    return pPlayer->GetInvincibilityHpThreshold() != 0;
                case PLAYER_STATE_HARDCORE:
                    return McmTw::IsHardcore(pPlayer);
            }
            return false;
        }
        case CONDITION_POWER_TYPE:
        {
            // IsValid keeps value1 within 0 to MAX_POWERS - 1; the target is a Unit (CONDITION_REQ_TARGET_UNIT)
            return int32(target->ToUnit()->GetPowerType()) == m_value1;
        }
        case CONDITION_QUEST_OBJECTIVE_SHORT:
        {
            // IsValid keeps value1 a quest and value2 0 to 4; the source and the target are in hand (CONDITION_REQ_BOTH_WORLDOBJECTS), the target must be a Player and the source a Creature or GameObject
            Player const* pPlayer = target->ToPlayer();
            if (!pPlayer || !(source->IsGameObject() || source->IsCreature()))
                return false;
            Quest const* pQuest = sObjectMgr.GetQuestTemplate(m_value1);
            QuestStatusData const* pStatus = pPlayer->GetQuestStatusData(m_value1);
            if (!pQuest || !pStatus || pStatus->m_status != QUEST_STATUS_INCOMPLETE)
                return false;
            int32 const wanted = source->IsGameObject() ? -int32(source->GetEntry()) : int32(source->GetEntry());
            for (uint32 objective = 0; objective < QUEST_OBJECTIVES_COUNT; ++objective)
            {
                if (m_value2 && objective != m_value2 - 1)
                    continue;
                if (pQuest->ReqCreatureOrGOId[objective] == wanted && pStatus->m_creatureOrGOcount[objective] < pQuest->ReqCreatureOrGOCount[objective])
                    return true;
            }
            return false;
        }
        case CONDITION_IS_VICTIM_OF_MAP_EVENT_TARGET:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT); the event's unit is read at this moment, as the other map event conditions read it
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());
            ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(m_value1);
            if (!pEvent)
                return false;
            Unit const* pEventUnit = ToUnit(m_value2 ? pEvent->GetSourceObject() : pEvent->GetTargetObject());
            return pEventUnit && pEventUnit->GetVictim() == target->ToUnit();
        }
        case CONDITION_RANGED_WEAPON_SCHOOL:
        {
            // IsValid keeps value1 a mask within the seven schools; the target is a Player (CONDITION_REQ_TARGET_PLAYER). Wands carry one damage line, the first is read
            Player const* pPlayer = target->ToPlayer();
            Item const* pWeapon = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED);
            if (!pWeapon || !pWeapon->GetProto())
                return false;
            uint32 const school = pWeapon->GetProto()->Damage[0].DamageType;
            return school < MAX_SPELL_SCHOOL && (uint32(m_value1) & (1u << school));
        }
        case CONDITION_MELEE_REACH:
        {
            // the source (a Unit, CONDITION_REQ_SOURCE_UNIT) reaches a unit with its melee auto attack, in LoS when value2 has 0x1
            Unit const* pReacher = source->ToUnit();
            bool const needLoS = (m_value2 & MELEE_REACH_LOS) != 0;

            if (m_value1 == 0)
            {
                Unit const* pTarget = target ? target->ToUnit() : nullptr;
                return pTarget && pReacher->CanReachWithMeleeAutoAttack(pTarget) && (!needLoS || pReacher->IsWithinLOSInMap(pTarget));
            }

            uint32 const classMask = uint32(m_value2) & MELEE_REACH_CLASS_MASK;
            if (m_value1 == 1)
            {
                Unit const* pVictim = pReacher->GetVictim();
                return pVictim && pVictim->IsAlive() && IsMeleeReachClassEligible(pVictim, classMask) &&
                       pReacher->CanReachWithMeleeAutoAttack(pVictim) && (!needLoS || pReacher->IsWithinLOSInMap(pVictim));
            }

            // value1 2: any unit on the source's threat list
            if (!pReacher->CanHaveThreatList())
                return false;
            for (HostileReference const* pRef : pReacher->GetThreatManager().getThreatList())
            {
                Unit const* pUnit = pReacher->GetMap()->GetUnit(pRef->getUnitGuid());
                if (pUnit && pUnit->IsAlive() && IsMeleeReachClassEligible(pUnit, classMask) &&
                    pReacher->CanReachWithMeleeAutoAttack(pUnit) && (!needLoS || pReacher->IsWithinLOSInMap(pUnit)))
                    return true;
            }
            return false;
        }
        case CONDITION_UNIT_COUNT:
        {
            // the units around the source (players, or the creatures of an entry), filtered by value4, compared with value1
            uint32 const flags = uint32(m_value4);
            float radius = float(m_value2);
            bool wholeMap = m_value2 == 0;
            if (flags & UNIT_COUNT_MELEE_RADIUS)
            {
                // the reach is a Unit's
                Unit const* pSourceUnit = source->ToUnit();
                if (!pSourceUnit)
                    return false;
                radius = pSourceUnit->GetMeleeReach();
                wholeMap = false;
            }

            auto const isCounted = [&](Unit const* pUnit) -> bool
            {
                if (!pUnit)
                    return false;
                if ((flags & UNIT_COUNT_ALIVE) && !pUnit->IsAlive())
                    return false;
                if ((flags & UNIT_COUNT_NO_GM) && pUnit->IsPlayer() && pUnit->ToPlayer()->IsGameMaster())
                    return false;
                if ((flags & UNIT_COUNT_NOT_SELF) && static_cast<WorldObject const*>(pUnit) == source)
                    return false;
                if ((flags & UNIT_COUNT_FIGHTING) && (!pUnit->IsInCombat() || pUnit->GetHealth() == 0))
                    return false;
                if ((flags & UNIT_COUNT_NOT_ISOLATED) && pUnit->HasUnitState(UNIT_STATE_ISOLATED))
                    return false;
                if (!wholeMap && !source->IsWithinDistInMap(pUnit, radius, true))
                    return false;
                if ((flags & UNIT_COUNT_IN_LOS) && !source->IsWithinLOSInMap(pUnit))
                    return false;
                return true;
            };

            uint32 count = 0;
            if (m_value3 == 0)
            {
                for (auto const& ref : source->GetMap()->GetPlayers())
                    if (isCounted(ref.getSource()))
                        ++count;
            }
            else
            {
                // the grid search is a 2D superset of the 3D test above (the same bounding radii); 0 yards asks for as much as the grid search allows
                std::list<Creature*> creatures;
                source->GetCreatureListWithEntryInGrid(creatures, uint32(m_value3), wholeMap ? float(MAX_VISIBILITY_DISTANCE) : radius);
                for (Creature const* pCreature : creatures)
                    if (isCounted(pCreature))
                        ++count;
            }

            return (flags & UNIT_COUNT_MORE_THAN) ? count > uint32(m_value1) : count >= uint32(m_value1);
        }
        case CONDITION_UNITS_PASSING_CONDITION:
        {
            // IsValid keeps value1 an existing condition below this entry, value2 >= 0, value3 within 0xB and value4 >= 1 (and a radius for creatures); the source is a WorldObject (CONDITION_REQ_SOURCE_WORLDOBJECT)
            // The walk is TARGET_T_UNIT_PASSING_CONDITION's, so the inner condition is tested as it tests it: the candidate as the target, the source of this condition as the source.
            WorldObject* const pSearcher = const_cast<WorldObject*>(source);
            std::vector<std::pair<Unit*, float> > passing;
            CollectUnitsPassingCondition(pSearcher, pSearcher->GetMap(), uint32(m_value2), uint32(m_value3), uint32(m_value1), pSearcher, conditionSourceType, passing);
            return passing.size() >= uint32(m_value4);
        }
        case CONDITION_OBJECT_DATA:
        {
            // the number kept by SCRIPT_COMMAND_SET_OBJECT_DATA on the target
            int32 const data = McmTw::GetScriptData(target, uint32(m_value1));
            switch (m_value3)
            {
                case 0:
                    return data == m_value2;
                case 1:
                    return data >= m_value2;
                case 2:
                    return data <= m_value2;
            }
            return false;
        }
        case CONDITION_NEARBY_PLAYER:
        {
            // a minimum count of 2 or more counts the players; 0 or 1 asks whether there is one
            if (m_value3 >= 2)
                return McmTw::CountNearbyPlayers(target, float(m_value2), uint32(m_value1)) >= uint32(m_value3);

            switch (m_value1)
            {
                case 0:
                    return (bool)target->FindNearestPlayer(m_value2);
                case 1:
                    return (bool)target->ToUnit()->FindNearestHostilePlayer(m_value2);
                case 2:
                    return (bool)target->ToUnit()->FindNearestFriendlyPlayer(m_value2);
            }
            return false;
        }
        case CONDITION_CREATURE_GROUP_MEMBER:
        {
            CreatureGroup const* pGroup = source->ToCreature()->GetCreatureGroup();
            if (!pGroup)
                return false;
            return !m_value1 || pGroup->GetOriginalLeaderGuid().GetCounter() == m_value1;
        }
        case CONDITION_CREATURE_GROUP_DEAD:
        {
            CreatureGroup const* pGroup = static_cast<Creature const*>(source)->GetCreatureGroup();
            if (!pGroup)
                return true;

            if (pGroup->GetLeaderGuid() != source->GetObjectGuid())
                if (Creature* pLeader = source->GetMap()->GetCreature(pGroup->GetLeaderGuid()))
                    if (pLeader->IsAlive())
                        return false;

            for (auto const& itr : pGroup->GetMembers())
                if (itr.first != source->GetObjectGuid())
                    if (Creature* pMember = source->GetMap()->GetCreature(itr.first))
                        if (pMember->IsAlive())
                            return false;

            return true;
        }
        case CONDITION_BG_EVENT_ACTIVE:
        {
            if (!map)
                map = target ? target->GetMap() : source->GetMap();

            if (!map->IsBattleGround())
                return false;

            return ((BattleGroundMap*)map)->GetBG()->IsActiveEvent(m_value1, m_value2);
        }
        case CONDITION_STAND_STATE:
        {
            return target->ToUnit()->GetStandState() == m_value1;
        }
        case CONDITION_SCRIPT_LOADED:
        {
            if (Creature const* pCreature = target->ToCreature())
                return McmTw::IsScriptLoaded(pCreature->GetScriptId());
            if (GameObject const* pGo = target->ToGameObject())
                return McmTw::IsScriptLoaded(pGo->GetGOInfo()->ScriptId);
            return false;
        }
        case CONDITION_INSTANCE_SCRIPTED:
        {
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());
            InstanceData const* data = pMap->GetInstanceData();
            return data && !dynamic_cast<McmGenericInstanceData const*>(data);
        }
        case CONDITION_FACING:
            return McmTw::isFacing(target, source->GetPosition());
        case CONDITION_HEALTH_BELOW_MARK:
        {
            Creature const* pCreature = source->ToCreature();
            if (!McmTw::GetHealthMark(pCreature))
                return false;
            if (McmTw::IsHealthMarkPercent(pCreature))
            {
                // a percent mark: the loss in percent points since the mark, a float test as the percent itself is
                float const loss = float(McmTw::GetHealthMark(pCreature)) - pCreature->GetHealthPercent();
                return m_value2 == 1 ? loss >= float(m_value1) : loss > float(m_value1);
            }
            if (m_value2 == 1)
            {
                // inclusive and exact in integers: the loss since the mark is at least value1 percent of the max health
                uint32 const mark = McmTw::GetHealthMark(pCreature);
                uint32 const health = pCreature->GetHealth();
                return mark > health && uint64(mark - health) * 100 >= uint64(pCreature->GetMaxHealth()) * m_value1;
            }
            return float(McmTw::GetHealthMark(pCreature)) - float(pCreature->GetMaxHealth()) * float(m_value1) / 100.0f > float(pCreature->GetHealth());
        }
        case CONDITION_SOURCE_SELECTS_TARGET:
        {
            // UNIT_FIELD_TARGET: for a player the unit he has selected.
            Unit const* pUnit = source->ToUnit();
            return pUnit && pUnit->GetTargetGuid() == target->GetObjectGuid();
        }
        case CONDITION_DISTANCE_2D_TO_POSITION:
            // Hundredths of a yard for x and y; IsWithinDist2d adds the bounding radius.
            return source->IsWithinDist2d(float(m_value1) / 100.0f, float(m_value2) / 100.0f, float(m_value3));
        case CONDITION_POSITION_Z:
        {
            // Strict on both sides. value3 picks the axis, 0 z, 1 x, 2 y (IsValid keeps it within 0-2)
            float coordinate = m_value3 == 1 ? target->GetPositionX() : (m_value3 == 2 ? target->GetPositionY() : target->GetPositionZ());
            // value4 1 reads the target's coordinate relative to the source's (e.g. the victim more than 5 yd above)
            if (m_value4)
            {
                if (!source)
                    return false;
                coordinate -= m_value3 == 1 ? source->GetPositionX() : (m_value3 == 2 ? source->GetPositionY() : source->GetPositionZ());
            }
            return m_value2 ? coordinate < float(m_value1) : coordinate > float(m_value1);
        }
        case CONDITION_THREAT_ABOVE_STORED:
        {
            // The source's threat manager keeps the value (SCRIPT_COMMAND_THREAT_STORE, keyed target and slot); read, not taken.
            // The requirement only says both objects exist, so the types are checked here.
            Creature const* pCreature = source->ToCreature();
            Unit const* pUnit = target->ToUnit();
            if (!pCreature || !pUnit)
                return false;
            ThreatManager& threatManager = const_cast<Creature*>(pCreature)->GetThreatManager();
            float stored;
            if (!McmTw::peekStoredThreat(threatManager, pUnit->GetObjectGuid(), uint32(m_value1), stored) || !McmTw::isOnThreatList(threatManager, const_cast<Unit*>(pUnit)))
                return false;
            return threatManager.getThreat(const_cast<Unit*>(pUnit)) > stored + float(m_value2);
        }
        case CONDITION_LUNATIC:
        {
            Player const* pPlayer = target->ToPlayer();
            if (!McmTw::HasChallenge(pPlayer, CHALLENGE_LUNATIC))
                return false;

            if (m_value1 != 1)
                return true;

            Group const* pGroup = pPlayer->GetGroup();
            if (!pGroup)
                return true;

            WorldObject const* pRewardSource = source ? source : target;
            for (GroupReference* itr = const_cast<Group*>(pGroup)->GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                Player const* pGroupMember = itr->getSource();
                if (!pGroupMember)
                    continue;

                if (pRewardSource && (!pGroupMember->IsInWorld() || !pGroupMember->IsAtGroupRewardDistance(pRewardSource)))
                    continue;

                if (!McmTw::HasChallenge(pGroupMember, CHALLENGE_LUNATIC))
                    return false;
            }

            return true;
        }
        // one fenced block per group for the cases of its conditions (docs/script-table-groups.md)
        // ---- group: A22/A23 (reserved ids) ---- begin
        // the Evaluate cases of the conditions 95-97 go here
        // ---- group: A22/A23 (reserved ids) ---- end

        // ---- group: C'Thun (B3xx) ---- begin
        // the Evaluate cases of the conditions 98-100 go here
        // ---- group: C'Thun (B3xx) ---- end

        // ---- group: AQ20 (B3xx) ---- begin
        // the Evaluate cases of the conditions 101-103 go here
        // ---- group: AQ20 (B3xx) ---- end

        // ---- group: spare1 ---- begin
        // the Evaluate cases of the conditions 104-106 go here
        case CONDITION_FIGHT_STATE:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT)
            Unit const* pUnit = target->ToUnit();
            Creature const* pCreature = pUnit->ToCreature();
            switch (m_value1)
            {
                case FIGHT_STATE_HAS_VICTIM:
                    return pUnit->GetVictim() != nullptr;
                case FIGHT_STATE_EVADING:
                    return pCreature && pCreature->IsInEvadeMode();
                case FIGHT_STATE_FIGHTING_OR_EVADING:
                    return pUnit->IsInCombat() || (pCreature && pCreature->IsInEvadeMode());
            }
            return false;
        }
        case CONDITION_IS_CASTING:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT). value1 0: a delayed (launched) spell does not count, a channel and an auto-repeat spell do.
            // value1 1 = withDelayed: a launched spell still in flight (Slime Stream, speed 20) counts too
            return target->ToUnit()->IsNonMeleeSpellCasted(m_value1 == IS_CASTING_WITH_DELAYED);
        }
        case CONDITION_IS_CASTER:
        {
            // no values; the target is a Unit (CONDITION_REQ_TARGET_UNIT). The test Creature::GetHostileCasterInRange and
            // GetHostileCaster make of each unit on the threat list
            return target->ToUnit()->IsCaster();
        }
        // ---- group: spare1 ---- end

        // ---- group: spare2 ---- begin
        // the Evaluate cases of the conditions 107-109 go here
        case CONDITION_CHANCE_FRACTION:
        {
            // IsValid keeps 1 <= value1 <= value2 <= 10000
            return urand(0, uint32(m_value2) - 1) < uint32(m_value1);
        }
        case CONDITION_MOTION_TYPE:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT); IsValid keeps value1 within 0 to DISTANCING_MOTION_TYPE and value2 within 0 to 1
            bool const isType = target->ToUnit()->GetMotionMaster()->GetCurrentMovementGeneratorType() == MovementGeneratorType(m_value1);
            return m_value2 ? !isType : isType;
        }
        case CONDITION_IS_MAP_EVENT_TARGET:
        {
            // true when the event is active and the target is its target (value2 1: or one of its extra targets); with value3 1 also when no such event is active
            Map const* pMap = map ? map : (source ? source->GetMap() : target->GetMap());
            ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(m_value1);
            if (!pEvent)
                return m_value3 == 1;
            ObjectGuid const guid = target->GetObjectGuid();
            if (pEvent->m_Target == guid)
                return true;
            if (m_value2 == 1)
            {
                for (const auto& eventTarget : pEvent->m_vTargets)
                    if (eventTarget.target == guid)
                        return true;
            }
            return false;
        }
        // ---- group: spare2 ---- end

        // ---- group: batch 6 ---- begin
        case CONDITION_ITEM_COUNT_IN_SLOTS:
        {
            // the target is a Player (CONDITION_REQ_TARGET_PLAYER); IsValid keeps value1 within 1 to the slot count of value2 and value2 within 0 to 1
            Player const* player = target->ToPlayer();
            uint8 const first = m_value2 ? uint8(EQUIPMENT_SLOT_START) : uint8(INVENTORY_SLOT_ITEM_START);
            uint8 const end = m_value2 ? uint8(EQUIPMENT_SLOT_END) : uint8(INVENTORY_SLOT_ITEM_END);
            int32 count = 0;
            for (uint8 slot = first; slot < end; ++slot)
                if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    ++count;
            return count >= m_value1;
        }
        case CONDITION_PET_TYPE:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT); IsValid keeps value1 within 0 to 1. A guardian is a Pet of type GUARDIAN_PET and never counts
            if (m_value1 == PET_TYPE_TOTEM)
                return McmTw::IsTotem(target);
            Pet const* pet = target->ToPet();
            return pet && (McmTw::getPetType(pet) == SUMMON_PET || McmTw::getPetType(pet) == HUNTER_PET);
        }
        // ---- group: batch 6 ---- end

        // ---- group: batch 7 ---- begin
        case CONDITION_TIME_IN_HOUR:
        {
            // the time as CONDITION_LOCAL_TIME reads it; IsValid keeps the four values within 0 to 59 and the start not after the end
            time_t rawtime;

            if (map)
                rawtime = McmTw::GetMapTime(map);
            else
                time(&rawtime);

            std::tm const tmv = LocalClock::Local(rawtime);

            int32 const now = tmv.tm_min * 60 + tmv.tm_sec;
            return now >= m_value1 * 60 + m_value2 && now <= m_value3 * 60 + m_value4;
        }
        // ---- group: batch 7 ---- end

        // ---- group: event schedule ---- begin
        case CONDITION_LOCAL_WEEK:
        {
            // the week as the Darkmoon Faire counts it; IsValid keeps value1 within 0 to 2 and value2 within 1 to 127
            time_t rawtime;

            if (map)
                rawtime = McmTw::GetMapTime(map);
            else
                time(&rawtime);

            std::tm const tmv = LocalClock::Local(rawtime);

            int32 const week = ((tmv.tm_yday - tmv.tm_wday + 7) / 7) + 1;
            if (m_value1 == 1 && (week % 2) == 0)
                return false;
            if (m_value1 == 2 && (week % 2) != 0)
                return false;
            return (m_value2 & (1 << tmv.tm_wday)) != 0;
        }
        case CONDITION_SPELL_COOLDOWN:
        {
            // the target is a Unit (CONDITION_REQ_TARGET_UNIT); IsValid keeps value1 not 0 and every value a spell id or 0
            Unit const* unit = target->ToUnit();
            return unit && ((m_value1 && McmTw::HasSpellCooldown(unit, uint32(m_value1))) ||
                            (m_value2 && McmTw::HasSpellCooldown(unit, uint32(m_value2))) ||
                            (m_value3 && McmTw::HasSpellCooldown(unit, uint32(m_value3))) ||
                            (m_value4 && McmTw::HasSpellCooldown(unit, uint32(m_value4))));
        }
        case CONDITION_SAVED_VARIABLE_BEFORE_NOW:
        {
            // an unset variable counts 0, so it lies before now
            return time_t(sObjectMgr.GetSavedVariable(uint32(m_value1), 0)) < time(nullptr);
        }
        // ---- group: event schedule ---- end

        // ---- group: unit geometry ---- begin
        case CONDITION_IS_BETWEEN:
        {
            // IsValid keeps value1 an existing condition below this entry, value2 >= 0, value3 0 or 1 and value4 0; the source is a WorldObject (CONDITION_REQ_SOURCE_WORLDOBJECT)
            Map* const pMap = source->GetMap();
            Player const* pPartner = nullptr;
            for (auto const& ref : pMap->GetPlayers())
            {
                Player const* pPlayer = ref.getSource();
                if (!pPlayer || pPlayer == source || !pPlayer->IsInWorld())
                    continue;
                if (IsConditionSatisfied(uint32(m_value1), pPlayer, pMap, source, conditionSourceType))
                {
                    pPartner = pPlayer;
                    break;
                }
            }
            if (!pPartner)
                return false;
            if (m_value3 == 1)
                return true;
            if (!target)
                return false;

            float halfWidth = float(m_value2) / 100.0f;
            if (!m_value2)
            {
                Unit const* pUnit = target->ToUnit();
                if (!pUnit)
                    return false;
                halfWidth = std::max(pUnit->GetCombatReach(), pUnit->GetObjectBoundingRadius());
            }

            // the target projected onto the segment source -> partner, in 2D
            float const deltaX = pPartner->GetPositionX() - source->GetPositionX();
            float const deltaY = pPartner->GetPositionY() - source->GetPositionY();
            float const lengthSq = deltaX * deltaX + deltaY * deltaY;
            if (lengthSq <= 0.001f)
                return false;
            float const projection = ((target->GetPositionX() - source->GetPositionX()) * deltaX + (target->GetPositionY() - source->GetPositionY()) * deltaY) / lengthSq;
            if (projection < 0.0f || projection > 1.0f)
                return false;
            float const distanceX = target->GetPositionX() - (source->GetPositionX() + projection * deltaX);
            float const distanceY = target->GetPositionY() - (source->GetPositionY() + projection * deltaY);
            return distanceX * distanceX + distanceY * distanceY <= halfWidth * halfWidth;
        }
        case CONDITION_UNIT_CLUSTER:
        {
            // IsValid keeps value1 an existing condition below this entry, value2 >= 0, value3 2 to 8 and value4's kind within 0xB (a radius unless players only)
            WorldObject* const pSearcher = const_cast<WorldObject*>(source);
            std::vector<std::pair<Unit*, float> > passing;
            CollectUnitsPassingCondition(pSearcher, pSearcher->GetMap(), uint32(m_value4) >> 8, uint32(m_value4) & 0xFF, uint32(m_value1), pSearcher, conditionSourceType, passing);
            size_t const need = size_t(m_value3);
            if (passing.size() < need)
                return false;

            // depth first over the passing units in the walk's order: each one taken must be close to every one taken before it
            float const range = float(m_value2) / 100.0f;
            std::vector<size_t> chosen;
            chosen.reserve(need);
            size_t next = 0;
            for (;;)
            {
                if (chosen.size() == need)
                    return true;
                if (passing.size() - next < need - chosen.size())
                {
                    if (chosen.empty())
                        return false;
                    next = chosen.back() + 1;
                    chosen.pop_back();
                    continue;
                }
                Unit const* pCandidate = passing[next].first;
                bool close = true;
                for (size_t taken : chosen)
                {
                    if (passing[taken].first->GetDistance2d(pCandidate) > range)
                    {
                        close = false;
                        break;
                    }
                }
                if (close)
                    chosen.push_back(next);
                ++next;
            }
        }
        // ---- group: unit geometry ---- end

        // ---- group: threat value ---- begin
        case CONDITION_THREAT_ABOVE:
        {
            // the target's threat on the source's (online) threat list, read and not changed; the requirement only says both objects exist, so the types are checked here
            Creature const* pCreature = source->ToCreature();
            Unit const* pUnit = target->ToUnit();
            if (!pCreature || !pUnit || !pCreature->CanHaveThreatList())
                return false;
            ThreatManager& threatManager = const_cast<Creature*>(pCreature)->GetThreatManager();
            if (!McmTw::isOnThreatList(threatManager, const_cast<Unit*>(pUnit)))
                return false;
            float const threat = threatManager.getThreat(const_cast<Unit*>(pUnit));
            // value2 1: below the negated value1 (a threat can go under 0, e.g. by a threat-reducing spell)
            return m_value2 ? threat < -float(m_value1) : threat > float(m_value1);
        }
        // ---- group: threat value ---- end
    }
    return false;
}

