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

#ifndef MANGOS_CREATURE_EAI_H
#define MANGOS_CREATURE_EAI_H

#include "Common.h"
#include "BasicAI.h"
#include "ScriptMgr.h"

class Unit;
class Creature;
class Player;
class WorldObject;

#define EVENT_UPDATE_TIME               500
#define MAX_ACTIONS                     3
#define MAX_PHASE                       32

enum EventAI_Type
{
    EVENT_T_TIMER_IN_COMBAT         = 0,                    // InitialMin, InitialMax, RepeatMin, RepeatMax
    EVENT_T_TIMER_OOC               = 1,                    // InitialMin, InitialMax, RepeatMin, RepeatMax
    EVENT_T_HP                      = 2,                    // HPMax%, HPMin%, RepeatMin, RepeatMax
    EVENT_T_MANA                    = 3,                    // ManaMax%,ManaMin% RepeatMin, RepeatMax
    EVENT_T_AGGRO                   = 4,                    // NONE
    EVENT_T_KILL                    = 5,                    // RepeatMin, RepeatMax, PlayerOnly
    EVENT_T_DEATH                   = 6,                    // NONE. Enabled again by a pull and by a respawn
    EVENT_T_EVADE                   = 7,                    // NONE
    EVENT_T_HIT_BY_SPELL            = 8,                    // SpellID, School, RepeatMin, RepeatMax
    EVENT_T_RANGE                   = 9,                    // MinDist, MaxDist, RepeatMin, RepeatMax
    EVENT_T_OOC_LOS                 = 10,                   // Reaction, MaxRnage, RepeatMin, RepeatMax
    EVENT_T_SPAWNED                 = 11,                   // Mode (0 = at creation and at a respawn, 1 = at creation only, 2 = at a respawn only)
    EVENT_T_TARGET_HP               = 12,                   // HPMax%, HPMin%, RepeatMin, RepeatMax
    EVENT_T_TARGET_CASTING          = 13,                   // RepeatMin, RepeatMax
    EVENT_T_FRIENDLY_HP             = 14,                   // HPDeficit, Radius, RepeatMin, RepeatMax
    EVENT_T_FRIENDLY_IS_CC          = 15,                   // DispelType, Radius, RepeatMin, RepeatMax
    EVENT_T_FRIENDLY_MISSING_BUFF   = 16,                   // SpellId, Radius, RepeatMin, RepeatMax
    EVENT_T_SUMMONED_UNIT           = 17,                   // CreatureId, RepeatMin, RepeatMax
    EVENT_T_TARGET_MANA             = 18,                   // ManaMax%, ManaMin%, RepeatMin, RepeatMax
    EVENT_T_QUEST_ACCEPT            = 19,                   // QuestID
    EVENT_T_QUEST_COMPLETE          = 20,                   //
    EVENT_T_REACHED_HOME            = 21,                   // NONE
    EVENT_T_RECEIVE_EMOTE           = 22,                   // EmoteId, Condition, CondValue1, CondValue2
    EVENT_T_AURA                    = 23,                   // Param1 = SpellID, Param2 = Number of time stacked, Param3/4 Repeat Min/Max
    EVENT_T_TARGET_AURA             = 24,                   // Param1 = SpellID, Param2 = Number of time stacked, Param3/4 Repeat Min/Max
    EVENT_T_SUMMONED_JUST_DIED      = 25,                   // CreatureId, RepeatMin, RepeatMax
    EVENT_T_SUMMONED_JUST_DESPAWN   = 26,                   // CreatureId, RepeatMin, RepeatMax
    EVENT_T_MISSING_AURA            = 27,                   // Param1 = SpellID, Param2 = Number of time stacked expected, Param3/4 Repeat Min/Max
    EVENT_T_TARGET_MISSING_AURA     = 28,                   // Param1 = SpellID, Param2 = Number of time stacked expected, Param3/4 Repeat Min/Max
    EVENT_T_MOVEMENT_INFORM         = 29,                   // Param1 = motion type, Param2 = point ID, RepeatMin, RepeatMax
    EVENT_T_LEAVE_COMBAT            = 30,                   // NONE
    EVENT_T_SCRIPT                  = 31,                   // Param1 = EventID, Param2 = Data
    EVENT_T_GROUP_MEMBER_DIED       = 32,                   // Param1 = CreatureId, Param2 = IsLeader
    EVENT_T_VICTIM_ROOTED           = 33,                   // RepeatMin, RepeatMax
    EVENT_T_HIT_BY_AURA             = 34,                   // AuraType, Unused, RepeatMin, RepeatMax
    EVENT_T_STEALTH_ALERT           = 35,                   // RepeatMin, RepeatMax
    EVENT_T_SPELL_HIT_TARGET        = 36,                   // SpellID (0 any), eSpellHitTargetFilter, RepeatMin, RepeatMax
    EVENT_T_DAMAGE_TAKEN            = 37,                   // HealthPct (0 the killing blow, 100 every hit), eDamageTakenMode | options | (minimum hit << 16), RepeatMin, RepeatMax. The high 16 bits of param2 are a minimum hit: a smaller hit does not match the rule (0 = no minimum); DAMAGE_TAKEN_RECORD also refuses a hit smaller than the largest one this rule has fired on
    EVENT_T_TIMER_ALIVE             = 38,                   // 0, 0, RepeatMin, RepeatMax. Created disarmed, armed by SET_EVENT_TIMER; counts while alive, in combat or out, evading too (EFLAG_PRECISE required, so on every update)
    EVENT_T_ATTACK_REQUEST          = 39,                   // 0, 0, 0, 0. A REACT_PASSIVE creature with such a row that is asked to attack (AttackStart): a unit beyond GetAttackDistance(who) only gives threat; a unit within it fires the row (the unit is the invoker), then the attack goes on
    EVENT_T_ATTACK_FILTER           = 40,                   // Param1 = 0 any unit, 1 players only; param2 = 0 a refused unit comes off the threat list, 1 it stays on it. condition_id required (the creature is its source, the unit its target), no script, chance 100. Never fires: AttackStart (CreatureEventAI and PetEventAI) and the dungeon branch of MoveInLineOfSight refuse a unit the condition fails for
    EVENT_T_DAMAGE_DEALT            = 41,                   // eSpellHitTargetFilter | eDamageDealtFlags (the victim), minimum damage (0 = any hit above 0), RepeatMin, RepeatMax. Any damage the creature itself deals, after armor, resists and absorbs; the victim is the invoker. The damage is never changed

    EVENT_T_END,
};

// Which unit an EVENT_T_SPELL_HIT_TARGET answers: the unit its own spell hit.
enum eSpellHitTargetFilter
{
    SPELL_HIT_TARGET_ANY              = 0,
    SPELL_HIT_TARGET_PLAYER           = 1,                  // a player
    SPELL_HIT_TARGET_PLAYER_OR_THEIRS = 2,                  // a player, or a unit a player owns or charms
    SPELL_HIT_TARGET_NOT_SELF         = 3,                  // any unit but the caster itself
    SPELL_HIT_TARGET_FILTER_MAX
};

// EVENT_T_DAMAGE_DEALT param1: the victim filter (eSpellHitTargetFilter) in the low byte, the option above it.
enum eDamageDealtFlags
{
    DAMAGE_DEALT_FILTER_MASK    = 0xFF,
    DAMAGE_DEALT_ON_ZERO        = 0x100,                    // the rule also fires on a hit of 0 (a miss, a dodge, a parry, a full absorb or resist); the minimum damage is not tested then
    DAMAGE_DEALT_OPTION_MASK    = DAMAGE_DEALT_ON_ZERO
};

// What an EVENT_T_DAMAGE_TAKEN does to the hit once its rule has fired. It fires when a hit would leave the creature
// at or below its percent of health, before the hit is dealt; the attacker is the rule's invoker.
enum eDamageTakenMode
{
    DAMAGE_TAKEN_REACT      = 0,                            // the hit lands as it is
    DAMAGE_TAKEN_CLAMP      = 1,                            // the hit stops at the percent (0: at 1 health)
    DAMAGE_TAKEN_ABSORB     = 2,                            // the hit is absorbed whole
    DAMAGE_TAKEN_MODE_MAX,
    DAMAGE_TAKEN_MODE_BITS  = 0xFF,                         // the low byte of param2 is the mode above; the options are 0x100-0x800, the minimum hit is the high 16 bits
    DAMAGE_TAKEN_COUNT_SELF = 0x100,                        // the creature's own damage counts too
    DAMAGE_TAKEN_CUT_ON_ABORT = 0x200,                      // with EFLAG_CHECK_RESULT and mode CLAMP or ABSORB: when the action aborts, the hit is still cut as the mode says
                                                            // (the event is armed again by the abort, so the next hit is cut again until the action runs)
    DAMAGE_TAKEN_STRICT     = 0x400,                        // percent > 0 only: the event fires when the health left is strictly below percent, not at or below it
    DAMAGE_TAKEN_RECORD     = 0x800,                        // the rule also does not match a hit smaller than the largest hit it has fired on so far (CreatureEventAIHolder::BiggestHit; a hit equal to it matches). The record moves only when the rule fires, and goes back to 0 in CreatureEventAI::Reset
    DAMAGE_TAKEN_OPTION_MASK = DAMAGE_TAKEN_COUNT_SELF | DAMAGE_TAKEN_CUT_ON_ABORT | DAMAGE_TAKEN_STRICT | DAMAGE_TAKEN_RECORD,
};

enum EventFlags
{
    EFLAG_REPEATABLE            = 0x01,                     //Event repeats
    EFLAG_RANDOM_ACTION         = 0x02,                     //Event only execute one from existed actions instead each action.
    EFLAG_NOT_CASTING           = 0x04,                     //Event will not occur while creature is casting a spell
    EFLAG_CHECK_RESULT          = 0x08,                     //Event will not go on cooldown if script actions fail
    EFLAG_DEBUG_ONLY            = 0x10,                     //Event only occurs in debug build
    EFLAG_SPACED                = 0x20,                     //Event belongs to spaced queue 1: it becomes due when it fires and runs when its queue pops it (one pop per gap, SET_EVENT_SPACING). Types 0, 4 and 31
    EFLAG_SPACED_QUEUE2         = 0x40,                     //With EFLAG_SPACED: queue 2
    EFLAG_PRECISE               = 0x80,                     //Timer event that counts down on every UpdateAI call instead of the EVENT_UPDATE_TIME tick. Types 0, 1, 27 and 38 (38 needs it)
    EFLAG_KILL_ANY_VICTIM       = 0x100,                    //EVENT_T_KILL fires for any victim (a pet, a possessed or charmed creature). Type 5 only
    EFLAG_WHOLE_SECONDS         = 0x200,                    //a random timer draws whole seconds, urand(min / 1000, max / 1000) * 1000. Types 0, 1 and 38; every drawn param a multiple of 1000
    EFLAG_EVADE_EACH            = 0x400,                    //EVENT_T_EVADE runs at every evade, not once per fight (the event is enabled again before each). Type 7 only
    EFLAG_TIMER_OOC_HOLD        = 0x800,                    //a precise EVENT_T_TIMER_OOC does not count down in a fight or an evade, and keeps its wait through a pull and the reset of a reached home. Type 1 only
    EFLAG_TIMER_COMBAT_KEEP     = 0x1000,                   //an EVENT_T_TIMER_IN_COMBAT row keeps its wait through the fights after the first one since the spawn, and counts only with a victim
    EFLAG_EVADE_IDLE            = 0x2000,                   //on an EVENT_T_EVADE row: the evade idles in place (auras and threat go; no walk home, no combat stop, no reset)
    EFLAG_TIMER_COUNT_COND      = 0x4000,                   //a timer counts down only while its condition holds for the victim (no victim: it waits)
    EFLAG_RETRY_KEEP_WAIT       = 0x8000,                   //a precise timer whose action aborts under EFLAG_CHECK_RESULT keeps the wait it had before that update instead of becoming due at once. Needs EFLAG_PRECISE and EFLAG_CHECK_RESULT
    EFLAG_ONE_ACTION_PER_UPDATE = 0x10000,                  //a precise timer whose actions ran ends the creature's event pass for this update: no later precise timer, no 500 ms tick pass, no melee swing and no spell-list update in that update. Needs EFLAG_PRECISE
    // uint32 field
};

#define EFLAG_ALL 0x1FFFF
#define EFLAG_SPACED_OR_PRECISE (EFLAG_SPACED | EFLAG_PRECISE)

enum UnitInLosReaction
{
    ULR_ANY             = 0,
    ULR_HOSTILE         = 1,
    ULR_NON_HOSTILE     = 2,
    ULR_REACTION_MASK   = 0xFF                                  // the low byte of param1 is the reaction above; the bits over it are eUnitInLosFlags
};

// EVENT_T_OOC_LOS param1 bits above the reaction (the AQ40 bosses pull players by their own rule)
enum eUnitInLosFlags
{
    ULF_NO_LOS              = 0x100,                            // the line of sight is not asked, range alone
    ULF_SKIP_UNATTACKABLE   = 0x200,                            // skip a unit with a feign death or mod unattackable aura
    ULF_PLAYERS_ONLY        = 0x400,                            // only a Player: no pet, no NPC
    ULF_OWNER_PLAYER        = 0x800,                            // the unit seen stands for its player (pet, charmed unit); no player or a game master skips it; that player is the invoker
    ULF_ALL                 = ULF_NO_LOS | ULF_SKIP_UNATTACKABLE | ULF_PLAYERS_ONLY | ULF_OWNER_PLAYER
};

struct CreatureEventAI_Event
{
    uint32 event_id;

    uint32 creature_id;

    uint32 condition_id;

    uint32 event_inverse_phase_mask;

    EventAI_Type event_type : 16;
    uint8 event_chance : 8;
    uint32 event_flags;

    union
    {
        // EVENT_T_TIMER_IN_COMBAT                          = 0
        // EVENT_T_TIMER_OOC                                = 1
        struct
        {
            uint32 initialMin;
            uint32 initialMax;
            uint32 repeatMin;
            uint32 repeatMax;
        } timer;
        // EVENT_T_HP                                       = 2
        // EVENT_T_MANA                                     = 3
        // EVENT_T_TARGET_HP                                = 12
        // EVENT_T_TARGET_MANA                              = 18
        struct
        {
            uint32 percentMax;
            uint32 percentMin;
            uint32 repeatMin;
            uint32 repeatMax;
        } percent_range;
        // EVENT_T_KILL                                     = 5
        struct
        {
            uint32 repeatMin;
            uint32 repeatMax;
            uint32 playerOnly;
        } kill;
        // EVENT_T_HIT_BY_SPELL                             = 8
        struct
        {
            uint32 spellId;
            uint32 schoolMask;                              // -1 (==0xffffffff) is ok value for full mask, or must be more limited mask like (0 < 1) = 1 for normal/physical school
            uint32 repeatMin;
            uint32 repeatMax;
        } hit_by_spell;
        // EVENT_T_SPELL_HIT_TARGET                         = 36
        struct
        {
            uint32 spellId;
            uint32 filter;                                  // eSpellHitTargetFilter
            uint32 repeatMin;
            uint32 repeatMax;
        } spell_hit_target;
        // EVENT_T_DAMAGE_TAKEN                             = 37
        struct
        {
            uint32 percent;
            uint32 mode;                                    // eDamageTakenMode in the low byte, the options (DAMAGE_TAKEN_COUNT_SELF ...) above it, the minimum hit in the high 16 bits (0 none)
            uint32 repeatMin;
            uint32 repeatMax;
        } damage_taken;
        // EVENT_T_DAMAGE_DEALT                             = 41
        struct
        {
            uint32 filter;                                  // eSpellHitTargetFilter in the low byte (the unit the damage lands on), DAMAGE_DEALT_ON_ZERO 0x100 above it
            uint32 minDamage;                               // the damage must be at least this (0 = any hit above 0)
            uint32 repeatMin;
            uint32 repeatMax;
        } damage_dealt;
        // EVENT_T_RANGE                                    = 9
        struct
        {
            uint32 minDist;
            uint32 maxDist;
            uint32 repeatMin;
            uint32 repeatMax;
        } range;
        // EVENT_T_OOC_LOS                                  = 10
        struct
        {
            uint32 reaction;
            uint32 maxRange;
            uint32 repeatMin;
            uint32 repeatMax;
        } ooc_los;
        // EVENT_T_TARGET_CASTING                           = 13
        struct
        {
            uint32 repeatMin;
            uint32 repeatMax;
        } target_casting;
        // EVENT_T_FRIENDLY_HP                              = 14
        struct
        {
            uint32 hpDeficit;
            uint32 radius;
            uint32 repeatMin;
            uint32 repeatMax;
        } friendly_hp;
        // EVENT_T_FRIENDLY_IS_CC                           = 15
        struct
        {
            uint32 dispelType;                              // unused ?
            uint32 radius;
            uint32 repeatMin;
            uint32 repeatMax;
        } friendly_is_cc;
        // EVENT_T_FRIENDLY_MISSING_BUFF                    = 16
        struct
        {
            uint32 spellId;
            uint32 radius;
            uint32 repeatMin;
            uint32 repeatMax;
        } friendly_buff;
        // EVENT_T_SUMMONED_UNIT                            = 17
        //EVENT_T_SUMMONED_JUST_DIED                        = 25
        //EVENT_T_SUMMONED_JUST_DESPAWN                     = 26
        struct
        {
            uint32 creatureId;
            uint32 repeatMin;
            uint32 repeatMax;
        } summoned;
        // EVENT_T_QUEST_ACCEPT                             = 19
        // EVENT_T_QUEST_COMPLETE                           = 20
        struct
        {
            uint32 questId;
        } quest;
        // EVENT_T_RECEIVE_EMOTE                            = 22
        struct
        {
            uint32 emoteId;
        } receive_emote;
        // EVENT_T_AURA                                     = 23
        // EVENT_T_TARGET_AURA                              = 24
        // EVENT_T_MISSING_AURA                             = 27
        // EVENT_T_TARGET_MISSING_AURA                      = 28
        struct
        {
            uint32 spellId;
            uint32 amount;
            uint32 repeatMin;
            uint32 repeatMax;
        } buffed;
        // EVENT_T_MOVEMENT_INFORM                          = 29
        struct
        {
            uint32 motionType;
            uint32 pointId;
            uint32 repeatMin;
            uint32 repeatMax;
        } move_inform;
        // EVENT_T_SCRIPT                                   = 31
        struct
        {
            uint32 eventId;
            uint32 data;
        } map_event;
        // EVENT_T_GROUP_MEMBER_DIED                        = 32
        struct
        {
            uint32 creatureId;
            uint32 isLeader;
        } group_member_died;
        // EVENT_T_VICTIM_ROOTED                            = 33
        struct
        {
            uint32 repeatMin;
            uint32 repeatMax;
        } victim_rooted;
        // EVENT_T_HIT_BY_AURA                              = 34
        struct
        {
            uint32 auraType;
            uint32 unused;
            uint32 repeatMin;
            uint32 repeatMax;
        } hit_by_aura;
        // EVENT_T_STEALTH_ALERT                            = 35
        struct
        {
            uint32 repeatMin;
            uint32 repeatMax;
        } stealth_alert;
        // RAW
        struct
        {
            uint32 param1;
            uint32 param2;
            uint32 param3;
            uint32 param4;
        } raw;
    };

    ScriptMap* action[MAX_ACTIONS];
};

//Event_Map
// Layout by compiler. event_type is an enum bit-field and event_chance a uint8 bit-field: MSVC never shares a storage
// unit between bit-fields of different declared types, so it gives event_type 4 bytes and event_chance a unit of its own
// (padded to the 4-byte event_flags), 28 bytes before the union, which then pushes action[] to the next 8-byte boundary:
// 16 + 4 + 4 + 4 + union 16 = 44 -> 48, + 3 pointers = 72. GCC and Clang pack both bit-fields into one 4-byte unit:
// 16 + 4 + 4 + union 16 = 40, + 24 = 64. A module is always built by the compiler that built the core, so the module ABI
// is the same on either; each size is pinned where it was derived from these members.
#if defined(_MSC_VER)
static_assert(sizeof(CreatureEventAI_Event) == 72, "CreatureEventAI_Event is part of the module ABI");
#else
static_assert(sizeof(CreatureEventAI_Event) == 64, "CreatureEventAI_Event is part of the module ABI");
#endif
typedef std::vector<CreatureEventAI_Event> CreatureEventAI_Event_Vec;
typedef std::unordered_map<uint32, CreatureEventAI_Event_Vec > CreatureEventAI_Event_Map;

struct CreatureEventAIHolder
{
    explicit CreatureEventAIHolder(CreatureEventAI_Event p) : Event(p), Time(0), Enabled(true) {}

    CreatureEventAI_Event Event;
    uint32 Time;
    bool Enabled;
    uint32 BiggestHit = 0;                                  // EVENT_T_DAMAGE_TAKEN with DAMAGE_TAKEN_RECORD: the largest hit this rule has fired on; Reset clears it
    // Fired by a hit since the last update: the hit that opens a fight comes before EnterCombat, which would otherwise
    // enable the rule again and zero its time.
    bool FiredByHit = false;
    bool Armed = true;                                      // false: a chained timer that waits for the event it follows to run its action
    bool Due = false;                                       // waiting in a spaced queue
    ObjectGuid RetryInvoker;                                // the invoker of a spaced event of a non-timer type while its retry runs
    bool RetryPending = false;                              // a spaced event of a non-timer type counts down a retry in Time (0 = due next update)
    bool TraceHeld = false;                                 // the held / released line of an EFLAG_TIMER_COUNT_COND timer is written on the change only
    uint32 AbortRetryMs = 0;                                // SET_EVENT_SPACING dataint3/dataint4: this event's own retry after an aborted pop, in place of the queue's abortRetry (0 = the queue's)

    // helper
    bool UpdateRepeatTimer(Creature* creature, uint32 repeatMin, uint32 repeatMax);
};

class CreatureEventAI : public BasicAI
{
    public:
        explicit CreatureEventAI(Creature* c);
        ~CreatureEventAI()
        {
            m_CreatureEventAIList.clear();
        }

        void GetAIInformation(ChatHandler& reader) override;

        // held by a charmer while the AI stayed (SetUseAiAtControl, so SwitchAiAtControl is false): no pick, no event pass, only the charmer's attack command swings
        bool IsHeldAtControl() const;

        // The hold of SCRIPT_COMMAND_COMBAT_HOLD (Creature::GetHold). The flags (eCombatHoldFlags) are set afresh by every COMBAT_HOLD:
        // 0x1 pauses the event pass, 0x2 keeps the target guid, 0x4 skips the self-evade, 0x10 (soft) keeps picking, 0x20 (soft) no melee, 0x40 (soft) fixates.
        void SetHoldFlags(uint32 flags);
        // OnCombatStop's EVENT_T_LEAVE_COMBAT rows are running (the creature still reads as in combat there)
        bool IsLeavingCombat() const { return m_bLeavingCombat; }
        // The event that holds this timer's chain id (event_param3) ran its action
        static bool IsChainTimer(CreatureEventAI_Event const& event);
        void AttackStart(Unit* pVictim) override;
        bool AssistEscortPlayer(Unit* pWho);
        bool RefusesByAttackFilter(Unit* who);              // EVENT_T_ATTACK_FILTER: a row refuses the unit (with param2 0 it also comes off the threat list); PetEventAI::AttackStart reads it too

        // The timer events (types 0 and 1: in combat, out of combat) of the creature by their event id, for a module's script rows.
        // SetEventTimer: the event's wait becomes ms and it is enabled again; onlyIfDisarmed leaves a running one alone, raise only
        // lengthens a running one. DisarmEventTimer: wait 0 and disabled. GetEventTimer: the wait left and whether it is enabled.
        // All three return false when the creature has no timer event with that id.
        bool SetEventTimer(uint32 eventId, uint32 ms, bool onlyIfDisarmed = false, bool raise = false);
        bool DisarmEventTimer(uint32 eventId);
        // SCRIPT_COMMAND_SET_EVENT_SPACING: queue 1 or 2 pops one due spaced event per gap ms. retry: ms until a blocked pop is due again; abortRetry: the same after an
        // action that aborted under EFLAG_CHECK_RESULT; startNow: the first pop comes a gap later (else at once); abortFree: an aborted pop takes no gap and keeps the swing.
        // abortRetryMs with abortRetryEvent set that one spaced event's own abort retry. A gap of 0 pops every update.
        void SetEventSpacing(uint32 queue, uint32 gap, uint32 retry, uint32 abortRetry, bool startNow, bool abortFree, uint32 abortRetryMs = 0, uint32 abortRetryEvent = 0);
        bool GetEventTimer(uint32 eventId, uint32& ms, bool& live) const;
        // The melee spell (a module's row command sets it). While a spell is set, UpdateAI casts it (TryToCast with the flags) at the victim in place of the white hit, when the
        // swing is ready and the victim in reach, and restarts the swing timer. 0 puts the white hit back. JustDied and JustRespawned clear it; Reset does not.
        void SetMeleeSpell(uint32 spellId, uint32 castFlags) { m_meleeSpell = spellId; m_meleeSpellFlags = spellId ? castFlags : 0; }
        void ClearMeleeSpell() { SetMeleeSpell(0, 0); }
        // The swing cast. One slot: a spell, its CF_* flags, N (one roll in N per swing), the flags (0x1 on the creature itself, else on its victim; 0x2 after a swing went
        // out, else before the swing) and a condition id. UpdateAI makes the roll in its melee block (see DoSwingCast).
        // JustDied and JustRespawned clear it; Reset does not, so it is kept across evades. Spell 0 turns it off.
        void SetSwingCast(uint32 spellId, uint32 castFlags, uint32 chance, uint32 flags, uint32 conditionId)
        {
            m_swingSpell = spellId;
            m_swingCastFlags = spellId ? castFlags : 0;
            m_swingChance = spellId ? chance : 0;
            m_swingFlags = spellId ? flags : 0;
            m_swingCondition = spellId ? conditionId : 0;
        }
        void ClearSwingCast() { SetSwingCast(0, 0, 0, 0, 0); }
        // The threat pool. The id of the map's threat pool this creature is a member of (0 none; Map::ThreatPoolJoin is the caller's). While it is set, UpdateAI attacks the top
        // of the pool's table (DoThreatPool). JustDied and JustRespawned leave the pool (LeaveThreatPool).
        uint32 GetThreatPool() const { return m_threatPool; }
        void SetThreatPool(uint32 poolId) { m_threatPool = poolId; }
        void LeaveThreatPool();
        // The melee picker. While on, UpdateAI runs DoMeleePicker on every update (see there). JustDied and JustRespawned clear it; Reset does not.
        // percent: the threat handed over; classMask: 0x2 players, 0x4 pets, 0x8 other units (0 = all); flags: 0x1 add the victim's threat, 0x2 no swing,
        // 0x4 reset facing (mode 2), 0x8 no AttackStart while casting (mode 2). reachOnly (mode 2) is the tentacle's targeting, run in place of SelectHostileTarget.
        void SetMeleePicker(uint32 percent, uint32 classMask, uint32 flags, bool reachOnly = false) { m_meleePicker = true; m_pickerPercent = percent; m_pickerClassMask = classMask; m_pickerFlags = flags; m_pickerReachOnly = reachOnly; }
        void ClearMeleePicker() { m_meleePicker = false; m_pickerPercent = 0; m_pickerClassMask = 0; m_pickerFlags = 0; m_pickerReachOnly = false; }

        void JustRespawned() override;
        // Called by Creature::AddToWorld (no virtual: the vtable of every AI stays as it is). A summon's SPAWNED rules wait for it.
        void OnAddToWorld() override;
        bool IsCreationSpawnedEvent(CreatureEventAIHolder const& holder) const; // a SPAWNED rule that runs at creation
        void Reset();
        bool CanBeLooted() const override { return !m_lootBlocked; }
        void SetLootBlocked(bool blocked) { m_lootBlocked = blocked; }   // SCRIPT_COMMAND_SET_LOOT_BLOCK (a module's row command), cleared by Reset
        void JustReachedHome() override;
        void EnterCombat(Unit* enemy) override;
        void EnterEvadeMode() override;
        void OnCombatStop() override;
        void JustDied(Unit* killer) override;
        void KilledUnit(Unit* victim) override;
        void JustSummoned(Creature* pUnit) override;
        void MoveInLineOfSight(Unit* who) override;
        void SpellHit(SpellCaster* pCaster, SpellEntry const* pSpellEntry) override;
        void SpellHitTarget(Unit* pTarget, SpellEntry const* pSpellEntry) override;
        void DamageTaken(Unit* pDoneBy, uint32& uiDamage) override;
        void DamageDeal(Unit* pVictim, uint32& uiDamage) override;
        void MovementInform(uint32 type, uint32 id) override;
        void UpdateAI(uint32 const diff) override;
        void ReceiveEmote(Player* pPlayer, uint32 text_emote) override;
        void GroupMemberJustDied(Creature* unit, bool isLeader) override;
        void SummonedCreatureJustDied(Creature* unit) override;
        void SummonedCreatureDespawn(Creature* unit) override;
        void OnScriptEventHappened(uint32 uiEvent, uint32 uiData, WorldObject* pInvoker) override;
        void OnMoveInStealth(Unit* who) override;

        static int Permissible(Creature const*);

        bool ProcessEvent(CreatureEventAIHolder& pHolder, SpellCaster* pActionInvoker = nullptr, bool fromQueue = false);
        bool ProcessAction(ScriptMap* action, uint32 EventId, SpellCaster* pActionInvoker);

        uint8  m_Phase;                                     // Current phase, max 32 phases
        void SetPhase(uint8 phase, char const* cause);      // writes m_Phase; the server trace names the change and its cause

    protected:
        uint32 m_EventUpdateTime;                           //Time between event updates
        uint32 m_EventDiff;                                 //Time between the last event call
        bool   m_bEmptyList;
        bool   m_bInDamageTaken = false;                    // a rule's own damage does not start the rules again
        bool   m_bInDamageDeal = false;                     // a rule's own damage does not start the rules again (EVENT_T_DAMAGE_DEALT)
        bool   m_bFiredByHit = false;                       // a holder's FiredByHit is set, to clear at the next update
        bool   m_bLeavingCombat = false;
        bool   m_holdPausesTimers = false;
        bool   m_holdKeepsTargetGuid = false;
        bool   m_holdNoSelfEvade = false;
        bool   m_holdPicks = false;
        bool   m_holdQuietMelee = false;
        bool   m_holdFixate = false;
        bool   m_lootBlocked = false;
        // The members below to m_pickerReachOnly are the state of the melee spell, swing cast, threat pool and melee picker
        // (SetMeleeSpell, SetSwingCast, SetThreatPool, SetMeleePicker); UpdateAI runs them.
        void DoMeleeSpellIfReady();                         // UpdateAI's melee when m_meleeSpell is set
        void DoSwingCast();                                 // the condition, the roll and the cast
        bool DoThreatPool(uint32 diff);                     // the member's countdown and its attack on the top of the pool's table; true when the pool gave a victim
        void DoMeleePicker(bool allowSwing, bool reachOnly = false); // the pick, the hand-over and (unless the no-swing flag) the swing; reachOnly is the tentacle's targeting and swing
        uint32 m_meleeSpell = 0;                            // the spell cast in place of the swing (0 = the white hit)
        uint32 m_meleeSpellFlags = 0;                       // its CF_* cast flags
        uint32 m_swingSpell = 0;                            // the spell cast around a swing (0 = off)
        uint32 m_swingCastFlags = 0;                        // its CF_* cast flags
        uint32 m_swingChance = 0;                           // N, one roll urand(0, N - 1) == 0 per swing
        uint32 m_swingFlags = 0;                            // eSwingCastFlags
        uint32 m_swingCondition = 0;                        // a condition id (0 none)
        uint32 m_threatPool = 0;                            // the pool id the creature is a member of (0 none)
        bool m_meleePicker = false;
        uint32 m_pickerPercent = 0;
        uint32 m_pickerClassMask = 0;
        uint32 m_pickerFlags = 0;
        bool m_pickerReachOnly = false;
        bool   m_bSpawnedPending = false;                   // a summon's SPAWNED rules wait for OnAddToWorld

        //Variables used by Events themselves
        typedef std::vector<CreatureEventAIHolder> CreatureEventAIList;
        CreatureEventAIList m_CreatureEventAIList;          //Holder for events (stores enabled, time, and eventid)
        float  m_AttackDistance = 0.0f;                     // Distance to attack from (the chase of AttackStart)
        float  m_AttackAngle = 0.0f;                        // Angle of attack (the chase of AttackStart)
        bool m_bKeepOocHold = false;                        // set around the Reset of JustReachedHome: an EFLAG_TIMER_OOC_HOLD timer keeps its wait
        bool m_bFightSinceSpawn = false;                    // a fight has begun since the spawn, respawn or death: an EFLAG_TIMER_COMBAT_KEEP timer keeps its wait from now on
        bool m_bEvadeIdle = false;                          // the creature has an EVENT_T_EVADE row with EFLAG_EVADE_IDLE

        // the spaced queues. A queue holds events that are due; one pops per gap.
        struct SpacedEntry
        {
            uint32 index;                                   // into m_CreatureEventAIList
            ObjectGuid invoker;                             // who the trigger named, for non-timer events
            uint32 dueAt;                                   // m_SpacedClock when it became due (the overshoot of the update subtracted)
        };
        struct SpacedQueue
        {
            uint32 gap = 0;                                 // ms between two pops
            uint32 retry = 0;                               // ms until a blocked pop is due again
            uint32 abortRetry = 0;                          // ms until a pop whose action aborted (EFLAG_CHECK_RESULT) is due again
            uint32 sinceLastPop = 0;                        // ms
            bool abortFree = false;                         // an aborted pop takes no gap and does not stop the melee swing
            std::vector<SpacedEntry> due;
        };
        enum EventOutcome : uint8
        {
            OUTCOME_BLOCKED = 0,                            // not run: phase, NOT_CASTING, condition, a trigger check
            OUTCOME_RAN,                                    // the actions ran
            OUTCOME_ABORTED,                                // an abort-on-failure step failed under EFLAG_CHECK_RESULT
            OUTCOME_CHANCE,                                 // the chance roll failed
        };
        SpacedQueue m_SpacedQueues[2];
        uint32 m_SpacedClock = 0;                           // ms of UpdateAI calls in combat
        bool   m_bSpacedPopped = false;                     // a queue popped in this update, or an EFLAG_ONE_ACTION_PER_UPDATE event ran: no melee swing
        bool   m_bPassEnded = false;                        // an EFLAG_ONE_ACTION_PER_UPDATE event ran: the rest of this update's event pass, the spell list and the swing are skipped
        bool   m_bHasSpaced = false;                        // the creature has a SPACED or PRECISE event: UpdateSpacedEvents has work
        bool   m_bHasChain = false;                         // the creature has a chained timer: StartChainedTimers has work
        EventOutcome m_LastOutcome = OUTCOME_BLOCKED;       // what the last ProcessEvent did: not run, ran, aborted under EFLAG_CHECK_RESULT, chance failed

        void UpdateEventsOn_UpdateAI(uint32 const diff, bool Combat);
        void UpdateSpacedEvents(uint32 const diff, bool Combat);    // the EFLAG_PRECISE timers counted on every update, and the spaced events: timers count here, one pops per queue per gap
        void ClearSpacedQueues(bool resetConfig);
        void EnqueueSpaced(CreatureEventAIHolder& holder, uint32 overshoot, SpellCaster* invoker);
        void RemoveFromSpacedQueue(uint32 index);
        void StartChainedTimers(uint32 eventId);
        void UpdateEventsOn_MoveInLineOfSight(Unit* pWho);
        void EndHold();
        bool IsHoldBlindInCombat() const;
        bool IsTimerHeldByCondition(CreatureEventAIHolder const& holder) const; // EFLAG_TIMER_COUNT_COND: the timer waits (the condition fails, or there is no victim)
};

#endif
