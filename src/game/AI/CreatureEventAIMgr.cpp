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
#include "Database/DatabaseEnv.h"
#include "SQLStorages.h"
#include "CreatureEventAI.h"
#include "CreatureEventAIMgr.h"
#include "ObjectMgr.h"
#include "ProgressBar.h"
#include "Policies/SingletonImp.h"
#include "ObjectGuid.h"
#include "GridDefines.h"
#include "Conditions.h"
#include "ScriptMgr.h"

INSTANTIATE_SINGLETON_1(CreatureEventAIMgr);

// -------------------
void CreatureEventAIMgr::LoadCreatureEventAI_Events()
{
    //Drop Existing EventAI List
    m_CreatureEventAI_Event_Map.clear();

    // Gather event data
    std::unique_ptr<QueryResult> result = WorldDatabase.Query("SELECT id, creature_id, condition_id, event_type, event_inverse_phase_mask, event_chance, event_flags, "
                          "event_param1, event_param2, event_param3, event_param4, "
                          "action1_script, action2_script, action3_script "
                          "FROM creature_ai_events ORDER BY id");   // a creature's rules in id order (an add's death reads the higher phase first)
    if (result)
    {
        BarGoLink bar(result->GetRowCount());
        uint32 Count = 0;

        do
        {
            bar.step();
            Field* fields = result->Fetch();

            CreatureEventAI_Event temp;
            temp.event_id = EventAI_Type(fields[0].GetUInt32());
            uint32 i = temp.event_id;

            temp.creature_id = fields[1].GetUInt32();
            uint32 creature_id = temp.creature_id;

            temp.condition_id = fields[2].GetUInt32();

            uint32 e_type = fields[3].GetUInt32();
            //Report any errors in event
            if (e_type >= EVENT_T_END)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Event %u with wrong type (%u), skipping.", i, e_type);
                continue;
            }
            temp.event_type = EventAI_Type(e_type);

            temp.event_inverse_phase_mask = fields[4].GetUInt32();
            temp.event_chance = fields[5].GetUInt8();
            // the column is an int(10) unsigned; read it whole, so a bit no flag owns is named instead of dropped silently
            uint32 const flags = fields[6].GetUInt32();
            if (flags & ~uint32(EFLAG_ALL))
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Event %u (creature %u) has event_flags %u with bits no flag owns (0x%X), ignored.", i, creature_id, flags, flags & ~uint32(EFLAG_ALL));
            temp.event_flags  = flags & EFLAG_ALL;
            temp.raw.param1 = fields[7].GetUInt32();
            temp.raw.param2 = fields[8].GetUInt32();
            temp.raw.param3 = fields[9].GetUInt32();
            temp.raw.param4 = fields[10].GetUInt32();

            //Creature does not exist in database
            if (!sObjectMgr.GetCreatureTemplate(temp.creature_id))
            {
                if (!sObjectMgr.IsExistingCreatureId(temp.creature_id))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Event %u has script for non-existing creature entry (%u), skipping.", i, temp.creature_id);
                continue;
            }

            //No chance of this event occuring
            if (temp.event_chance == 0)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Event %u has 0 percent chance. Event will never trigger!", i);
            //Chance above 100, force it to be 100
            else if (temp.event_chance > 100)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event %u with more than 100 percent chance. Adjusting to 100 percent.", temp.creature_id, i);
                temp.event_chance = 100;
            }

            if (temp.condition_id)
            {
                ConditionEntry const* condition = sConditionStorage.LookupEntry<ConditionEntry>(temp.condition_id);
                if (!condition)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "CreatureEventAI: Creature %u has condition_id %u that does not exist in `conditions`, ignoring", temp.creature_id, temp.condition_id);
                    temp.condition_id = 0;
                }
            }          

            // the spaced queue and the precise timers
            if (temp.event_flags & (EFLAG_SPACED | EFLAG_SPACED_QUEUE2 | EFLAG_PRECISE))
            {
                if ((temp.event_flags & EFLAG_SPACED_QUEUE2) && !(temp.event_flags & EFLAG_SPACED))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_SPACED_QUEUE2 (0x40) without EFLAG_SPACED (0x20) in event %u, skipped.", temp.creature_id, i);
                    continue;
                }
                if ((temp.event_flags & EFLAG_SPACED) && (temp.event_flags & EFLAG_PRECISE))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has both EFLAG_SPACED (0x20) and EFLAG_PRECISE (0x80) in event %u -- a precise timer is not queued, skipped.", temp.creature_id, i);
                    continue;
                }
                bool const timer = temp.event_type == EVENT_T_TIMER_IN_COMBAT;
                // precise is for types 0, 1 (timer out of combat), 27 (missing aura) and 38 (timer while alive)
                bool const preciseType = timer || temp.event_type == EVENT_T_TIMER_OOC || temp.event_type == EVENT_T_MISSING_AURA || temp.event_type == EVENT_T_TIMER_ALIVE;
                if ((temp.event_flags & EFLAG_PRECISE) ? !preciseType : (!timer && temp.event_type != EVENT_T_SCRIPT && temp.event_type != EVENT_T_AGGRO))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_SPACED or EFLAG_PRECISE on event type %u in event %u -- spaced is for types 0 (timer in combat), 4 (aggro) and 31 (script), precise for types 0, 1 (timer out of combat), 27 (missing aura) and 38 (timer while alive), skipped.", temp.creature_id, temp.event_type, i);
                    continue;
                }
            }

            // the any-victim flag means something on a kill event only. The bit is cleared and the row kept
            if ((temp.event_flags & EFLAG_KILL_ANY_VICTIM) && temp.event_type != EVENT_T_KILL)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_KILL_ANY_VICTIM (0x100) on event type %u in event %u -- it is for type 5 (kill) only. Removing EFLAG_KILL_ANY_VICTIM.", temp.creature_id, temp.event_type, i);
                temp.event_flags &= ~EFLAG_KILL_ANY_VICTIM;
            }

            // whole seconds is for the timer types, whose drawn params are all whole seconds; else the bit is cleared and the row kept
            if (temp.event_flags & EFLAG_WHOLE_SECONDS)
            {
                bool const timerType = temp.event_type == EVENT_T_TIMER_IN_COMBAT || temp.event_type == EVENT_T_TIMER_OOC || temp.event_type == EVENT_T_TIMER_ALIVE;
                bool const chain = timerType && CreatureEventAI::IsChainTimer(temp);    // param3 is the id of the event it follows, not a time
                if (!timerType)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_WHOLE_SECONDS (0x200) on event type %u in event %u -- it is for types 0, 1 and 38 (the timers). Removing EFLAG_WHOLE_SECONDS.", temp.creature_id, temp.event_type, i);
                    temp.event_flags &= ~EFLAG_WHOLE_SECONDS;
                }
                // only a drawn pair (min < max) is asked for whole seconds: a fixed time (min == max) is taken as it is
                else if ((temp.timer.initialMin < temp.timer.initialMax && (temp.timer.initialMin % IN_MILLISECONDS || temp.timer.initialMax % IN_MILLISECONDS))
                    || (!chain && temp.timer.repeatMin < temp.timer.repeatMax && (temp.timer.repeatMin % IN_MILLISECONDS || temp.timer.repeatMax % IN_MILLISECONDS)))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_WHOLE_SECONDS (0x200) in event %u with a time that is not a whole second (params %u, %u, %u, %u). Removing EFLAG_WHOLE_SECONDS.", temp.creature_id, i, temp.timer.initialMin, temp.timer.initialMax, temp.timer.repeatMin, temp.timer.repeatMax);
                    temp.event_flags &= ~EFLAG_WHOLE_SECONDS;
                }
            }

            // EFLAG_EVADE_EACH is for the evade event, EFLAG_TIMER_OOC_HOLD for a precise out of combat timer; else the bit is cleared and the row kept
            if ((temp.event_flags & EFLAG_EVADE_EACH) && temp.event_type != EVENT_T_EVADE)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_EVADE_EACH on event type %u. Removing flag for event %u.", temp.creature_id, temp.event_type, i);
                temp.event_flags &= ~EFLAG_EVADE_EACH;
            }
            if ((temp.event_flags & EFLAG_TIMER_COMBAT_KEEP) && (temp.event_type != EVENT_T_TIMER_IN_COMBAT || (temp.event_flags & EFLAG_SPACED)))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_TIMER_COMBAT_KEEP (0x1000) on event type %u or with EFLAG_SPACED in event %u -- it is for a type 0 timer that is not spaced. Removing EFLAG_TIMER_COMBAT_KEEP.", temp.creature_id, temp.event_type, i);
                temp.event_flags &= ~EFLAG_TIMER_COMBAT_KEEP;
            }
            if ((temp.event_flags & EFLAG_EVADE_IDLE) && (temp.event_flags & EFLAG_EVADE_EACH))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_EVADE_IDLE (0x2000) with EFLAG_EVADE_EACH (0x400) in event %u -- the idle evade runs at every update and the row would run at every one. Removing EFLAG_EVADE_IDLE.", temp.creature_id, i);
                temp.event_flags &= ~EFLAG_EVADE_IDLE;
            }
            if ((temp.event_flags & EFLAG_EVADE_IDLE) && temp.event_type != EVENT_T_EVADE)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_EVADE_IDLE (0x2000) on event type %u in event %u -- it is for type 7 (evade) only. Removing EFLAG_EVADE_IDLE.", temp.creature_id, temp.event_type, i);
                temp.event_flags &= ~EFLAG_EVADE_IDLE;
            }
            if ((temp.event_flags & EFLAG_TIMER_COUNT_COND) && (!temp.condition_id || temp.event_type != EVENT_T_TIMER_IN_COMBAT))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_TIMER_COUNT_COND (0x4000) in event %u without a condition_id or on event type %u -- it is for the timer in combat (type 0). Removing EFLAG_TIMER_COUNT_COND.", temp.creature_id, i, temp.event_type);
                temp.event_flags &= ~EFLAG_TIMER_COUNT_COND;
            }
            if ((temp.event_flags & EFLAG_TIMER_OOC_HOLD) && (temp.event_type != EVENT_T_TIMER_OOC || !(temp.event_flags & EFLAG_PRECISE)))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_TIMER_OOC_HOLD without EVENT_T_TIMER_OOC and EFLAG_PRECISE. Removing flag for event %u.", temp.creature_id, i);
                temp.event_flags &= ~EFLAG_TIMER_OOC_HOLD;
            }
            if ((temp.event_flags & EFLAG_RETRY_KEEP_WAIT) && (!(temp.event_flags & EFLAG_PRECISE) || !(temp.event_flags & EFLAG_CHECK_RESULT)))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_RETRY_KEEP_WAIT (0x8000) in event %u without EFLAG_PRECISE (0x80) and EFLAG_CHECK_RESULT (0x8). Removing EFLAG_RETRY_KEEP_WAIT.", temp.creature_id, i);
                temp.event_flags &= ~EFLAG_RETRY_KEEP_WAIT;
            }
            if ((temp.event_flags & EFLAG_ONE_ACTION_PER_UPDATE) && !(temp.event_flags & EFLAG_PRECISE))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EFLAG_ONE_ACTION_PER_UPDATE (0x10000) in event %u without EFLAG_PRECISE (0x80). Removing EFLAG_ONE_ACTION_PER_UPDATE.", temp.creature_id, i);
                temp.event_flags &= ~EFLAG_ONE_ACTION_PER_UPDATE;
            }

            //Individual event checks
            switch (temp.event_type)
            {
                case EVENT_T_TIMER_IN_COMBAT:
                case EVENT_T_TIMER_OOC:
                    if (temp.timer.initialMax < temp.timer.initialMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using timed event(%u) with param2 < param1 (InitialMax < InitialMin). Event will never repeat.", temp.creature_id, i);
                    // a one-shot spaced or precise timer keeps the id of the event it follows in param3, checked after the load
                    if (CreatureEventAI::IsChainTimer(temp))
                    {
                        if (temp.timer.repeatMax)
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using chained timer event(%u) with param4 (RepeatMax) set. A chained timer has no repeat; param4 is ignored.", temp.creature_id, i);
                    }
                    else if (temp.timer.repeatMax < temp.timer.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_TIMER_ALIVE:
                    // created disarmed (SET_EVENT_TIMER arms it), so no initial time; it counts without a state gate
                    if (!(temp.event_flags & EFLAG_PRECISE))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has EVENT_T_TIMER_ALIVE (38) without EFLAG_PRECISE (0x80) in event %u, skipping.", temp.creature_id, i);
                        continue;
                    }
                    if (temp.timer.initialMin || temp.timer.initialMax)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has EVENT_T_TIMER_ALIVE (38) with param1 or param2 set in event %u (it starts disarmed), skipping.", temp.creature_id, i);
                        continue;
                    }
                    if (temp.timer.repeatMin > temp.timer.repeatMax || ((temp.event_flags & EFLAG_REPEATABLE) && !temp.timer.repeatMax))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has EVENT_T_TIMER_ALIVE (38) with a wrong repeat time (param3, param4) in event %u, skipping.", temp.creature_id, i);
                        continue;
                    }
                    break;
                case EVENT_T_HP:
                case EVENT_T_MANA:
                case EVENT_T_TARGET_HP:
                case EVENT_T_TARGET_MANA:
                    if (temp.percent_range.percentMax > 100)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using percentage event(%u) with param2 (MinPercent) > 100. Event will never trigger! ", temp.creature_id, i);

                    if (temp.percent_range.percentMax <= temp.percent_range.percentMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using percentage event(%u) with param1 <= param2 (MaxPercent <= MinPercent). Event will never trigger! ", temp.creature_id, i);

                    if ((temp.event_flags & EFLAG_REPEATABLE) && !temp.percent_range.repeatMin && !temp.percent_range.repeatMax)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has param3 and param4=0 (RepeatMin/RepeatMax) but cannot be repeatable without timers. Removing EFLAG_REPEATABLE for event %u.", temp.creature_id, i);
                        temp.event_flags &= ~EFLAG_REPEATABLE;
                    }
                    break;
                case EVENT_T_DAMAGE_TAKEN:
                    if (temp.damage_taken.percent > 100)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has health percent %u > 100 (param1) in event %u.", temp.creature_id, temp.damage_taken.percent, i);
                        continue;
                    }
                    // param2: the mode (low byte), the options 0x100-0x800, the minimum hit (high 16 bits); the bits 0x1000-0xFFFF are not used
                    if ((temp.damage_taken.mode & DAMAGE_TAKEN_MODE_BITS) >= DAMAGE_TAKEN_MODE_MAX || (temp.damage_taken.mode & 0xFFFF & ~(DAMAGE_TAKEN_MODE_BITS | DAMAGE_TAKEN_OPTION_MASK)))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has unknown damage taken mode (param2 = %u) in event %u.", temp.creature_id, temp.damage_taken.mode, i);
                        continue;
                    }
                    if ((temp.damage_taken.mode & DAMAGE_TAKEN_CUT_ON_ABORT) &&
                        (!(temp.event_flags & EFLAG_CHECK_RESULT) || !(temp.damage_taken.mode & DAMAGE_TAKEN_MODE_BITS)))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has DAMAGE_TAKEN_CUT_ON_ABORT (param2 = %u) in event %u without EFLAG_CHECK_RESULT or with mode REACT: the bit is removed.", temp.creature_id, temp.damage_taken.mode, i);
                        temp.damage_taken.mode &= ~uint32(DAMAGE_TAKEN_CUT_ON_ABORT);
                    }
                    if ((temp.damage_taken.mode & DAMAGE_TAKEN_STRICT) && !temp.damage_taken.percent)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has DAMAGE_TAKEN_STRICT (param2 = %u) in event %u with percent 0 (it could never fire): the bit is removed.", temp.creature_id, temp.damage_taken.mode, i);
                        temp.damage_taken.mode &= ~uint32(DAMAGE_TAKEN_STRICT);
                    }
                    if (temp.damage_taken.repeatMax < temp.damage_taken.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_SPELL_HIT_TARGET:
                    if (temp.spell_hit_target.spellId && !sSpellMgr.GetSpellEntry(temp.spell_hit_target.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has nonexistent SpellID(%u) defined in event %u.", temp.creature_id, temp.spell_hit_target.spellId, i);
                        continue;
                    }
                    if (temp.spell_hit_target.filter >= SPELL_HIT_TARGET_FILTER_MAX)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has unknown filter (param2 = %u) of the unit hit in event %u.", temp.creature_id, temp.spell_hit_target.filter, i);
                        continue;
                    }
                    if (temp.spell_hit_target.repeatMax < temp.spell_hit_target.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_HIT_BY_SPELL:
                    if (temp.hit_by_spell.spellId)
                    {
                        SpellEntry const* pSpell = sSpellMgr.GetSpellEntry(temp.hit_by_spell.spellId);
                        if (!pSpell)
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has nonexistent SpellID(%u) defined in event %u.", temp.creature_id, temp.hit_by_spell.spellId, i);
                            continue;
                        }

                        if ((temp.hit_by_spell.schoolMask & GetSchoolMask(pSpell->School)) != GetSchoolMask(pSpell->School))
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has param1(spellId %u) but param2 is not -1 and not equal to spell's school mask. Event %u can never trigger.", temp.creature_id, temp.hit_by_spell.schoolMask, i);
                    }

                    if (!temp.hit_by_spell.schoolMask)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using invalid SpellSchoolMask(%u) defined in event %u.", temp.creature_id, temp.hit_by_spell.schoolMask, i);

                    if (temp.hit_by_spell.repeatMax < temp.hit_by_spell.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_RANGE:
                    if (temp.range.maxDist < temp.range.minDist)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with param2 < param1 (MaxDist < MinDist). Event will never repeat.", temp.creature_id, i);
                    if (temp.range.repeatMax < temp.range.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_OOC_LOS:
                    if (temp.ooc_los.reaction & ~(uint32(ULR_REACTION_MASK) | uint32(ULF_ALL)))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has param1 %u with bits outside the reaction (0xFF) and the flags 0x100 no LoS, 0x200 skip feign death / unattackable, 0x400 players only, 0x800 the unit's owner player, defined in event %u.", temp.creature_id, temp.ooc_los.reaction, i);
                        continue;
                    }
                    if ((temp.ooc_los.reaction & ULR_REACTION_MASK) > ULR_NON_HOSTILE)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using invalid reaction (%u) defined in event %u.", temp.creature_id, temp.ooc_los.reaction & ULR_REACTION_MASK, i);
                    if (temp.ooc_los.repeatMax < temp.ooc_los.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_SPAWNED:
                    // param1 0 = creation and respawn, 1 = creation only, 2 = respawn only
                    if (temp.raw.param1 > 2)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has invalid mode (%u) in param1 of EVENT_T_SPAWNED, event %u (0 both, 1 creation only, 2 respawn only).", temp.creature_id, temp.raw.param1, i);
                        continue;
                    }
                    break;
                case EVENT_T_FRIENDLY_HP:
                    if (temp.friendly_hp.repeatMax < temp.friendly_hp.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_FRIENDLY_IS_CC:
                    if (temp.friendly_is_cc.repeatMax < temp.friendly_is_cc.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_FRIENDLY_MISSING_BUFF:
                {
                    SpellEntry const* pSpell = sSpellMgr.GetSpellEntry(temp.friendly_buff.spellId);
                    if (!pSpell)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has nonexistent SpellID(%u) defined in event %u.", temp.creature_id, temp.friendly_buff.spellId, i);
                        continue;
                    }
                    if (temp.friendly_buff.radius <= 0)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has wrong radius (%u) for EVENT_T_FRIENDLY_MISSING_BUFF defined in event %u.", temp.creature_id, temp.friendly_buff.radius, i);
                        continue;
                    }
                    if (temp.friendly_buff.repeatMax < temp.friendly_buff.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_KILL:
                    if (temp.kill.repeatMax < temp.kill.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with param2 < param1 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    // PlayerOnly (param3) still restricts a flagged event to players
                    if ((temp.event_flags & EFLAG_KILL_ANY_VICTIM) && temp.kill.playerOnly)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has EFLAG_KILL_ANY_VICTIM (0x100) and param3 PlayerOnly in event(%u): PlayerOnly wins, the flag does nothing.", temp.creature_id, i);
                    break;
                case EVENT_T_TARGET_CASTING:
                    if (temp.target_casting.repeatMax < temp.target_casting.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with param2 < param1 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_SUMMONED_UNIT:
                case EVENT_T_SUMMONED_JUST_DIED:
                case EVENT_T_SUMMONED_JUST_DESPAWN:
                    if (!sObjectMgr.GetCreatureTemplate(temp.summoned.creatureId))
                    {
                        if (!sObjectMgr.IsExistingCreatureId(temp.group_member_died.creatureId))
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with nonexistent creature template id (%u) in param1, skipped.", temp.creature_id, i, temp.summoned.creatureId);
                        continue;
                    }
                    if (temp.summoned.repeatMax < temp.summoned.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with param2 < param1 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_QUEST_ACCEPT:
                case EVENT_T_QUEST_COMPLETE:
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using not implemented event (%u) in event %u.", temp.creature_id, temp.event_id, i);
                    continue;
                case EVENT_T_AGGRO:
                case EVENT_T_DEATH:
                case EVENT_T_EVADE:
                case EVENT_T_LEAVE_COMBAT:
                case EVENT_T_REACHED_HOME:
                {
                    if (temp.event_flags & EFLAG_REPEATABLE)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has EFLAG_REPEATABLE set. Event can never be repeatable. Removing flag for event %u.", temp.creature_id, i);
                        temp.event_flags &= ~EFLAG_REPEATABLE;
                    }

                    break;
                }

                case EVENT_T_RECEIVE_EMOTE:
                {
                    if (!sEmotesTextStore.LookupEntry(temp.receive_emote.emoteId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using event %u: param1 (EmoteTextId: %u) are not valid.", temp.creature_id, i, temp.receive_emote.emoteId);
                        continue;
                    }

                    if (!(temp.event_flags & EFLAG_REPEATABLE))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using event %u: EFLAG_REPEATABLE not set. Event must always be repeatable. Flag applied.", temp.creature_id, i);
                        temp.event_flags |= EFLAG_REPEATABLE;
                    }

                    break;
                }

                case EVENT_T_AURA:
                case EVENT_T_TARGET_AURA:
                case EVENT_T_MISSING_AURA:
                case EVENT_T_TARGET_MISSING_AURA:
                {
                    SpellEntry const* pSpell = sSpellMgr.GetSpellEntry(temp.buffed.spellId);
                    if (!pSpell)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has nonexistent SpellID(%u) defined in event %u.", temp.creature_id, temp.buffed.spellId, i);
                        continue;
                    }
                    if (temp.buffed.amount < 1)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has wrong spell stack size (%u) defined in event %u.", temp.creature_id, temp.buffed.amount, i);
                        continue;
                    }
                    if (temp.buffed.repeatMax < temp.buffed.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_MOVEMENT_INFORM:
                {
                    if ((temp.move_inform.motionType > DISTANCING_MOTION_TYPE))
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using an invalid motion type. Event %u will never trigger! ", temp.creature_id, i);
                    if (temp.move_inform.repeatMax < temp.move_inform.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_SCRIPT:
                    break;
                case EVENT_T_GROUP_MEMBER_DIED:
                {
                    if (temp.group_member_died.creatureId)
                    {
                        if (!sObjectMgr.GetCreatureTemplate(temp.group_member_died.creatureId))
                        {
                            if (!sObjectMgr.IsExistingCreatureId(temp.group_member_died.creatureId))
                                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using event(%u) with nonexistent creature template id (%u) in param1, skipped.", temp.creature_id, i, temp.group_member_died.creatureId);
                            continue;
                        }
                    } 
                 break;
                }
                case EVENT_T_VICTIM_ROOTED:
                {
                    if (temp.victim_rooted.repeatMax < temp.victim_rooted.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param2 < param1 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_HIT_BY_AURA:
                {
                    if (temp.hit_by_aura.auraType && (temp.hit_by_aura.auraType >= TOTAL_AURAS))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has nonexistent AuraType(%u) defined in event %u.", temp.creature_id, temp.hit_by_aura.auraType, i);
                        continue;
                    }
                    if (temp.hit_by_aura.repeatMax < temp.hit_by_aura.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_STEALTH_ALERT:
                {
                    if (temp.stealth_alert.repeatMax < temp.stealth_alert.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param2 < param1 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                }
                case EVENT_T_DAMAGE_DEALT:
                    if ((temp.damage_dealt.filter & ~uint32(DAMAGE_DEALT_OPTION_MASK | DAMAGE_DEALT_FILTER_MASK)) ||
                        (temp.damage_dealt.filter & DAMAGE_DEALT_FILTER_MASK) >= SPELL_HIT_TARGET_FILTER_MAX)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u has unknown filter or option (param1 = %u) of the victim in event %u.", temp.creature_id, temp.damage_dealt.filter, i);
                        continue;
                    }
                    if (temp.damage_dealt.repeatMax < temp.damage_dealt.repeatMin)
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI:  Creature %u is using repeatable event(%u) with param4 < param3 (RepeatMax < RepeatMin). Event will never repeat.", temp.creature_id, i);
                    break;
                case EVENT_T_ATTACK_REQUEST:
                {
                    if (temp.raw.param1 || temp.raw.param2 || temp.raw.param3 || temp.raw.param4)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EVENT_T_ATTACK_REQUEST (39) with parameters (%u, %u, %u, %u) in event %u -- it takes none, skipped.", temp.creature_id, temp.raw.param1, temp.raw.param2, temp.raw.param3, temp.raw.param4, i);
                        continue;
                    }
                    break;
                }
                case EVENT_T_ATTACK_FILTER:
                {
                    if (temp.raw.param1 > 1 || temp.raw.param2 > 1 || temp.raw.param3 || temp.raw.param4)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EVENT_T_ATTACK_FILTER (40) with parameters (%u, %u, %u, %u) in event %u -- param1 is 0 (any unit) or 1 (players only), param2 is 0 (a refused unit comes off the threat list) or 1 (it stays on it), params 3 and 4 are 0, skipped.", temp.creature_id, temp.raw.param1, temp.raw.param2, temp.raw.param3, temp.raw.param4, i);
                        continue;
                    }
                    if (!temp.condition_id)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EVENT_T_ATTACK_FILTER (40) without a condition_id (or with one that is not in `conditions`) in event %u, skipped.", temp.creature_id, i);
                        continue;
                    }
                    // any unit (param1 0) is the condition's target: a condition that needs a player, a creature or a game object logs 'used with bad parameters' for every unit of the wrong kind
                    char const* why = nullptr;
                    if (temp.raw.param1 == 0 && !ConditionEntry::CanBeUsedWithUnitCandidate(temp.condition_id, &why))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EVENT_T_ATTACK_FILTER (40) with param1 0 (any unit) in event %u, but its condition %u %s -- use param1 1 (players only) for a condition that needs a player, skipped.", temp.creature_id, i, temp.condition_id, why ? why : "refuses some units");
                        continue;
                    }
                    if (temp.event_chance != 100 || fields[11].GetUInt32() || fields[12].GetUInt32() || fields[13].GetUInt32())
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u has EVENT_T_ATTACK_FILTER (40) with a chance other than 100 or with an action script in event %u -- the row only filters, skipped.", temp.creature_id, i);
                        continue;
                    }
                    break;
                }
                default:
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u using not checked at load event (%u) in event %u. Need check code update?", temp.creature_id, temp.event_id, i);
                    break;
            }

            for (uint32 j = 0; j < MAX_ACTIONS; j++)
            {
                uint32 action_script = fields[11 + j].GetUInt32();
                temp.action[j] = nullptr;

                if (action_script)
                {
                    const auto& scriptIter = sCreatureAIScripts.find(action_script);

                    if (scriptIter != sCreatureAIScripts.end())
                    {
                        temp.action[j] = &scriptIter->second;
                    }
                    else
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Event %u has a non-existent script = %u in action%u_script.", i, action_script, j+1);
                        continue;
                    }
                }
            }

            //Add to list
            m_CreatureEventAI_Event_Map[creature_id].push_back(temp);
            ++Count;
        }
        while (result->NextRow());

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u CreatureEventAI events.", Count);

        // a chained timer (non-repeatable spaced or precise, event_param3 = the event it follows) follows an event of its own creature
        for (auto& entry : m_CreatureEventAI_Event_Map)
        {
            CreatureEventAI_Event_Vec& events = entry.second;
            for (auto itr = events.begin(); itr != events.end();)
            {
                bool bad = false;
                if (CreatureEventAI::IsChainTimer(*itr))
                {
                    bool found = false;
                    for (auto const& other : events)
                        if (other.event_id == itr->timer.repeatMin && &other != &*itr)
                            found = true;
                    if (!found)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "CreatureEventAI: Creature %u event %u is a chained timer after event %u (param3), but that is no event of this creature, skipped.", itr->creature_id, itr->event_id, itr->timer.repeatMin);
                        bad = true;
                    }
                }
                if (bad)
                    itr = events.erase(itr);
                else
                    ++itr;
            }
        }
    }
    else
    {
        BarGoLink bar(1);
        bar.step();
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 CreatureEventAI events. DB table `creature_ai_events` is empty.");
    }
}
