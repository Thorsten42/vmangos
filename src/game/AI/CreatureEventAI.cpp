/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2011-2016 Nostalrius <https://nostalrius.org>
 * Copyright (C) 2016-2017 Elysium Project <https://github.com/elysium-project>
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

#include "Common.h"
#include "Creature.h"
#include "CreatureEventAI.h"
#include "CreatureEventAIMgr.h"
#include "Player.h"
#include "SpellAuras.h"
#include "Chat.h"
#include "Language.h"
#include <algorithm>
#include "GuardMgr.h"
#include "Conditions.h"
#include "Map.h"
#include "Utilities/Random.h"
#include "Mcm/McmLab.h"
#include "ServerTrace.h"
#include "Mcm/McmHookCall.h"

// The flag values of the swing cast and the melee picker, as the module's row commands pass them to SetSwingCast and SetMeleePicker. They are kept in this file,
// not in a header: the module that owns the commands defines the same names for its own code.
namespace
{
    enum eSwingCastFlags : uint32
    {
        SWING_CAST_SELF         = 0x1,                      // cast on the creature itself, else on its victim
        SWING_CAST_AFTER_SWING  = 0x2                       // roll after a swing went out (DoMeleeAttackIfReady returned true), else before the swing when the attack is ready
    };

    enum eMeleePickerFlags : uint32
    {
        MELEE_PICKER_ADD_VICTIM_THREAT              = 0x1,  // the hand-over adds the victim's threat (taken before the cut) to the pick through addThreat; clear = modifyThreatPercent both ways
        MELEE_PICKER_NO_SWING                       = 0x2,  // the picker never swings: the normal melee runs after it, at the current victim
        MELEE_PICKER_RESET_FACING                   = 0x4,  // mode 2 only: with no target the unit turns to its home orientation
        MELEE_PICKER_NO_ATTACK_START_WHILE_CASTING  = 0x8   // mode 2 only: AttackStart returns while the unit is casting a non-melee spell
    };

    enum eMeleeReachClass : uint32
    {
        MELEE_REACH_PLAYER      = 0x2,                      // a player who is not a GM
        MELEE_REACH_PET         = 0x4,
        MELEE_REACH_OTHER       = 0x8,                      // any non-player unit (a pet too, as SELECT_FLAG_NOT_PLAYER)
        MELEE_REACH_CLASS_MASK  = MELEE_REACH_PLAYER | MELEE_REACH_PET | MELEE_REACH_OTHER
    };

    // whether a unit's class is in a MELEE_REACH_PLAYER / _PET / _OTHER mask (0 = all three). A player who is a GM is never eligible.
    bool IsMeleeReachClassEligible(Unit const* pUnit, uint32 mask)
    {
        if (!pUnit)
            return false;
        if (!(mask & MELEE_REACH_CLASS_MASK))
            mask = MELEE_REACH_CLASS_MASK;
        if (pUnit->IsPlayer())
            return (mask & MELEE_REACH_PLAYER) && !static_cast<Player const*>(pUnit)->IsGameMaster();
        if (pUnit->IsPet())
            return (mask & (MELEE_REACH_PET | MELEE_REACH_OTHER)) != 0;
        return (mask & MELEE_REACH_OTHER) != 0;
    }
}

bool CreatureEventAIHolder::UpdateRepeatTimer(Creature* creature, uint32 repeatMin, uint32 repeatMax)
{
    if (repeatMin == repeatMax)
        Time = repeatMin;
    else if (repeatMax > repeatMin)
    {
        // whole seconds, urand(a, b) * IN_MILLISECONDS (the loader keeps the flag only when every drawn pair's bounds are multiples of 1000)
        if (Event.event_flags & EFLAG_WHOLE_SECONDS)
            Time = urand(repeatMin / IN_MILLISECONDS, repeatMax / IN_MILLISECONDS) * IN_MILLISECONDS;
        else
            Time = urand(repeatMin, repeatMax);
    }
    else
    {
        sLog.Out(LOG_SCRIPTS, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using Event %u (Type = %u) has RandomMax < RandomMin. Event repeating disabled.", creature->GetEntry(), Event.event_id, Event.event_type);
        Enabled = false;
        return false;
    }

    // the lab scale (.debug timescale), 1.0 outside a lab
    Time = McmLabScaledIn(creature->GetMap(), Time);
    return true;
}

int CreatureEventAI::Permissible(Creature const* creature)
{
    if (creature->GetAIName() == "EventAI")
        return PERMIT_BASE_SPECIAL;
    return PERMIT_BASE_NO;
}

void CreatureEventAI::GetAIInformation(ChatHandler& reader)
{
    reader.PSendSysMessage(LANG_NPC_EVENTAI_PHASE, (uint32)m_Phase);
}

CreatureEventAI::CreatureEventAI(Creature* c) : BasicAI(c)
{
    // Need make copy for filter unneeded steps and safe in case table reload
    CreatureEventAI_Event_Map::const_iterator creatureEventsItr = sEventAIMgr.GetCreatureEventAIMap().find(c->GetEntry());
    if (creatureEventsItr != sEventAIMgr.GetCreatureEventAIMap().end())
    {
        CreatureEventAI_Event_Vec const& creatureEvent = creatureEventsItr->second;
        m_CreatureEventAIList.reserve(creatureEvent.size());
        for (const auto& i : creatureEvent)
        {

            //Debug check
#ifndef _DEBUG
            if (i.event_flags & EFLAG_DEBUG_ONLY)
                continue;
#endif

            if (i.event_type == EVENT_T_OOC_LOS)
                c->EnableMoveInLosEvent();

            m_CreatureEventAIList.emplace_back(i);
            // a timer while alive starts disarmed (SET_EVENT_TIMER arms it); a chained timer waits for the event it follows
            m_CreatureEventAIList.back().Armed = !IsChainTimer(i) && i.event_type != EVENT_T_TIMER_ALIVE;
            if (i.event_flags & EFLAG_SPACED_OR_PRECISE)
                m_bHasSpaced = true;
            if (i.event_type == EVENT_T_EVADE && (i.event_flags & EFLAG_EVADE_IDLE))
                m_bEvadeIdle = true;
            if (IsChainTimer(i))
                m_bHasChain = true;
        }
    }
    else if (!c->IsPet())
        sLog.Out(LOG_SCRIPTS, LOG_LVL_DEBUG, "CreatureEventAI: EventMap for Creature %u is empty but creature is using CreatureEventAI.", m_creature->GetEntry());

    m_bEmptyList = m_CreatureEventAIList.empty();
    m_Phase = 0;

    // keep this AI through a possess or a charm
    if (c->HasExtraFlag(CREATURE_FLAG_EXTRA_EVENTAI_AT_CONTROL))
        SetUseAiAtControl(true);

    //Handle Spawned Events
    // A summon gets its AI before it enters the map, so its SPAWNED steps would land on a creature not yet in the world:
    // they wait for OnAddToWorld. A static spawn gets its AI in Creature::AddToWorld, already in the world.
    // A static spawn loaded dead (its respawn pending) has not spawned: its SPAWNED rules wait for JustRespawned.
    c->SetAI(this);
    if (!m_bEmptyList && !c->IsInWorld())
        m_bSpawnedPending = true;                           // OnAddToWorld runs them and marks the creation events done
    else
    {
        if (!m_bEmptyList && c->IsAlive())
        {
            for (auto& i : m_CreatureEventAIList)
                if (IsCreationSpawnedEvent(i))
                    ProcessEvent(i);
        }
        c->SetCreationEventsDone();
    }
    Reset();
}

// a SPAWNED rule's param1 0 = at creation and at a respawn, 1 = at creation only, 2 = at a respawn only;
// mode 1 only for the first AI this object gets (Creature::AreCreationEventsDone), not one rebuilt after a charm or a respawn.
bool CreatureEventAI::IsCreationSpawnedEvent(CreatureEventAIHolder const& holder) const
{
    return holder.Event.event_type == EVENT_T_SPAWNED && holder.Event.raw.param1 != 2 &&
        (holder.Event.raw.param1 != 1 || !m_creature->AreCreationEventsDone());
}

// A summon's SPAWNED rules, held back from the constructor: they run as it enters the map, before the instant AI notify
// of Unit::AddToWorld can start an aggro on sight, so a SPAWNED sleep or aura is in place before an AGGRO rule wakes it.
void CreatureEventAI::OnAddToWorld()
{
    if (!m_bSpawnedPending)
        return;

    m_bSpawnedPending = false;
    for (auto& i : m_CreatureEventAIList)
        if (IsCreationSpawnedEvent(i))
            ProcessEvent(i);
    m_creature->SetCreationEventsDone();
}

bool CreatureEventAI::ProcessEvent(CreatureEventAIHolder& pHolder, SpellCaster* pActionInvoker, bool fromQueue)
{
    m_LastOutcome = OUTCOME_BLOCKED;
    if (!pHolder.Enabled || pHolder.Time || !pHolder.Armed)
        return false;

    // a spaced event is due the moment its trigger fires and runs when its queue pops it. The timer ones are queued by UpdateSpacedEvents.
    if ((pHolder.Event.event_flags & EFLAG_SPACED) && !fromQueue)
    {
        if (pHolder.Event.event_type != EVENT_T_TIMER_IN_COMBAT)
            EnqueueSpaced(pHolder, 0, pActionInvoker);
        return false;
    }

    //Check the inverse phase mask (event doesn't trigger if current phase bit is set in mask)
    if (pHolder.Event.event_inverse_phase_mask & (1 << m_Phase))
        return false;

    if ((pHolder.Event.event_flags & EFLAG_NOT_CASTING) && m_creature->IsNonMeleeSpellCasted(false, false, true))
        return false;

    if (pHolder.Event.condition_id && !IsConditionSatisfied(pHolder.Event.condition_id, pActionInvoker ? pActionInvoker : m_creature->GetVictim(), m_creature->GetMap(), m_creature, CONDITION_FROM_EVENTAI))
        return false;

    CreatureEventAI_Event const& event = pHolder.Event;

    //Check event conditions based on the event type, also reset events
    switch (event.event_type)
    {
        case EVENT_T_TIMER_IN_COMBAT:
        {
            if (!m_creature->IsInCombat())
                return false;

            // a one-shot spaced or precise timer has no repeat time
            if ((event.event_flags & EFLAG_SPACED_OR_PRECISE) && !(event.event_flags & EFLAG_REPEATABLE))
                break;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.timer.repeatMin, event.timer.repeatMax);
            break;
        }
        case EVENT_T_TIMER_ALIVE:
        {
            // no state gate: it counts for a living creature in combat, out of it and while evading. A one-shot is disabled below and SET_EVENT_TIMER arms it again.
            if (pHolder.Event.event_flags & EFLAG_REPEATABLE)
                pHolder.UpdateRepeatTimer(m_creature, event.timer.repeatMin, event.timer.repeatMax);
            break;
        }
        case EVENT_T_TIMER_OOC:
        {
            if (m_creature->IsInCombat() || m_creature->IsInEvadeMode())
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.timer.repeatMin, event.timer.repeatMax);
            break;
        }
        case EVENT_T_HP:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetMaxHealth())
                return false;

            uint32 perc = (m_creature->GetHealth() * 100) / m_creature->GetMaxHealth();

            if (perc > event.percent_range.percentMax || perc < event.percent_range.percentMin)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.percent_range.repeatMin, event.percent_range.repeatMax);
            break;
        }
        case EVENT_T_MANA:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetMaxPower(POWER_MANA))
                return false;

            uint32 perc = (m_creature->GetPower(POWER_MANA) * 100) / m_creature->GetMaxPower(POWER_MANA);

            if (perc > event.percent_range.percentMax || perc < event.percent_range.percentMin)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.percent_range.repeatMin, event.percent_range.repeatMax);
            break;
        }
        case EVENT_T_AGGRO:
        {
            break;
        }
        case EVENT_T_KILL:
        {
            if (event.kill.playerOnly && !pActionInvoker->IsPlayer())
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.kill.repeatMin, event.kill.repeatMax);
            break;
        }
        case EVENT_T_DEATH:
        case EVENT_T_EVADE:
        case EVENT_T_LEAVE_COMBAT:
        {
            break;
        }
        case EVENT_T_HIT_BY_SPELL:
        case EVENT_T_SPELL_HIT_TARGET:
        {
            //Spell hit is special case, param1 and param2 handled within CreatureEventAI::SpellHit

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.hit_by_spell.repeatMin, event.hit_by_spell.repeatMax);
            break;
        }
        case EVENT_T_DAMAGE_TAKEN:
        {
            // The hit and the percent are checked in CreatureEventAI::DamageTaken.
            pHolder.UpdateRepeatTimer(m_creature, event.damage_taken.repeatMin, event.damage_taken.repeatMax);
            break;
        }
        case EVENT_T_RANGE:
        {
            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.range.repeatMin, event.range.repeatMax);
            break;
        }
        case EVENT_T_OOC_LOS:
        {
            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.ooc_los.repeatMin, event.ooc_los.repeatMax);
            break;
        }
        case EVENT_T_SPAWNED:
        {
            break;
        }
        case EVENT_T_TARGET_HP:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetVictim() || !m_creature->GetVictim()->GetMaxHealth())
                return false;

            uint32 perc = (m_creature->GetVictim()->GetHealth() * 100) / m_creature->GetVictim()->GetMaxHealth();

            if (perc > event.percent_range.percentMax || perc < event.percent_range.percentMin)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.percent_range.repeatMin, event.percent_range.repeatMax);
            break;
        }
        case EVENT_T_TARGET_CASTING:
            if (!m_creature->IsInCombat() || !m_creature->GetVictim() || !m_creature->GetVictim()->IsNonMeleeSpellCasted(false, false, true))
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.target_casting.repeatMin, event.target_casting.repeatMax);
            break;
        case EVENT_T_FRIENDLY_HP:
        {
            if (!m_creature->IsInCombat())
                return false;

            Unit* pUnit = m_creature->FindLowestHpFriendlyUnit((float)event.friendly_hp.radius, event.friendly_hp.hpDeficit);

            if (!pUnit)
                return false;

            pActionInvoker = pUnit;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.friendly_hp.repeatMin, event.friendly_hp.repeatMax);
            break;
        }
        case EVENT_T_FRIENDLY_IS_CC:
        {
            if (!m_creature->IsInCombat())
                return false;

            Unit* pUnit = m_creature->FindFriendlyUnitCC((float)event.friendly_is_cc.radius);

            if (!pUnit)
                return false;

            pActionInvoker = pUnit;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.friendly_is_cc.repeatMin, event.friendly_is_cc.repeatMax);
            break;
        }
        case EVENT_T_FRIENDLY_MISSING_BUFF:
        {
            Unit* pUnit = m_creature->FindFriendlyUnitMissingBuff((float)event.friendly_buff.radius, event.friendly_buff.spellId);

            if (!pUnit)
                return false;

            pActionInvoker = pUnit;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.friendly_buff.repeatMin, event.friendly_buff.repeatMax);
            break;
        }
        case EVENT_T_SUMMONED_UNIT:
        case EVENT_T_SUMMONED_JUST_DIED:
        case EVENT_T_SUMMONED_JUST_DESPAWN:
        {
            //Prevent event from occuring on no unit or non creatures
            if (!pActionInvoker || pActionInvoker->GetTypeId() != TYPEID_UNIT)
                return false;

            //Creature id doesn't match up
            if (((Creature*)pActionInvoker)->GetEntry() != event.summoned.creatureId)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.summoned.repeatMin, event.summoned.repeatMax);
            break;
        }
        case EVENT_T_TARGET_MANA:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetVictim() || !m_creature->GetVictim()->GetMaxPower(POWER_MANA))
                return false;

            uint32 perc = (m_creature->GetVictim()->GetPower(POWER_MANA) * 100) / m_creature->GetVictim()->GetMaxPower(POWER_MANA);

            if (perc > event.percent_range.percentMax || perc < event.percent_range.percentMin)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.percent_range.repeatMin, event.percent_range.repeatMax);
            break;
        }
        case EVENT_T_REACHED_HOME:
        case EVENT_T_RECEIVE_EMOTE:
        {
            break;
        }
        case EVENT_T_AURA:
        {
            SpellAuraHolder* holder = m_creature->GetSpellAuraHolder(event.buffed.spellId);
            if (!holder || holder->GetStackAmount() < event.buffed.amount)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.buffed.repeatMin, event.buffed.repeatMax);
            break;
        }
        case EVENT_T_TARGET_AURA:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetVictim())
                return false;

            SpellAuraHolder* holder = m_creature->GetVictim()->GetSpellAuraHolder(event.buffed.spellId);
            if (!holder || holder->GetStackAmount() < event.buffed.amount)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.buffed.repeatMin, event.buffed.repeatMax);
            break;
        }
        case EVENT_T_MISSING_AURA:
        {
            SpellAuraHolder* holder = m_creature->GetSpellAuraHolder(event.buffed.spellId);
            if (holder && holder->GetStackAmount() >= event.buffed.amount)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.buffed.repeatMin, event.buffed.repeatMax);
            break;
        }
        case EVENT_T_TARGET_MISSING_AURA:
        {
            if (!m_creature->IsInCombat() || !m_creature->GetVictim())
                return false;

            SpellAuraHolder* holder = m_creature->GetVictim()->GetSpellAuraHolder(event.buffed.spellId);
            if (holder && holder->GetStackAmount() >= event.buffed.amount)
                return false;

            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.buffed.repeatMin, event.buffed.repeatMax);
            break;
        }
        case EVENT_T_MOVEMENT_INFORM:
        {
            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.move_inform.repeatMin, event.move_inform.repeatMax);
            break;
        }
        case EVENT_T_SCRIPT:
        case EVENT_T_GROUP_MEMBER_DIED:
        {
            break;
        }
        case EVENT_T_VICTIM_ROOTED:
        {
            if (!m_creature->GetVictim() || !m_creature->GetVictim()->HasUnitState(UNIT_STATE_ROOT))
                return false;

            pHolder.UpdateRepeatTimer(m_creature, event.victim_rooted.repeatMin, event.victim_rooted.repeatMax);
            break;
        }
        case EVENT_T_HIT_BY_AURA:
        {
            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.hit_by_aura.repeatMin, event.hit_by_aura.repeatMax);
            break;
        }
        case EVENT_T_STEALTH_ALERT:
        {
            //Repeat Timers
            pHolder.UpdateRepeatTimer(m_creature, event.stealth_alert.repeatMin, event.stealth_alert.repeatMax);
            break;
        }
        case EVENT_T_DAMAGE_DEALT:
        {
            // The hit and the victim are checked in CreatureEventAI::DamageDeal.
            pHolder.UpdateRepeatTimer(m_creature, event.damage_dealt.repeatMin, event.damage_dealt.repeatMax);
            break;
        }
        case EVENT_T_ATTACK_REQUEST:
        case EVENT_T_ATTACK_FILTER:
            break;
        default:
        {
            sLog.Out(LOG_SCRIPTS, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using Event %u has invalid Event Type(%u), missing from ProcessEvent() Switch.", m_creature->GetEntry(), pHolder.Event.event_id, pHolder.Event.event_type);
            break;
        }
    }

    // a rule with a flee step does not run while the creature casts (the rule stays enabled and no chance is rolled)
    for (const auto& action : pHolder.Event.action)
    {
        if (action)
        {
            for (const auto& x : *action)
            {
                if ((x.second.command == SCRIPT_COMMAND_FLEE) && (m_creature->IsNonMeleeSpellCasted(false, false, false)))
                    return false;
            }
        }
    }

    // TortoiseWoW: a creature finishes its cast before it flees
    if (m_creature->IsNonMeleeSpellCasted(false, false, false))
    {
        for (auto const& action : pHolder.Event.action)
        {
            if (!action)
                continue;

            for (auto const& itr : *action)
                if (itr.second.command == SCRIPT_COMMAND_FLEE)
                    return false;
        }
    }

    //Disable non-repeatable events
    if (!(pHolder.Event.event_flags & EFLAG_REPEATABLE))
        pHolder.Enabled = false;

    //Store random here so that all random actions match up
    uint32 rnd = rand();

    //Return if chance for event is not met
    if (pHolder.Event.event_chance <= rnd % 100)
    {
        m_LastOutcome = OUTCOME_CHANCE;
        if (ServerTrace::On())
            ServerTrace::EventAI(m_creature, pActionInvoker, pHolder, "chance", -1, m_Phase);
        return false;
    }

    bool scriptFailed = false;
    int traceChosen = -1;                                   // the index of the random action
    uint8 const tracePhase = m_Phase;                       // before the actions run (a SET_PHASE action changes m_Phase)

    //Process actions, normal case
    if (!(pHolder.Event.event_flags & EFLAG_RANDOM_ACTION))
    {
        for (const auto& action : pHolder.Event.action)
            if (ProcessAction(action, pHolder.Event.event_id, pActionInvoker))
                scriptFailed = true;
    }
    //Process actions, random case
    else
    {
        // amount of real actions
        uint32 count = 0;
        for (const auto& action : pHolder.Event.action)
            if (action)
                ++count;

        if (count)
        {
            // select action number from found amount
            uint32 idx = urand(0, count - 1);

            // find selected action, skipping not used
            uint32 j = 0;
            for (; ; ++j)
            {
                if (pHolder.Event.action[j])
                {
                    if (!idx)
                        break;
                    --idx;
                }
            }

            traceChosen = int(j);
            scriptFailed = ProcessAction(pHolder.Event.action[j], pHolder.Event.event_id, pActionInvoker);
        }
    }

    if (scriptFailed && (pHolder.Event.event_flags & EFLAG_CHECK_RESULT))
    {
        pHolder.Enabled = true;
        pHolder.UpdateRepeatTimer(m_creature, 0, 0);
        m_LastOutcome = OUTCOME_ABORTED;
        if (ServerTrace::On())
            ServerTrace::EventAI(m_creature, pActionInvoker, pHolder, "aborted", traceChosen, tracePhase);
        return false;
    }

    m_LastOutcome = OUTCOME_RAN;

    // the timers that follow this event start now
    StartChainedTimers(pHolder.Event.event_id);

    // after the chain, so its timer lines come first and Time is the final one
    if (ServerTrace::On())
        ServerTrace::EventAI(m_creature, pActionInvoker, pHolder, "fire", traceChosen, tracePhase);

    return true;
}

// the one place after the constructor that writes m_Phase; the trace names the change and its cause
void CreatureEventAI::SetPhase(uint8 phase, char const* cause)
{
    if (phase != m_Phase && ServerTrace::On())
        ServerTrace::Phase(m_creature, m_Phase, phase, cause);
    m_Phase = phase;
}

bool CreatureEventAI::ProcessAction(ScriptMap* action, uint32 EventId, SpellCaster* pActionInvoker)
{
    if (!action)
        return false;

    WorldObject* target = pActionInvoker ? pActionInvoker : m_creature->GetVictim();
    Map* map = m_creature->GetMap();

    for (auto const& x : *action)
    {
        if (map->ScriptCommandStartDirect(x.second, m_creature, target))
            return true;
    }

    return false;
}

bool CreatureEventAI::IsHeldAtControl() const
{
    return m_bUseAiAtControl && !m_creature->GetCharmerGuid().IsEmpty();
}

bool CreatureEventAI::IsTimerHeldByCondition(CreatureEventAIHolder const& holder) const
{
    if (!(holder.Event.event_flags & EFLAG_TIMER_COUNT_COND) || !holder.Event.condition_id)
        return false;
    // no victim, no evaluation: a condition that needs a target would log a bad-parameters error at every tick, and the timer does not count anyway
    Unit* victim = m_creature->GetVictim();
    if (!victim)
        return true;
    return !IsConditionSatisfied(holder.Event.condition_id, victim, m_creature->GetMap(), m_creature, CONDITION_FROM_EVENTAI);
}

void CreatureEventAI::JustRespawned()
{
    m_bFightSinceSpawn = false;
    Reset();
    ClearMeleeSpell();                                      // a respawn starts without it; the SPAWNED rows below set it again
    ClearMeleePicker();                                     // likewise
    ClearSwingCast();                                       // likewise
    LeaveThreatPool();                                      // a respawned creature is in no pool

    BasicAI::JustRespawned();

    m_bCanSummonGuards = m_creature->CanSummonGuards();
    m_bSpawnedPending = false;

    if (m_bEmptyList)
        return;

    // a respawned creature has the death events again, as a pull does (EnterCombat): one killed with no pull since the respawn
    // (a GM kill) fires them like the first death did
    for (auto& i : m_CreatureEventAIList)
        if (i.Event.event_type == EVENT_T_DEATH)
        {
            i.Enabled = true;
            i.Time = 0;
        }

    //Handle Spawned Events
    for (auto& i : m_CreatureEventAIList)
        // param1 0 = at creation and at a respawn, 1 = at creation only, 2 = at a respawn only
        if (i.Event.event_type == EVENT_T_SPAWNED && i.Event.raw.param1 != 1)
            ProcessEvent(i);
}

// SCRIPT_COMMAND_SET_EVENT_SPACING. A queue with gap 0 pops every update.
void CreatureEventAI::SetEventSpacing(uint32 queue, uint32 gap, uint32 retry, uint32 abortRetry, bool startNow, bool abortFree, uint32 abortRetryMs, uint32 abortRetryEvent)
{
    if (queue < 1 || queue > 2)
        return;

    SpacedQueue& q = m_SpacedQueues[queue - 1];
    q.gap = gap;
    q.retry = retry;
    q.abortRetry = abortRetry;
    q.abortFree = abortFree;
    // At Aggro the first pop comes a gap later; otherwise the last pop counts as long ago.
    q.sinceLastPop = startNow ? 0 : gap;
    // the event's own abort retry (ms and event id); a call without it leaves the overrides standing (only the reset clears them)
    if (abortRetryEvent)
    {
        bool found = false;
        for (auto& holder : m_CreatureEventAIList)
            if (holder.Event.event_id == abortRetryEvent && (holder.Event.event_flags & EFLAG_SPACED)
                && ((holder.Event.event_flags & EFLAG_SPACED_QUEUE2) ? 2u : 1u) == queue)
            {
                holder.AbortRetryMs = abortRetryMs;
                found = true;
            }
        if (!found)
            sLog.Out(LOG_SCRIPTS, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_SPACING: creature %u has no spaced event %u in queue %u for the abort retry, no effect.", m_creature->GetEntry(), abortRetryEvent, queue);
    }
}

static bool IsSettableEventTimer(CreatureEventAI_Event const& e)
{
    return e.event_type == EVENT_T_TIMER_IN_COMBAT || e.event_type == EVENT_T_TIMER_OOC || e.event_type == EVENT_T_TIMER_ALIVE;
}

bool CreatureEventAI::SetEventTimer(uint32 eventId, uint32 ms, bool onlyIfDisarmed, bool raise)
{
    for (auto& holder : m_CreatureEventAIList)
    {
        if (holder.Event.event_id != eventId)
            continue;
        if (!IsSettableEventTimer(holder.Event))
            return false;
        // a timer that is running (enabled and armed) is not set again
        if (onlyIfDisarmed && holder.Enabled && holder.Armed)
            return true;
        // only a running timer, and its wait only grows; one that is not running is not started
        if (raise)
        {
            if (!holder.Enabled || !holder.Armed)
                return true;
            if (holder.Time >= ms)
                return true;
        }
        holder.Time = ms;
        if (ServerTrace::On())
            ServerTrace::EventAITimer(m_creature, eventId, ms, false);
        holder.Enabled = true;
        holder.Armed = true;
        return true;
    }
    return false;
}

bool CreatureEventAI::DisarmEventTimer(uint32 eventId)
{
    for (uint32 index = 0; index < m_CreatureEventAIList.size(); ++index)
    {
        CreatureEventAIHolder& holder = m_CreatureEventAIList[index];
        if (holder.Event.event_id != eventId)
            continue;
        if (!IsSettableEventTimer(holder.Event))
            return false;
        // a timer that fell due and waits for its slot would fire once more
        if (holder.Due)
            RemoveFromSpacedQueue(index);
        holder.Time = 0;
        if (ServerTrace::On())
            ServerTrace::EventAITimer(m_creature, eventId, 0, false);
        holder.Armed = false;
        return true;
    }
    return false;
}

bool CreatureEventAI::GetEventTimer(uint32 eventId, uint32& ms, bool& live) const
{
    for (auto const& holder : m_CreatureEventAIList)
    {
        if (holder.Event.event_id != eventId)
            continue;
        if (!IsSettableEventTimer(holder.Event))
            return false;
        ms = holder.Time;
        live = holder.Enabled && holder.Armed;
        return true;
    }
    return false;
}

// A hold ends with the fight: a reset or an evade shows a hidden creature again (SET_VISIBILITY 1 without the target, there is no victim).
// A stopped or soft hold (SCRIPT_COMMAND_COMBAT_HOLD) only drops its mark: it never touched the visibility.
void CreatureEventAI::EndHold()
{
    CreatureHold const hold = m_creature->GetHold();
    if (hold == HOLD_NONE)
        return;
    m_creature->SetHold(HOLD_NONE);
    if (hold == HOLD_HIDDEN)
        m_creature->SetVisibility(VISIBILITY_ON);
}

// MoveInLineOfSight returns at once for a hold in a fight. A stopped hold is always in a fight with no victim; a hidden or soft hold keeps its
// victim, so only once the victim is gone would the out-of-combat branch run (EVENT_T_OOC_LOS rows and an AttackStart the hold must not pick).
bool CreatureEventAI::IsHoldBlindInCombat() const
{
    switch (m_creature->GetHold())
    {
        case HOLD_STOPPED:
            return true;
        case HOLD_HIDDEN:
        case HOLD_SOFT:
            return m_creature->IsInCombat() && !m_creature->GetVictim();
        default:
            return false;
    }
}

void CreatureEventAI::SetHoldFlags(uint32 flags)
{
    m_holdPausesTimers = (flags & 0x1) != 0;
    m_holdKeepsTargetGuid = (flags & 0x2) != 0;
    m_holdNoSelfEvade = (flags & 0x4) != 0;
    m_holdPicks = (flags & 0x10) != 0;
    m_holdQuietMelee = (flags & 0x20) != 0;
    m_holdFixate = (flags & 0x40) != 0;
}

// EVENT_T_ATTACK_FILTER: true when a row of the creature refuses the unit. A refused unit that is on the threat list (damage, a spell, an assist put it there)
// is taken off it, so SelectHostileTarget does not pick it again at every update. A unit that keeps hitting the creature is put back by each hit.
// A row with param2 1 refuses only the attack: the threat stays (the creature keeps the unit as a threat it does not fight)
bool CreatureEventAI::RefusesByAttackFilter(Unit* who)
{
    if (m_bEmptyList)
        return false;

    for (auto const& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type != EVENT_T_ATTACK_FILTER || (i.Event.event_inverse_phase_mask & (1 << m_Phase)))
            continue;
        if (i.Event.raw.param1 == 1 && !who->IsPlayer())
            continue;
        if (!IsConditionSatisfied(i.Event.condition_id, who, m_creature->GetMap(), m_creature, CONDITION_FROM_EVENTAI))
        {
            if (!i.Event.raw.param2 && m_creature->GetThreatManager().isOnThreatList(who))
                m_creature->GetThreatManager().modifyThreatPercent(who, -101);
            return true;
        }
    }
    return false;
}

// a stopped hold keeps the creature out of the fight, a soft one keeps its victim (unless COMBAT_HOLD 0x10 lets it pick, 0x40 fixates);
// this one check covers AttackedBy, MoveInLineOfSight and SCRIPT_COMMAND_ATTACK_START. 0x20 under the soft hold: a new victim gets no melee.
void CreatureEventAI::AttackStart(Unit* pVictim)
{
    if (!pVictim)
        return;

    // held: only the charmer's attack command starts a swing, no threat and no chase (the possessor moves it).
    // Any other caller (AttackedBy on a hit, ATTACK_START rows) is ignored.
    if (IsHeldAtControl())
    {
        CharmInfo* charmInfo = m_creature->GetCharmInfo();
        if (charmInfo && charmInfo->IsCommandAttack())
        {
            charmInfo->SetIsCommandAttack(false);
            if (m_creature->IsValidAttackTarget(pVictim))
                m_creature->Attack(pVictim, true);
        }
        return;
    }

    CreatureHold const hold = m_creature->GetHold();
    if (hold == HOLD_STOPPED || (hold == HOLD_SOFT && !m_holdPicks && !m_holdFixate))
        return;

    // EVENT_T_ATTACK_FILTER: a row whose condition fails for the unit refuses it, for any react state
    if (RefusesByAttackFilter(pVictim))
        return;

    // EVENT_T_ATTACK_REQUEST: a passive creature with such a row takes only threat from a unit beyond its attack distance; within it the rows run, then the attack goes on
    if (!m_bEmptyList && m_creature->HasReactState(REACT_PASSIVE))
    {
        bool hasAttackRequest = false;
        for (auto const& i : m_CreatureEventAIList)
            if (i.Event.event_type == EVENT_T_ATTACK_REQUEST)
            {
                hasAttackRequest = true;
                break;
            }

        if (hasAttackRequest)
        {
            if (!m_creature->IsWithinDistInMap(pVictim, m_creature->GetAttackDistance(pVictim)))
            {
                m_creature->AddThreat(pVictim);
                return;
            }

            // the rows can remove, kill or move the unit, or end the creature's fight: the unit is found again before it is attacked.
            // A row counts as the opt-in whether it is enabled or not (a spent one-shot row must not turn the distance rule off)
            ObjectGuid const victimGuid = pVictim->GetObjectGuid();
            for (auto& i : m_CreatureEventAIList)
                if (i.Event.event_type == EVENT_T_ATTACK_REQUEST)
                    ProcessEvent(i, pVictim);

            pVictim = m_creature->GetMap()->GetUnit(victimGuid);
            if (!pVictim || !pVictim->IsInWorld() || !m_creature->IsAlive())
                return;
        }
    }

    // MELEE_PICKER_NO_ATTACK_START_WHILE_CASTING (mode 2): the unit takes no new victim during a cast, from any caller; Unit::Attack would otherwise
    // overwrite the target guid of the cast and send attack-start. The picker's own AttackStart never runs during a cast.
    if (m_meleePicker && m_pickerReachOnly && (m_pickerFlags & MELEE_PICKER_NO_ATTACK_START_WHILE_CASTING) && m_creature->IsNonMeleeSpellCasted(false))
        return;

    // The attack itself is this class's own, not CreatureAI::AttackStart: no REACT_PASSIVE refusal (a passive creature that is asked attacks),
    // and the chase keeps the script's distance and angle.
    // COMBAT_HOLD 0x20 under the soft hold: no melee, so a new victim gets no attack-start and the swing state stays clear
    bool const melee = m_bMeleeAttack && !(hold == HOLD_SOFT && m_holdQuietMelee);
    if (m_creature->Attack(pVictim, melee))
    {
        m_creature->AddThreat(pVictim);
        m_creature->SetInCombatWith(pVictim);
        pVictim->SetInCombatWith(m_creature);

        if (m_bCombatMovement)
            m_creature->GetMotionMaster()->MoveChase(pVictim, m_AttackDistance, m_AttackAngle);
    }
}

void CreatureEventAI::Reset()
{
    m_EventUpdateTime = EVENT_UPDATE_TIME;
    m_EventDiff = 0;
    ClearSpacedQueues(true);
    EndHold();
    // the remembered unit (a script's remember step) belongs to one fight: the slots go, except a slot set with keep
    m_creature->ClearRememberedUnitsForReset();
    m_lootBlocked = false;

    if (m_bEmptyList)
        return;

    //Reset all events to enabled
    for (auto& i : m_CreatureEventAIList)
    {
        CreatureEventAI_Event const& event = i.Event;
        i.BiggestHit = 0;
        switch (event.event_type)
        {
            //Reset all out of combat timers
            case EVENT_T_TIMER_OOC:
            {
                // a held timer keeps its wait through the reset of a reached home
                if (m_bKeepOocHold && (event.event_flags & EFLAG_TIMER_OOC_HOLD))
                    break;
                if (i.UpdateRepeatTimer(m_creature, event.timer.initialMin, event.timer.initialMax))
                    i.Enabled = true;
                break;
            }
        }
    }
}

void CreatureEventAI::JustReachedHome()
{
    if (!m_bEmptyList)
    {
        for (auto& i : m_CreatureEventAIList)
        {
            if (i.Event.event_type == EVENT_T_REACHED_HOME)
                ProcessEvent(i);
        }
    }

    m_bKeepOocHold = true;
    Reset();
    m_bKeepOocHold = false;
}

void CreatureEventAI::EnterEvadeMode()
{
    if (m_bEvadeIdle && m_creature->IsAlive() && !m_creature->IsCharmed())
    {
        // EFLAG_EVADE_IDLE: neither a walk home nor a combat stop nor a reset. The creature stays flagged in combat, and the pick evades it again at every update
        m_creature->RemoveAllAuras();
        m_creature->DeleteThreatList();
        m_creature->GetMotionMaster()->MoveIdle();
        EndHold();
    }
    else
    {
        BasicAI::EnterEvadeMode();

        ClearSpacedQueues(true);
        EndHold();
    }

    if (m_bEmptyList)
        return;

    //Handle Evade events
    for (auto& i : m_CreatureEventAIList)
    {
        // EFLAG_EVADE_EACH: an evade with no fight between still runs the event
        if (i.Event.event_type == EVENT_T_EVADE && (i.Event.event_flags & EFLAG_EVADE_EACH))
            i.Enabled = true;
    }
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_EVADE)
            ProcessEvent(i);
    }
}

void CreatureEventAI::OnCombatStop()
{
    BasicAI::OnCombatStop();

    // a stopped hold lives in a fight (COMBAT_HOLD 1 is refused out of combat): a combat stop without an evade would otherwise leave a
    // creature that refuses every AttackStart. The hidden hold keeps its own ends.
    if (m_creature->GetHold() == HOLD_STOPPED)
    {
        m_creature->SetHold(HOLD_NONE);
        // pop the idle COMBAT_HOLD pushed on top of the default movement, as the end of the walk home does; an evade's home move on top is left alone
        if (m_creature->IsAlive() && m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() == IDLE_MOTION_TYPE)
            m_creature->GetMotionMaster()->MovementExpired(true);
    }
    // a soft hold lives in a fight as well; it moved nothing, so there is nothing to pop
    else if (m_creature->GetHold() == HOLD_SOFT)
        m_creature->SetHold(HOLD_NONE);

    if (m_bEmptyList)
        return;

    // Unit::CombatStop calls this before ClearInCombat, so these rows still see a creature in combat; the command reads IsLeavingCombat.
    // A combat stop inside a row nests: keep the outer value.
    bool const wasLeavingCombat = m_bLeavingCombat;
    m_bLeavingCombat = true;

    //Handle Combat Stop events
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_LEAVE_COMBAT)
            ProcessEvent(i);
    }

    m_bLeavingCombat = wasLeavingCombat;
}

void CreatureEventAI::JustDied(Unit* killer)
{
    m_bFightSinceSpawn = false;
    Reset();
    ClearMeleeSpell();                                      // a dead creature swings nothing
    ClearMeleePicker();                                     // nor picks
    ClearSwingCast();                                       // nor casts around a swing
    LeaveThreatPool();                                      // a dead creature is in no pool

    if (m_bEmptyList)
        return;

    //Handle Evade events
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_DEATH)
            ProcessEvent(i, killer);
    }

    // reset phase after any death state events
    SetPhase(0, "death");
}

void CreatureEventAI::KilledUnit(Unit* victim)
{
    if (m_bEmptyList)
        return;

    // a non-player victim reaches only the events with EFLAG_KILL_ANY_VICTIM
    bool const player = victim->GetTypeId() == TYPEID_PLAYER;
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_KILL && (player || (i.Event.event_flags & EFLAG_KILL_ANY_VICTIM)))
            ProcessEvent(i, victim);
    }
}

void CreatureEventAI::JustSummoned(Creature* pUnit)
{
    if (m_bEmptyList || !pUnit)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_SUMMONED_UNIT)
            ProcessEvent(i, pUnit);
    }
}

void CreatureEventAI::SummonedCreatureJustDied(Creature* pUnit)
{
    if (m_bEmptyList || !pUnit)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_SUMMONED_JUST_DIED)
            ProcessEvent(i, pUnit);
    }
}

void CreatureEventAI::SummonedCreatureDespawn(Creature* pUnit)
{
    if (!pUnit)
        return;

    if (m_bEmptyList)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_SUMMONED_JUST_DESPAWN)
            ProcessEvent(i, pUnit);
    }
}

void CreatureEventAI::EnterCombat(Unit* enemy)
{
    ClearSpacedQueues(false);

    //Check for on combat start events
    if (!m_bEmptyList)
    {
        for (auto& i : m_CreatureEventAIList)
        {
            CreatureEventAI_Event const& event = i.Event;
            // held, a hit pulls it back into combat and only the aggro rules run; its timers and events keep their state
            if (IsHeldAtControl() && event.event_type != EVENT_T_AGGRO)
                continue;
            switch (event.event_type)
            {
                case EVENT_T_AGGRO:
                    i.Enabled = true;
                    ProcessEvent(i, enemy);
                    break;
                //Reset all in combat timers
                case EVENT_T_TIMER_IN_COMBAT:
                    // EFLAG_TIMER_COMBAT_KEEP: the wait of the first fight goes on through the next ones
                    if ((event.event_flags & EFLAG_TIMER_COMBAT_KEEP) && m_bFightSinceSpawn)
                        break;
                    if (IsChainTimer(event))
                    {
                        // waits for the event it follows
                        i.Armed = false;
                        i.Enabled = true;
                        i.Time = 0;
                        break;
                    }
                    i.Armed = true;
                    if (i.UpdateRepeatTimer(m_creature, event.timer.initialMin, event.timer.initialMax))
                        i.Enabled = true;
                    break;
                // a timer while alive keeps its time and whether it is armed through a fight
                case EVENT_T_TIMER_ALIVE:
                    break;
                // a held out of combat timer keeps its wait through a fight
                case EVENT_T_TIMER_OOC:
                    if (event.event_flags & EFLAG_TIMER_OOC_HOLD)
                        break;
                    // otherwise the same rule as the other events
                    if (i.FiredByHit)
                        break;
                    i.Enabled = true;
                    i.Time = 0;
                    break;
                //All normal events need to be re-enabled and their time set to 0
                default:
                    // Not one the opening hit fired just now: a one-shot rule stays spent, a repeated one keeps its time.
                    if (i.FiredByHit)
                        break;
                    i.Enabled = true;
                    i.Time = 0;
                    break;
            }
        }
    }

    m_bFightSinceSpawn = true;
    m_EventUpdateTime = EVENT_UPDATE_TIME;
    m_EventDiff = 0;
}

bool CreatureEventAI::AssistEscortPlayer(Unit* pWho)
{
    float const maxAssistDistance = m_creature->GetScriptEscortAssistRange();

    if (!pWho->GetVictim())
        return false;

    // Experimental (unknown) flag not present
    if (!m_creature->CanAssistPlayers())
        return false;

    if (m_creature->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_FEIGN_DEATH))
        return false;

    //not a player
    if (!pWho->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself())
        return false;

    //never attack friendly
    if (m_creature->IsFriendlyTo(pWho))
        return false;

    //too far away and no free sight?
    if (m_creature->IsWithinDistInMap(pWho, maxAssistDistance) && m_creature->IsWithinLOSInMap(pWho))
    {
        //already fighting someone?
        if (!m_creature->GetVictim())
        {
            AttackStart(pWho);
            return true;
        }

        pWho->SetInCombatWith(m_creature);
        m_creature->AddThreat(pWho);
        return true;
    }

    return false;
}

// The sight aggro is this class's own (the reference body), not BasicAI::MoveInLineOfSight.
void CreatureEventAI::MoveInLineOfSight(Unit* pWho)
{
    if (!pWho)
        return;

    if (m_creature->HasScriptEscort() && pWho->IsTargetableBy(m_creature) && pWho->IsInAccessablePlaceFor(m_creature) && AssistEscortPlayer(pWho))
        return;

    if (IsHeldAtControl())                                  // a charmed one aggroes no one by sight
        return;

    // a module may refuse the unit (the hardcore immunity), as BasicAI asks
    if (McmHookWanted(MCM_HOOK_CREATURE_CAN_AGGRO))
    {
        McmHookCreatureCanAggro mcmHook;
        McmHookInit(mcmHook, MCM_HOOK_CREATURE_CAN_AGGRO);
        mcmHook.creature = m_creature;
        mcmHook.target = pWho;
        mcmHook.stage = 0;
        McmFireHook(mcmHook);
        if (mcmHook.result)
            return;
    }

    // a stopped hold has no victim, so the out-of-combat branch below would fire EVENT_T_OOC_LOS and summon guards mid-fight;
    // the creature is in combat and picks no one up (AttackStart is refused too).
    // The same for a hidden or soft hold in combat whose victim is gone (IsHoldBlindInCombat).
    if (IsHoldBlindInCombat())
        return;

    // Check for OOC LOS Event
    if (!m_creature->GetVictim())
    {
        if (!m_bEmptyList)
            UpdateEventsOn_MoveInLineOfSight(pWho);

        if (m_bCanSummonGuards && pWho->IsPlayer() && m_creature->IsWithinDistInMap(pWho, m_creature->GetDetectionRange()) &&
            m_creature->IsHostileTo(pWho) && pWho->IsTargetableBy(m_creature) && m_creature->IsWithinLOSInMap(pWho))
        {
            SummonGuard(pWho);
        }
    }

    if (m_creature->IsNeutralToAll())
        return;

    // no aggro by sight, out of combat or in (a script's detection step): the OOC_LOS events above still ran
    if (m_creature->HasNoSightAggro())
        return;

    // Check this now to prevent calling expensive functions (IsInAccessablePlaceFor / IsWithinLOSInMap)
    if (m_creature->GetVictim() && !m_creature->GetMap()->IsDungeon())
        return;

    if (!m_creature->CanFly() && !m_creature->IsSightAggroNoHeight() && m_creature->GetDistanceZ(pWho) > CREATURE_Z_ATTACK_RANGE)
        return;

    if (m_creature->CanInitiateAttack() && pWho->IsTargetableBy(m_creature))
    {
        float const attackRadius = m_creature->GetAttackDistance(pWho);
        if (m_creature->IsWithinDistInMap(pWho, attackRadius, true, SizeFactor::None) && m_creature->IsHostileTo(pWho))
        {
            if (!m_creature->GetVictim())
            {
                if (m_creature->IsWithinLOSInMap(pWho) && pWho->IsInAccessablePlaceFor(m_creature))
                    AttackStart(pWho);
            }
            else if (m_creature->GetMap()->IsDungeon())
            {
                if (m_creature->IsWithinLOSInMap(pWho) && pWho->IsInAccessablePlaceFor(m_creature) && !RefusesByAttackFilter(pWho))
                {
                    m_creature->AddThreat(pWho);
                    pWho->SetInCombatWith(m_creature);
                }
            }
        }
    }
}

void CreatureEventAI::UpdateEventsOn_MoveInLineOfSight(Unit* pWho)
{
    for (auto& itr : m_CreatureEventAIList)
    {
        if (itr.Event.event_type == EVENT_T_OOC_LOS)
        {
            // param1's low byte is the reaction, the bits above it are eUnitInLosFlags
            uint32 const reaction = itr.Event.ooc_los.reaction & ULR_REACTION_MASK;
            uint32 const losFlags = itr.Event.ooc_los.reaction & ULF_ALL;

            // ULF_OWNER_PLAYER: the unit seen stands for its player; range, line of sight and the unattackable skip stay on the unit seen itself
            Unit* actor = pWho;
            if (losFlags & ULF_OWNER_PLAYER)
            {
                Player* const owner = pWho->GetCharmerOrOwnerPlayerOrPlayerItself();
                if (!owner || owner->IsGameMaster() || !owner->IsInMap(m_creature))
                    continue;
                actor = owner;
            }

            if ((losFlags & ULF_PLAYERS_ONLY) && !actor->IsPlayer())
                continue;

            if ((losFlags & ULF_SKIP_UNATTACKABLE) && (pWho->HasAuraType(SPELL_AURA_FEIGN_DEATH) || pWho->HasAuraType(SPELL_AURA_MOD_UNATTACKABLE)))
                continue;

            //can trigger if closer than fMaxAllowedRange
            float fMaxAllowedRange = (float)itr.Event.ooc_los.maxRange;

            //if range is ok and we are actually in LOS (ULF_NO_LOS: the line of sight is not asked)
            if (m_creature->IsWithinDistInMap(pWho, fMaxAllowedRange))
            {
                if ((reaction == ULR_ANY) ||
                    (reaction == ULR_NON_HOSTILE && !m_creature->IsHostileTo(actor)) ||
                    (reaction == ULR_HOSTILE && m_creature->IsHostileTo(actor)))
                    if ((losFlags & ULF_NO_LOS) || m_creature->IsWithinLOSInMap(pWho))
                        ProcessEvent(itr, actor);
            }
        }
    }
}

void CreatureEventAI::SpellHit(SpellCaster* pCaster, SpellEntry const* pSpellEntry)
{
    if (m_bEmptyList)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        switch (i.Event.event_type)
        {
            case EVENT_T_HIT_BY_SPELL:
            {
                //If spell id matches (or no spell id) & if spell school matches (or no spell school)
                if (!i.Event.hit_by_spell.spellId || pSpellEntry->Id == i.Event.hit_by_spell.spellId)
                    if (GetSchoolMask(pSpellEntry->School) & i.Event.hit_by_spell.schoolMask)
                        ProcessEvent(i, pCaster);
                break;
            }
            case EVENT_T_HIT_BY_AURA:
            {
                if (!i.Event.hit_by_aura.auraType || pSpellEntry->HasAura(AuraType(i.Event.hit_by_aura.auraType)))
                    ProcessEvent(i, pCaster);
                break;
            }
        }
    }
}

// EVENT_T_DAMAGE_TAKEN: before the hit is cut from health -- melee, spells, periodic
// ticks; not DEAL_DAMAGE's or an instant kill's. A rule that fired then clamps or absorbs the hit;
// one whose action killed or despawned the creature leaves nothing to hit.
void CreatureEventAI::DamageTaken(Unit* pDoneBy, uint32& uiDamage)
{
    // a creature with a melee height limit: the attacker that can reach it is told to stop its melee swing (before any rule, and with no rules at all)
    if (pDoneBy && m_creature->GetMeleeZLimit() < 1.0f && pDoneBy->CanReachWithMeleeSpellAttack(m_creature))
        pDoneBy->SendMeleeAttackStop(m_creature);

    if (m_bEmptyList || m_bInDamageTaken || !pDoneBy || !uiDamage)
        return;

    uint32 const maxHealth = m_creature->GetMaxHealth();
    if (!maxHealth)
        return;

    m_bInDamageTaken = true;
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type != EVENT_T_DAMAGE_TAKEN)
            continue;
        uint32 const mode = i.Event.damage_taken.mode;
        if (pDoneBy == m_creature && !(mode & DAMAGE_TAKEN_COUNT_SELF))
            continue;
        // the minimum hit (the high 16 bits of the mode) and the record are compared with the hit as this rule sees it:
        // an earlier rule of the creature may have clamped or absorbed it already
        if (uiDamage < (mode >> 16))
            continue;
        if ((mode & DAMAGE_TAKEN_RECORD) && uiDamage < i.BiggestHit)
            continue;

        uint32 const percent = i.Event.damage_taken.percent;
        uint32 const health = m_creature->GetHealth();
        uint32 const left = uiDamage >= health ? 0 : health - uiDamage;
        if (percent ? ((mode & DAMAGE_TAKEN_STRICT) ? uint64(left) * 100 >= uint64(maxHealth) * percent : uint64(left) * 100 > uint64(maxHealth) * percent) : left > 0)
            continue;

        if (!ProcessEvent(i, pDoneBy))
        {
            // an aborted action still cuts the hit when the rule says so; a blocked or chance-failed event does not
            if (!((mode & DAMAGE_TAKEN_CUT_ON_ABORT) && m_LastOutcome == OUTCOME_ABORTED))
                continue;
        }
        else
        {
            i.FiredByHit = true;
            m_bFiredByHit = true;
            i.BiggestHit = uiDamage;                        // only a fired hit moves the record
        }

        if (!m_creature->IsAlive() || !m_creature->IsInWorld())
        {
            uiDamage = 0;
            break;
        }

        switch (mode & DAMAGE_TAKEN_MODE_BITS)
        {
            case DAMAGE_TAKEN_CLAMP:
            {
                uint32 const floor = std::max<uint32>(1, uint32(uint64(maxHealth) * percent / 100));
                uint32 const now = m_creature->GetHealth();
                uiDamage = now > floor ? std::min(uiDamage, now - floor) : 0;
                break;
            }
            case DAMAGE_TAKEN_ABSORB:
                uiDamage = 0;
                break;
            default:
                break;
        }

        if (!uiDamage)
            break;
    }
    m_bInDamageTaken = false;
}

// EVENT_T_DAMAGE_DEALT: damage the creature itself deals, called from SpellCaster::DealDamageMods with the damage after armor, resists and absorbs (the damage the
// victim is about to take, before the victim's own DamageTaken rules; a fully absorbed or resisted hit, a miss, a dodge or a parry is 0 and fires only a rule with
// DAMAGE_DEALT_ON_ZERO, param1 0x100) -- melee, spells, periodic ticks, reflected and split damage; not DEAL_DAMAGE steps. The victim is the invoker. The damage is never changed.
// The classes derived from this one (PetEventAI, GuardEventAI) do not override it: a pet's or a guard's rule fires the same way.
void CreatureEventAI::DamageDeal(Unit* pVictim, uint32& uiDamage)
{
    if (m_bEmptyList || m_bInDamageDeal || !pVictim)
        return;

    m_bInDamageDeal = true;
    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type != EVENT_T_DAMAGE_DEALT)
            continue;

        bool wanted = true;
        // a hit of 0 (a miss, a dodge, a parry, a full absorb) fires only a rule that asks for it with DAMAGE_DEALT_ON_ZERO, and that rule skips the minimum damage
        bool const onZero = (i.Event.damage_dealt.filter & DAMAGE_DEALT_ON_ZERO) != 0;
        if (!uiDamage && !onZero)
            continue;

        switch (i.Event.damage_dealt.filter & DAMAGE_DEALT_FILTER_MASK)
        {
            case SPELL_HIT_TARGET_PLAYER:
                wanted = pVictim->IsPlayer();
                break;
            case SPELL_HIT_TARGET_PLAYER_OR_THEIRS:
                wanted = pVictim->IsCharmerOrOwnerPlayerOrPlayerItself();
                break;
            case SPELL_HIT_TARGET_NOT_SELF:
                wanted = pVictim != m_creature;
                break;
            default:
                break;
        }
        if (!wanted || (uiDamage && uiDamage < std::max<uint32>(1, i.Event.damage_dealt.minDamage)))
            continue;

        if (ProcessEvent(i, pVictim))
        {
            // the hit that opens a fight comes before EnterCombat, which would enable the rule again and zero its time
            i.FiredByHit = true;
            m_bFiredByHit = true;
        }

        // a rule's action may have killed or removed the creature: no further rule runs
        if (!m_creature->IsAlive() || !m_creature->IsInWorld())
            break;
    }
    m_bInDamageDeal = false;
}

void CreatureEventAI::SpellHitTarget(Unit* pTarget, SpellEntry const* pSpellEntry)
{
    if (m_bEmptyList || !pTarget || !pSpellEntry)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type != EVENT_T_SPELL_HIT_TARGET)
            continue;
        if (i.Event.spell_hit_target.spellId && pSpellEntry->Id != i.Event.spell_hit_target.spellId)
            continue;

        bool wanted = true;
        switch (i.Event.spell_hit_target.filter)
        {
            case SPELL_HIT_TARGET_PLAYER:
                wanted = pTarget->IsPlayer();
                break;
            case SPELL_HIT_TARGET_PLAYER_OR_THEIRS:
                wanted = pTarget->IsCharmerOrOwnerPlayerOrPlayerItself();
                break;
            case SPELL_HIT_TARGET_NOT_SELF:
                wanted = pTarget != m_creature;
                break;
            default:
                break;
        }
        if (wanted)
            ProcessEvent(i, pTarget);
    }
}

void CreatureEventAI::MovementInform(uint32 type, uint32 id)
{
    if (m_bEmptyList)
        return;

    for (auto& i : m_CreatureEventAIList)
        if (i.Event.event_type == EVENT_T_MOVEMENT_INFORM)
            if (i.Event.move_inform.motionType == type && i.Event.move_inform.pointId == id)
                ProcessEvent(i);
}

void CreatureEventAI::UpdateAI(uint32 const diff)
{
    // An escort under a script: what is hostile in aggro range is pulled onto it, as the escort AI does for a passive escort
    if (m_creature->HasScriptEscort() && !m_creature->HasScriptEscortNoPull() && !m_creature->IsInCombat())
    {
        if (Unit* pTarget = m_creature->SelectNearestHostileUnitInAggroRange(true))
            if (pTarget->IsCreature() && pTarget->AI() && !pTarget->GetCharmInfo() && !pTarget->IsInCombat())
                pTarget->AI()->AttackStart(m_creature);
    }

    // held (possess / charm) with the AI kept: no pick (and so no evade), no event pass, no spell list, timers frozen (m_EventDiff does not grow);
    // the charmer's victim gets the white swings.
    if (IsHeldAtControl())
    {
        if (m_creature->IsAlive() && m_creature->GetVictim())
            DoMeleeAttackIfReady();
        return;
    }

    // SET_VISIBILITY with SVF_HOLD hid it, or COMBAT_HOLD stopped it: the target stays clear, no pick, no swing, no spells; timers and events run.
    // A soft hold with COMBAT_HOLD 0x10 still picks (first, as a script that picks and then clears the guid); with 0x40 it keeps its victim and swings and casts.
    CreatureHold const holdState = m_creature->GetHold();
    bool const hold = holdState != HOLD_NONE;
    bool const fixate = holdState == HOLD_SOFT && m_holdFixate;
    bool Combat;
    if (hold)
    {
        // COMBAT_HOLD datalong2 0x2 keeps the target guid, 0x4 skips the self-evade below (flags of the stopped and the soft hold, not of a hidden one)
        bool const flagged = holdState == HOLD_STOPPED || holdState == HOLD_SOFT;
        bool const picks = holdState == HOLD_SOFT && m_holdPicks;
        // 0x20: the swing state is cleared each update without a packet
        if (holdState == HOLD_SOFT && m_holdQuietMelee)
            m_creature->ClearUnitState(UNIT_STATE_MELEE_ATTACKING);
        if (picks && m_creature->IsAlive() && !(m_holdNoSelfEvade && !m_creature->GetTauntTarget() && m_creature->GetThreatManager().isThreatListEmpty()))
            m_creature->SelectHostileTarget();
        // 0x40: a fixed creature whose victim is gone takes the next one once; the hold keeps that one
        if (fixate && m_creature->IsAlive() && m_creature->IsInCombat() && !m_creature->GetVictim())
            m_creature->SelectHostileTarget();
        if (m_creature->IsAlive() && !m_creature->GetTargetGuid().IsEmpty() && !fixate && !(flagged && m_holdKeepsTargetGuid))
            m_creature->SetTargetGuid(ObjectGuid());
        // a wipe under the hold: with no one left to pick, SelectHostileTarget takes its evade branch (EnterEvadeMode ends the hold)
        if (!picks && m_creature->IsAlive() && m_creature->IsInCombat() && !m_creature->GetTauntTarget()
            && m_creature->GetThreatManager().isThreatListEmpty() && !m_creature->HasExtraFlag(CREATURE_FLAG_EXTRA_NO_THREAT_LIST)
            && !(flagged && m_holdNoSelfEvade))
            m_creature->SelectHostileTarget();
        Combat = m_creature->IsInCombat();
    }
    else if (m_meleePicker && m_pickerReachOnly)
    {
        // The melee picker in mode 2: the tentacle's reach-only targeting takes the place of SelectHostileTarget: no evade, no chase.
        // With melee off nothing is targeted at all.
        if (IsMeleeAttackEnabled())
            DoMeleePicker(true, true);
        Combat = m_creature->IsInCombat();
    }
    else
    {
        // a member of a threat pool attacks the top of the pool's table and skips its own pick; with no pool victim it falls back to SelectHostileTarget (its evade too)
        bool const pooled = m_threatPool && m_creature->IsAlive() && m_creature->IsInCombat() && DoThreatPool(diff);

        //Check if we are in combat (also updates calls threat update code)
        if (!pooled)
            m_creature->SelectHostileTarget();

        Combat = m_creature->GetVictim();
    }

    //Must return if creature isn't alive. Normally select hostil target and get victim prevent this
    if (!m_creature->IsAlive())
        return;

    // A hit's rules are past EnterCombat by now.
    if (m_bFiredByHit)
    {
        for (auto& i : m_CreatureEventAIList)
            i.FiredByHit = false;
        m_bFiredByHit = false;
    }

    // COMBAT_HOLD datalong2 0x1 -- a stopped or soft hold that pauses the event pass. A flag left from a hold that has ended is dropped here.
    bool pauseEvents = false;
    if (m_holdPausesTimers)
    {
        if (holdState == HOLD_STOPPED || holdState == HOLD_SOFT)
            pauseEvents = true;
        else
            m_holdPausesTimers = false;
    }

    if (pauseEvents)
    {
        m_bSpacedPopped = false;
        m_bPassEnded = false;
    }
    else if (!m_bEmptyList)
        UpdateEventsOn_UpdateAI(diff, Combat);

    if (Combat && (!hold || (fixate && m_creature->GetVictim())))
    {
        // an EFLAG_ONE_ACTION_PER_UPDATE event ran (m_bPassEnded): the spell list does not count this update, as a script's return before UpdateSpellsList does
        if (!m_CreatureSpells.empty() && !m_bPassEnded)
            UpdateSpellsList(diff);

        // the melee picker looks at every update, before the melee (its swing is the white hit's replacement, so only when no spaced event popped, below).
        // Mode 2 picked and swung at the top of this update (it took SelectHostileTarget's place), so neither the picker nor the swing runs again
        bool pickerSwings = m_meleePicker && m_pickerReachOnly;
        if (m_meleePicker && !m_pickerReachOnly && IsMeleeAttackEnabled())
        {
            pickerSwings = !(m_pickerFlags & MELEE_PICKER_NO_SWING);
            DoMeleePicker(!m_bSpacedPopped);
        }

        // swing only when no event was popped
        if (!m_bSpacedPopped && !pickerSwings)
        {
            // the swing cast before the swing: with a victim and the attack ready, the roll and the cast come first
            if (m_swingSpell && !(m_swingFlags & SWING_CAST_AFTER_SWING) && m_creature->GetVictim() && m_creature->IsAttackReady(BASE_ATTACK))
                DoSwingCast();

            // a spell in place of the white hit. A spell swing counts as no swing for SWING_CAST_AFTER_SWING
            bool swung = false;
            if (m_meleeSpell)
                DoMeleeSpellIfReady();
            else
                swung = DoMeleeAttackIfReady();

            // the swing cast after the swing: only when a swing went out
            if (swung && m_swingSpell && (m_swingFlags & SWING_CAST_AFTER_SWING))
                DoSwingCast();
        }
    }
}

// The spell set by SetMeleeSpell takes the swing's place: cast at the victim when the swing is ready and the victim in reach. The swing timer is reset whether or not
// the cast took. No white hit while a spell is set, and none while melee is off (SetMeleeAttack): the spell does not add a swing.
void CreatureEventAI::DoMeleeSpellIfReady()
{
    if (!IsMeleeAttackEnabled())
        return;

    Unit* pVictim = m_creature->GetVictim();
    if (!pVictim || !m_creature->IsAttackReady() || !m_creature->CanReachWithMeleeAutoAttack(pVictim))
        return;

    m_creature->TryToCast(pVictim, m_meleeSpell, m_meleeSpellFlags, 0u);
    m_creature->ResetAttackTimer();
}

// The pool recalculates on the member's own countdown and the member attacks the top of the table on every update, with AttackStart (a victim it already
// has is left alone). Rows that want the pooled victim (the casts, the line of sight) read GetVictim after this. True when the pool gave a victim: UpdateAI then
// skips SelectHostileTarget, which would AttackStart the member's own top first and switch twice an update.
bool CreatureEventAI::DoThreatPool(uint32 diff)
{
    Map* pMap = m_creature->GetMap();
    ObjectGuid const victimGuid = pMap->ThreatPoolTick(m_threatPool, m_creature->GetObjectGuid(), diff);
    if (victimGuid.IsEmpty())
        return false;

    Unit* pVictim = pMap->GetUnit(victimGuid);
    if (!pVictim)
        return false;

    if (pVictim != m_creature->GetVictim())
        AttackStart(pVictim);
    return true;
}

void CreatureEventAI::LeaveThreatPool()
{
    if (!m_threatPool)
        return;

    m_creature->GetMap()->ThreatPoolLeave(m_threatPool, m_creature->GetObjectGuid());
    m_threatPool = 0;
}

// The swing cast (SetSwingCast). The condition is tested first with the creature as source and target (the auras are tested before the roll), then one roll
// urand(0, N - 1) == 0 (N 1 is every time), then the cast on the creature itself or on its victim.
void CreatureEventAI::DoSwingCast()
{
    Unit* pTarget = (m_swingFlags & SWING_CAST_SELF) ? static_cast<Unit*>(m_creature) : m_creature->GetVictim();
    if (!pTarget)
        return;

    if (m_swingCondition && !IsConditionSatisfied(m_swingCondition, m_creature, m_creature->GetMap(), m_creature, CONDITION_FROM_EVENTAI))
        return;

    if (m_swingChance > 1 && urand(0, m_swingChance - 1) != 0)
        return;

    m_creature->TryToCast(pTarget, m_swingSpell, m_swingCastFlags, 0u);
}

// The melee picker (SetMeleePicker; Ragnaros and Ouro). The check runs on every update, only the swing waits for the attack timer.
// The first step that matches wins; every unit must be in reach (CanReachWithMeleeAutoAttack) and in LoS, and its class in the mask:
//   1. the victim, if it is a player who is not a GM -- no hand-over;
//   2. else the top-threat non-GM player (SELECT_FLAG_PLAYER_NOT_GM);
//   3. else the top-threat pet (SELECT_FLAG_PET);
//   4. else the top-threat non-player (SELECT_FLAG_NOT_PLAYER), which can be the victim itself (no special case).
// Steps 2-4 hand the victim's threat over: modifyThreatPercent(victim, -p) then (pick, +p); with MELEE_PICKER_ADD_VICTIM_THREAT the victim's threat is read first,
// cut by p percent, then addThreat(pick, it). The victim is not set directly, the next SelectHostileTarget takes the new top. The swing (AttackerStateUpdate at the
// step's unit, ResetAttackTimer) is when the swing is ready and no spell is being cast; with MELEE_PICKER_NO_SWING it never happens here. allowSwing is false for an
// update that popped a spaced event.
// reachOnly (mode 2) is the whole of the C'Thun tentacle's melee update and target pick and ignores allowSwing and the mode-1 settings: UpdateAI calls it in place of
// SelectHostileTarget, so the unit never evades and never chases. A cast in progress counts as a target; a taunter in reach is the target, one out of reach loses
// all its threat; else a random attacker in reach is the test: an old victim that is out of reach (and is not that attacker) loses all its threat, and the target is
// the threat list's top. No target: AttackStop, and with MELEE_PICKER_RESET_FACING the unit turns to its home orientation (server side only, no packet). Unless
// crowd-controlled it faces the target and AttackStarts it; with a target it swings itself.
void CreatureEventAI::DoMeleePicker(bool allowSwing, bool reachOnly)
{
    if (reachOnly)
    {
        if (!m_creature->IsAlive())
            return;

        bool hasTarget = false;
        if (m_creature->IsNonMeleeSpellCasted(false))
            hasTarget = true;
        else
        {
            Unit* oldTarget = m_creature->GetVictim();
            Unit* target = nullptr;

            Unit::AuraList const& tauntAuras = m_creature->GetAurasByType(SPELL_AURA_MOD_TAUNT);
            for (auto it = tauntAuras.crbegin(); it != tauntAuras.crend(); ++it)
            {
                Unit* caster = (*it)->GetCaster();
                if (!caster)
                    continue;

                if (caster->IsInMap(m_creature) && caster->IsTargetableBy(m_creature) && m_creature->CanReachWithMeleeAutoAttack(caster))
                {
                    target = caster;
                    break;
                }
                m_creature->GetThreatManager().modifyThreatPercent(caster, -100);
            }

            if (!target)
            {
                Unit* tmpTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, static_cast<SpellEntry const*>(nullptr), SELECT_FLAG_IN_MELEE_RANGE);

                if (oldTarget && tmpTarget != oldTarget && !oldTarget->CanReachWithMeleeAutoAttack(m_creature))
                    m_creature->GetThreatManager().modifyThreatPercent(oldTarget, -100);

                if (tmpTarget)
                    target = m_creature->GetThreatManager().getHostileTarget();     // forces the threat list's update
            }

            if (target)
            {
                if (!m_creature->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_PENDING_STUNNED | UNIT_STATE_FEIGN_DEATH | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                    && (!m_creature->HasAuraType(SPELL_AURA_MOD_FEAR) || m_creature->HasAuraType(SPELL_AURA_PREVENTS_FLEEING)) && !m_creature->HasAuraType(SPELL_AURA_MOD_CONFUSE))
                {
                    m_creature->SetInFront(target);
                    AttackStart(target);
                }
                hasTarget = true;
            }
        }

        if (hasTarget)
            DoMeleeAttackIfReady();
        else
        {
            if (m_creature->GetVictim())
                m_creature->AttackStop();
            if (m_pickerFlags & MELEE_PICKER_RESET_FACING)
            {
                // GetHomePosition falls back to the respawn coordinates and then to the summon point, whose orientation is the one the summon was created with
                float homeX, homeY, homeZ, homeO;
                m_creature->GetHomePosition(homeX, homeY, homeZ, homeO);
                m_creature->SetOrientation(homeO);
            }
        }
        return;
    }

    Unit* pVictim = m_creature->GetVictim();
    if (!pVictim)
        return;

    uint32 const mask = (m_pickerClassMask & MELEE_REACH_CLASS_MASK) ? (m_pickerClassMask & MELEE_REACH_CLASS_MASK) : uint32(MELEE_REACH_CLASS_MASK);

    Unit* pPick = nullptr;
    bool handOver = false;

    if (pVictim->IsPlayer() && IsMeleeReachClassEligible(pVictim, mask) &&
        m_creature->CanReachWithMeleeAutoAttack(pVictim) && m_creature->IsWithinLOSInMap(pVictim))
    {
        pPick = pVictim;
    }
    else
    {
        uint32 const common = SELECT_FLAG_IN_MELEE_RANGE | SELECT_FLAG_IN_LOS;
        SpellEntry const* const noSpell = nullptr;
        if (mask & MELEE_REACH_PLAYER)
            pPick = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 0, noSpell, common | SELECT_FLAG_PLAYER_NOT_GM);
        if (!pPick && (mask & MELEE_REACH_PET))
            pPick = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 0, noSpell, common | SELECT_FLAG_PET);
        if (!pPick && (mask & MELEE_REACH_OTHER))
            pPick = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 0, noSpell, common | SELECT_FLAG_NOT_PLAYER);
        handOver = pPick != nullptr;
    }

    if (!pPick)
        return;                                             // nothing in reach: no hand-over, no swing

    if (handOver)
    {
        ThreatManager& threat = m_creature->GetThreatManager();
        int32 const percent = int32(m_pickerPercent);
        if (m_pickerFlags & MELEE_PICKER_ADD_VICTIM_THREAT)
        {
            uint32 const victimThreat = uint32(threat.getThreat(pVictim));
            threat.modifyThreatPercent(pVictim, -percent);
            threat.addThreat(pPick, float(victimThreat));
        }
        else
        {
            threat.modifyThreatPercent(pVictim, -percent);
            threat.modifyThreatPercent(pPick, percent);
        }
    }

    if (!(m_pickerFlags & MELEE_PICKER_NO_SWING) && allowSwing && m_creature->IsAttackReady() && !m_creature->IsNonMeleeSpellCasted(false))
    {
        m_creature->AttackerStateUpdate(pPick);
        m_creature->ResetAttackTimer();
    }
}

bool CreatureEventAI::IsChainTimer(CreatureEventAI_Event const& event)
{
    return event.event_type == EVENT_T_TIMER_IN_COMBAT && (event.event_flags & EFLAG_SPACED_OR_PRECISE)
        && !(event.event_flags & EFLAG_REPEATABLE) && event.timer.repeatMin;
}

void CreatureEventAI::StartChainedTimers(uint32 eventId)
{
    if (!m_bHasChain)
        return;

    for (uint32 index = 0; index < m_CreatureEventAIList.size(); ++index)
    {
        CreatureEventAIHolder& holder = m_CreatureEventAIList[index];
        if (!IsChainTimer(holder.Event) || holder.Event.timer.repeatMin != eventId)
            continue;

        if (holder.Due)
            RemoveFromSpacedQueue(index);
        holder.Armed = true;
        holder.Enabled = true;
        holder.UpdateRepeatTimer(m_creature, holder.Event.timer.initialMin, holder.Event.timer.initialMax);
        if (ServerTrace::On())
            ServerTrace::EventAITimer(m_creature, holder.Event.event_id, holder.Time, true);
    }
}

void CreatureEventAI::ClearSpacedQueues(bool resetConfig)
{
    for (auto& q : m_SpacedQueues)
    {
        q.due.clear();
        q.sinceLastPop = 0;
        if (resetConfig)
        {
            q.gap = 0;
            q.retry = 0;
            q.abortRetry = 0;
            q.abortFree = false;
        }
    }
    for (auto& i : m_CreatureEventAIList)
    {
        i.Due = false;
        if (resetConfig)
            i.AbortRetryMs = 0;
        i.RetryInvoker = ObjectGuid();
        i.RetryPending = false;
        // a retry of a spaced event of a non-timer type (SCRIPT, AGGRO) does not outlive the fight
        if ((i.Event.event_flags & EFLAG_SPACED) && i.Event.event_type != EVENT_T_TIMER_IN_COMBAT)
            i.Time = 0;
    }
    m_SpacedClock = 0;
}

void CreatureEventAI::RemoveFromSpacedQueue(uint32 index)
{
    for (auto& q : m_SpacedQueues)
        q.due.erase(std::remove_if(q.due.begin(), q.due.end(), [index](SpacedEntry const& e) { return e.index == index; }), q.due.end());
    m_CreatureEventAIList[index].Due = false;
}

// overshoot: ms by which the event is past its due time already (a timer that ran out in the middle of an update)
void CreatureEventAI::EnqueueSpaced(CreatureEventAIHolder& holder, uint32 overshoot, SpellCaster* invoker)
{
    if (holder.Due)
        return;
    // a trigger while a retry of 0 is pending queues the event once: the retry is spent, its invoker too
    holder.RetryPending = false;
    holder.RetryInvoker = ObjectGuid();

    uint32 const index = uint32(&holder - m_CreatureEventAIList.data());
    SpacedQueue& q = m_SpacedQueues[(holder.Event.event_flags & EFLAG_SPACED_QUEUE2) ? 1 : 0];
    holder.Due = true;
    q.due.push_back(SpacedEntry{ index, invoker ? invoker->GetObjectGuid() : ObjectGuid(), m_SpacedClock - std::min(overshoot, m_SpacedClock) });
}

// The timers of the spaced and precise events count down on every update, and one event pops per queue per gap. The queues work in combat only;
// the precise timers of types 1 (out of combat), 27 (missing aura) and 38 count out of it too (a type 0 timer in combat only, type 27 is tried in combat only).
void CreatureEventAI::UpdateSpacedEvents(uint32 const diff, bool Combat)
{
    if (!m_bHasSpaced)
        return;

    if (Combat)
    {
        m_SpacedClock += diff;
        for (auto& q : m_SpacedQueues)
            q.sinceLastPop = std::min<uint32>(q.sinceLastPop + diff, 0x7FFFFFFF);
    }

    for (uint32 index = 0; index < m_CreatureEventAIList.size(); ++index)
    {
        CreatureEventAIHolder& holder = m_CreatureEventAIList[index];
        if (!(holder.Event.event_flags & EFLAG_SPACED_OR_PRECISE))
            continue;
        bool const precise = (holder.Event.event_flags & EFLAG_PRECISE) != 0;
        bool const anywhere = precise && holder.Event.event_type != EVENT_T_TIMER_IN_COMBAT;
        if (!Combat && !anywhere)
            continue;
        // a spaced event of another type (SCRIPT, AGGRO) is queued by its trigger; here it only counts down the retry of a blocked or aborted pop
        bool const retrying = !precise && holder.Event.event_type != EVENT_T_TIMER_IN_COMBAT;
        if (retrying && !holder.RetryPending)
            continue;
        if (!holder.Enabled || !holder.Armed || holder.Due)
            continue;
        // a held out of combat timer waits: a fight or an evade neither counts it down nor eats its wait
        if ((holder.Event.event_flags & EFLAG_TIMER_OOC_HOLD) && (m_creature->IsInCombat() || m_creature->IsInEvadeMode()))
            continue;
        // an event blocked by the phase mask neither counts down nor pops
        if (holder.Event.event_inverse_phase_mask & (1 << m_Phase))
            continue;
        // a timer with EFLAG_TIMER_COUNT_COND waits while its condition fails
        if (holder.Time && IsTimerHeldByCondition(holder))
        {
            if (!holder.TraceHeld)
            {
                holder.TraceHeld = true;
                if (ServerTrace::On())
                    ServerTrace::EventAI(m_creature, nullptr, holder, "held", -1, m_Phase);
            }
            continue;
        }
        if (holder.TraceHeld)
        {
            holder.TraceHeld = false;
            if (ServerTrace::On())
                ServerTrace::EventAI(m_creature, nullptr, holder, "released", -1, m_Phase);
        }

        if (holder.Time > diff)
        {
            holder.Time -= diff;
            continue;
        }

        uint32 const overshoot = diff - holder.Time;
        uint32 const waitBeforeUpdate = holder.Time;
        holder.Time = 0;
        if (precise)
        {
            if (holder.Event.event_type == EVENT_T_MISSING_AURA && !Combat)
                continue;

            ProcessEvent(holder);
            // an aborted action leaves the wait as it was before this update, so the retry has to wait it out
            if ((holder.Event.event_flags & EFLAG_RETRY_KEEP_WAIT) && m_LastOutcome == OUTCOME_ABORTED)
                holder.Time = waitBeforeUpdate;
            // one action per update: the rest of the pass, the spell list and the swing wait for the next update
            if ((holder.Event.event_flags & EFLAG_ONE_ACTION_PER_UPDATE) && m_LastOutcome == OUTCOME_RAN)
            {
                m_bSpacedPopped = true;
                m_bPassEnded = true;
                return;
            }
        }
        else
        {
            SpellCaster* retryInvoker = nullptr;
            if (retrying && !holder.RetryInvoker.IsEmpty())
                if (WorldObject* object = m_creature->GetMap()->GetWorldObject(holder.RetryInvoker))
                    retryInvoker = object->ToSpellCaster();
            holder.RetryInvoker = ObjectGuid();
            holder.RetryPending = false;
            EnqueueSpaced(holder, overshoot, retryInvoker);
        }
    }

    if (!Combat)
        return;

    for (auto& q : m_SpacedQueues)
    {
        if (!m_creature->IsAlive())
            return;
        if (q.due.empty() || q.sinceLastPop < q.gap)
            continue;

        // the due event that has waited longest, ties in the order they became due
        int best = -1;
        for (uint32 k = 0; k < q.due.size(); ++k)
        {
            if (m_CreatureEventAIList[q.due[k].index].Event.event_inverse_phase_mask & (1 << m_Phase))
                continue;
            if (best < 0 || q.due[k].dueAt < q.due[best].dueAt)
                best = int(k);
        }
        if (best < 0)
            continue;

        SpacedEntry const entry = q.due[best];
        q.due.erase(q.due.begin() + best);
        CreatureEventAIHolder& holder = m_CreatureEventAIList[entry.index];
        holder.Due = false;
        uint32 const sinceBefore = q.sinceLastPop;
        bool const poppedBefore = m_bSpacedPopped;          // another queue or an ONE_ACTION_PER_UPDATE event may have set it in this update
        q.sinceLastPop = 0;                                 // whatever happens next
        m_bSpacedPopped = true;

        SpellCaster* invoker = nullptr;
        if (!entry.invoker.IsEmpty())
            if (WorldObject* object = m_creature->GetMap()->GetWorldObject(entry.invoker))
                invoker = object->ToSpellCaster();
        ProcessEvent(holder, invoker, true);
        // A queue set to abortFree takes no gap for a pop whose action aborted under CHECK_RESULT: nothing was cast, so the gap
        // left from the last real pop stays and the melee swing is not lost. One action per event is assumed.
        if (q.abortFree && m_LastOutcome == OUTCOME_ABORTED)
        {
            q.sinceLastPop = sinceBefore;
            m_bSpacedPopped = poppedBefore;
        }
        switch (m_LastOutcome)
        {
            case OUTCOME_BLOCKED:
                // A blocked pop took the gap and the event comes back. A retry of 0 is due the next update, as a
                // timer's 0 is: RetryPending, not Time, says a type 4/31 event is retrying.
                if (holder.Enabled)
                {
                    holder.Time = q.retry;
                    holder.RetryInvoker = entry.invoker;
                    holder.RetryPending = holder.Event.event_type != EVENT_T_TIMER_IN_COMBAT;
                }
                break;
            case OUTCOME_ABORTED:
                holder.Time = holder.AbortRetryMs ? holder.AbortRetryMs : q.abortRetry;
                holder.RetryInvoker = entry.invoker;
                holder.RetryPending = holder.Event.event_type != EVENT_T_TIMER_IN_COMBAT;
                break;
            default:
                break;
        }
    }
}

void CreatureEventAI::UpdateEventsOn_UpdateAI(uint32 const diff, bool Combat)
{
    m_bSpacedPopped = false;
    m_bPassEnded = false;
    UpdateSpacedEvents(diff, Combat);

    // an EFLAG_ONE_ACTION_PER_UPDATE event ran: the tick pass waits for the next update and keeps this update's time
    if (m_bPassEnded)
    {
        m_EventDiff += diff;
        m_EventUpdateTime = m_EventUpdateTime > diff ? m_EventUpdateTime - diff : 0;
        return;
    }

    //Events are only updated once every EVENT_UPDATE_TIME ms to prevent lag with large amount of events
    if (m_EventUpdateTime < diff)
    {
        m_EventDiff += diff;

        //Check for time based events
        for (auto& i : m_CreatureEventAIList)
        {
            // counted on every update by UpdateSpacedEvents
            if (i.Event.event_flags & EFLAG_SPACED_OR_PRECISE)
                continue;

            //Decrement Timers
            if (i.Time)
            {
                // a kept in-combat timer counts only with a victim; a conditional one only while its condition holds
                if (!Combat && (i.Event.event_flags & EFLAG_TIMER_COMBAT_KEEP))
                    continue;
                if (IsTimerHeldByCondition(i))
                {
                    if (!i.TraceHeld)
                    {
                        i.TraceHeld = true;
                        if (ServerTrace::On())
                            ServerTrace::EventAI(m_creature, nullptr, i, "held", -1, m_Phase);
                    }
                    continue;
                }
                if (i.TraceHeld)
                {
                    i.TraceHeld = false;
                    if (ServerTrace::On())
                        ServerTrace::EventAI(m_creature, nullptr, i, "released", -1, m_Phase);
                }
                if (i.Time > m_EventDiff)
                {
                    //Do not decrement timers if event cannot trigger in this phase
                    if (!(i.Event.event_inverse_phase_mask & (1 << m_Phase)))
                        i.Time -= m_EventDiff;

                    //Skip processing of events that have time remaining
                    continue;
                }
                else i.Time = 0;
            }

            //Events that are updated every EVENT_UPDATE_TIME
            switch (i.Event.event_type)
            {
                case EVENT_T_TIMER_OOC:
                case EVENT_T_FRIENDLY_MISSING_BUFF:
                    ProcessEvent(i);
                    break;
                case EVENT_T_TIMER_IN_COMBAT:
                case EVENT_T_MANA:
                case EVENT_T_HP:
                case EVENT_T_TARGET_HP:
                case EVENT_T_TARGET_CASTING:
                case EVENT_T_FRIENDLY_HP:
                case EVENT_T_FRIENDLY_IS_CC:
                case EVENT_T_AURA:
                case EVENT_T_TARGET_AURA:
                case EVENT_T_MISSING_AURA:
                case EVENT_T_TARGET_MISSING_AURA:
                case EVENT_T_VICTIM_ROOTED:
                    if (Combat)
                        ProcessEvent(i);
                    break;
                case EVENT_T_RANGE:
                    if (Combat)
                    {
                        if (m_creature->GetVictim() && m_creature->IsInMap(m_creature->GetVictim()))
                            if (m_creature->IsInRange(m_creature->GetVictim(), (float)i.Event.range.minDist, (float)i.Event.range.maxDist))
                                ProcessEvent(i);
                    }
                    break;
            }
        }

        m_EventDiff = 0;
        m_EventUpdateTime = EVENT_UPDATE_TIME;
    }
    else
    {
        m_EventDiff += diff;
        m_EventUpdateTime -= diff;
    }
}

//*********************************
//*** Functions used globally ***

void CreatureEventAI::ReceiveEmote(Player* pPlayer, uint32 text_emote)
{
    if (m_bEmptyList)
        return;

    for (auto& itr : m_CreatureEventAIList)
    {
        if (itr.Event.event_type == EVENT_T_RECEIVE_EMOTE)
        {
            if (itr.Event.receive_emote.emoteId != text_emote)
                continue;

            ProcessEvent(itr, pPlayer);
        }
    }
}

void CreatureEventAI::OnScriptEventHappened(uint32 uiEvent, uint32 uiData, WorldObject* pInvoker)
{
    if (m_bEmptyList)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_SCRIPT)
            if ((i.Event.map_event.eventId == uiEvent) && (i.Event.map_event.data == uiData))
                ProcessEvent(i, ToUnit(pInvoker));
    }
}

void CreatureEventAI::GroupMemberJustDied(Creature* pUnit, bool isLeader)
{
    if (m_bEmptyList)
        return;

    for (auto& i : m_CreatureEventAIList)
    {
        if (i.Event.event_type == EVENT_T_GROUP_MEMBER_DIED)
        {
            if (i.Event.group_member_died.creatureId && (i.Event.group_member_died.creatureId != pUnit->GetEntry()))
                continue;

            if (((bool)i.Event.group_member_died.isLeader) == isLeader)
                ProcessEvent(i, pUnit);
        }
    }
}

void CreatureEventAI::OnMoveInStealth(Unit* who)
{
    if (!CanTriggerAlert(who))
        return;

    TriggerAlertDirect(who);

    if (!m_bEmptyList)
    {
        for (auto& i : m_CreatureEventAIList)
            if (i.Event.event_type == EVENT_T_STEALTH_ALERT)
                ProcessEvent(i, who);
    }
}
