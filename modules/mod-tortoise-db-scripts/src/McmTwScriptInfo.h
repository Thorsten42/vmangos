// SPDX-License-Identifier: GPL-2.0-or-later
// module-private view of a script row with the Tortoise field names. The first words (id, delay, command, condition, then the union of
// raw data words) have the same layout as the core ScriptInfo; McmTwScriptInfo.cpp checks the size.
#pragma once
#include "Common.h"
#include "Maps/ScriptCommands.h"
#include "McmTwConstants.h"
#include <cstring>
#ifndef MAX_EMOTE_ID
#define MAX_EMOTE_ID 4
#endif
struct TwScriptInfo
{
    uint32 id;
    uint32 delay;
    uint32 command;
    uint32 condition;

    union
    {
        struct                                              // SCRIPT_COMMAND_TALK (0)
        {
            uint32 chatType;                                // datalong
            uint32 speakerEntry;                            // datalong2: creature_template entry whose name is the sender name of a zone yell or zone say
            uint32 simulateEntry;                           // datalong3: say it map-wide as this creature entry, loaded or not;
                                                            // the chat type is then the text's own, datalong is not read
            uint32 unused3;                                 // datalong4
            uint32 unused4;                                 // data_flags
            int32  textId[MAX_TEXT_ID];                     // dataint to dataint4
        } talk;

        struct                                              // SCRIPT_COMMAND_EMOTE (1)
        {
            uint32 emoteId[MAX_EMOTE_ID];                   // datalong to datalong4
            uint32 unused;                                  // data_flags
            int32  isTargeted;                              // dataint
        } emote;

        struct                                              // SCRIPT_COMMAND_FIELD_SET (2)
        {
            uint32 fieldId;                                 // datalong
            uint32 fieldValue;                              // datalong2
            uint32 asGuid;                                  // datalong3, 1 writes the target's guid (a 64-bit field, fieldId and fieldId + 1) instead of fieldValue
        } setField;

        struct                                              // SCRIPT_COMMAND_MOVE_TO (3)
        {
            uint32 coordinatesType;                         // datalong
            uint32 travelTime;                              // datalong2
            uint32 movementOptions;                         // datalong3
            uint32 flags;                                   // datalong4
            uint32 unused;                                  // data_flags
            int32 pointId;                                  // dataint
            int32 scriptId;                                 // dataint2: the generic script of SF_MOVETO_ARRIVAL_SCRIPT or SF_MOVETO_TRAVEL_SCRIPT
            int32 travelScale;                              // dataint3: with SF_MOVETO_TRAVEL_SCRIPT the hundredths of the move's speed the time is computed with (at least 1)
        } moveTo;

        struct                                              // SCRIPT_COMMAND_MODIFY_FLAGS (4)
        {
            uint32 fieldId;                                 // datalong
            uint32 fieldValue;                              // datalong2
            uint32 mode;                                    // datalong3
        } modFlags;

        struct                                              // SCRIPT_COMMAND_INTERRUPT_CASTS (5)
        {
            uint32 withDelayed;                             // datalong
            uint32 spellId;                                 // datalong2
        } interruptCasts;

        struct                                              // SCRIPT_COMMAND_TELEPORT_TO (6)
        {
            uint32 mapId;                                   // datalong
            uint32 teleportOptions;                         // datalong2
            uint32 positionType;                            // datalong3, eScriptPosition
            uint32 flags;                                   // datalong4: eTeleportToFlags (keep orientation, swap)
        } teleportTo;

        struct                                              // SCRIPT_COMMAND_QUEST_EXPLORED (7)
        {
            uint32 questId;                                 // datalong
            uint32 distance;                                // datalong2
            uint32 group;                                   // datalong3: 0 single, 1 group (fails the far members), 2 GroupEventHappens (credits members at reward distance who are not ghosts, fails nobody)
        } questExplored;

        struct                                              // SCRIPT_COMMAND_KILL_CREDIT (8)
        {
            uint32 creatureEntry;                           // datalong
            uint32 isGroupCredit;                           // datalong2, non-zero = the group
            uint32 guidSource;                              // datalong3, eKillCreditGuid
        } killCredit;

        struct                                              // SCRIPT_COMMAND_RESPAWN_GAMEOBJECT (9)
        {
            uint32 goGuid;                                  // datalong
            int32 despawnDelay;                             // datalong2
            uint32 flags;                                   // datalong3, 0x1 refresh
        } respawnGo;

        struct                                              // SCRIPT_COMMAND_TEMP_SUMMON_CREATURE (10)
        {
            uint32 creatureEntry;                           // datalong
            uint32 despawnDelay;                            // datalong2
            uint32 uniqueLimit;                             // datalong3
            uint32 uniqueDistance;                          // datalong4
            uint32 unused;                                  // data_flags
            int32 flags;                                    // dataint: the summon flags, bits 16-23 the position type (SUMMON_POSITION_*), bits 24-30 the polygon's samples (SUMMON_POLYGON_SAMPLES_*)
            int32 scriptId;                                 // dataint2
            int32 attackTarget;                             // dataint3
            int32 despawnType;                              // dataint4: bits 0-7 the TempSummonType, bits 8-20 the box half-width in hundredths (SUMMON_BOX_*), bits 21-30 the pacified time in tenths of a second (SUMMON_PACIFY_*)
        } summonCreature;

        struct                                              // SCRIPT_COMMAND_OPEN_DOOR (11)
        {
            uint32 goGuid;                                  // datalong
            int32 resetDelay;                               // datalong2
            uint32 flags;                                   // datalong3, eDoorScriptFlags
        } openDoor;

        struct                                              // SCRIPT_COMMAND_CLOSE_DOOR (12)
        {
            uint32 goGuid;                                  // datalong
            int32 resetDelay;                               // datalong2
            uint32 flags;                                   // datalong3, eDoorScriptFlags
        } closeDoor;

                                                            // SCRIPT_COMMAND_ACTIVATE_OBJECT (13)

        struct                                              // SCRIPT_COMMAND_REMOVE_AURA (14)
        {
            uint32 spellId;                                 // datalong (datalong2 1: an AuraType)
            uint32 byAuraType;                              // datalong2: 1 = datalong is an AuraType, every aura of that type is removed; 0 = datalong is a spell (0 = all auras)
        } removeAura;

        struct                                              // SCRIPT_COMMAND_CAST_SPELL (15)
        {
            uint32 spellId;                                 // datalong
            uint32 flags;                                   // datalong2
            uint32 customMode;                              // datalong3: 1 = basepoint 0 is the target's current health * datalong4 / 100; 2 = basepoint 0 is datalong4 itself
                                                            // 2 also sets basepoint 1 = dataint when it is not 0; 3 = the effect 0 value of the cast is multiplied by datalong4 / dataint (dataint 0 = 100);
                                                            // 4 = basepoint 0 is the target's stacks of the spell dataint * datalong4
                                                            // 5 = basepoint 0 is dataint, signed (CAST_SPELL_CUSTOM_SIGNED_BP0)
                                                            // 6 = cast at the point of the position type datalong4 (CAST_SPELL_CUSTOM_AT_POSITION), no unit target needed
            uint32 customPercent;                           // datalong4 (mode 2: the basepoint 0; mode 3: the ratio's numerator; mode 4: the factor per stack; mode 6: the eScriptPosition)
            uint32 dataFlags;                               // data_flags (the generic SF_* bits, read elsewhere)
            int32  customBp1;                               // dataint (mode 2 basepoint 1, mode 3 the ratio's denominator, mode 4 the counted spell; mode 5 basepoint 0)
        } castSpell;

        struct                                              // SCRIPT_COMMAND_PLAY_SOUND (16)
        {
            uint32 soundId;                                 // datalong
            uint32 flags;                                   // datalong2
        } playSound;

        struct                                              // SCRIPT_COMMAND_CREATE_ITEM (17)
        {
            uint32 itemId;                                  // datalong
            uint32 amount;                                  // datalong2
            uint32 flags;                                   // datalong3, eCreateItemFlags (CREATE_ITEM only)
            uint32 consumeItemId;                           // datalong4 (CREATE_ITEM only)
            uint32 unused;                                  // data_flags (nothing reads it; it stays so failText sits at dataint)
            int32  failText;                                // dataint, broadcast_text (CREATE_ITEM only)
        } createItem;

        struct                                              // SCRIPT_COMMAND_DESPAWN_CREATURE (18)
        {
            uint32 despawnDelay;                            // datalong, milliseconds
            uint32 respawnDelay;                            // datalong2, seconds
            uint32 flags;                                   // datalong3, eDespawnFlags
        } despawn;

        struct                                              // SCRIPT_COMMAND_SET_EQUIPMENT (19)
        {
            uint32 flags;                                   // datalong, eSetEquipmentFlags
            uint32 unused1;                                 // datalong2
            uint32 unused2;                                 // datalong3
            uint32 unused3;                                 // datalong4
            uint32 unused4;                                 // data_flags
            int32  slot[MAX_TEXT_ID];                       // dataint to dataint4
        } setEquipment;

        struct                                              // SCRIPT_COMMAND_MOVEMENT (20)
        {
            uint32 movementType;                            // datalong
            uint32 boolParam;                               // datalong2
            uint32 intParam;                                // datalong3
            uint32 clear;                                   // datalong4
        } movement;

        struct                                              // SCRIPT_COMMAND_SET_ACTIVEOBJECT (21)
        {
            uint32 activate;                                // datalong
        } activeObject;

        struct                                              // SCRIPT_COMMAND_SET_FACTION (22)
        {
            uint32 factionId;                               // datalong
            uint32 flags;                                   // datalong2
        } faction;

        struct                                              // SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL (23)
        {
            uint32 creatureOrModelEntry;                    // datalong
            uint32 isDisplayId;                             // datalong2
            uint32 copyPlayer;                              // datalong3, 1 = wear the look of the target player (datalong and datalong2 must be 0)
        } morph;

        struct                                              // SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL (24)
        {
            uint32 creatureOrModelEntry;                    // datalong
            uint32 isDisplayId;                             // datalong2
            uint32 permanent;                               // datalong3
        } mount;

        struct                                              // SCRIPT_COMMAND_SET_RUN (25)
        {
            uint32 run;                                     // datalong
        } run;

                                                            // SCRIPT_COMMAND_ATTACK_START (26)
        struct
        {
            uint32 maxRange;                                // datalong
            uint32 flags;                                   // datalong2, eAttackStartFlags
        } attackStart;

        struct                                              // SCRIPT_COMMAND_UPDATE_ENTRY (27)
        {
            uint32 creatureEntry;                           // datalong
        } updateEntry;

        struct                                              // SCRIPT_COMMAND_STAND_STATE (28)
        {
            uint32 standState;                             // datalong
        } standState;

        struct                                              // SCRIPT_COMMAND_MODIFY_THREAT (29)
        {
            uint32 target;                                  // datalong
            uint32 flags;                                   // datalong2, eModifyThreatFlags
        } modThreat;

        struct                                              // SCRIPT_COMMAND_SEND_TAXI_PATH (30)
        {
            uint32 taxiPathId;                              // datalong
        } sendTaxiPath;

        struct                                              // SCRIPT_COMMAND_TERMINATE_SCRIPT (31)
        {
            uint32 creatureEntry;                           // datalong
            uint32 searchRadius;                            // datalong2
            uint32 flags;                                   // datalong3
            uint32 cancelFlags;                             // datalong4, eTerminateScriptCancelFlags
            uint32 unused5;                                 // data_flags
            int32  cancelScriptId;                          // dataint: a generic_scripts id whose queued steps of this step's source are cancelled; 0 = the usual forms
        } terminateScript;

        struct                                              // SCRIPT_COMMAND_TERMINATE_CONDITION (32)
        {
            uint32 conditionId;                             // datalong
            uint32 failQuest;                               // datalong2
            uint32 flags;                                   // datalong3
        } terminateCond;

                                                            // SCRIPT_COMMAND_ENTER_EVADE_MODE (33)

        struct                                              // SCRIPT_COMMAND_SET_HOME_POSITION (34)
        {
            uint32 mode;                                    // datalong
        } setHome;

        struct                                              // SCRIPT_COMMAND_TURN_TO (35)
        {
            uint32 facingLogic;                             // datalong
            uint32 flags;                                   // datalong2, 0x1 StopMoving first
        } turnTo;

        struct                                              // SCRIPT_COMMAND_MEETINGSTONE (36)
        {
            uint32 areaId;                                  // datalong
        } meetingstone;

        struct                                              // SCRIPT_COMMAND_SET_INST_DATA (37)
        {
            uint32 field;                                   // datalong
            uint32 data;                                    // datalong2
            uint32 type;                                    // datalong3
        } setData;

        struct                                              // SCRIPT_COMMAND_SET_INST_DATA64 (38)
        {
            uint32 field;                                   // datalong
            uint32 data;                                    // datalong2
            uint32 type;                                    // datalong3
        } setData64;

                                                            // SCRIPT_COMMAND_START_SCRIPT (39)
        struct                                              // SCRIPT_COMMAND_START_SCRIPT_ON_GROUP (90)
        {
            uint32 scriptId[4];                             // datalong to datalong4
            uint32 unused;                                  // data_flags (SF_GENERAL_UNIFORM_PICK, the chances below are then 0 and the pick is uniform)
            int32 chance[4];                                // dataint to dataint4
        } startScript;

        struct                                              // SCRIPT_COMMAND_REMOVE_ITEM (40)
        {
            uint32 itemId;                                  // datalong
            uint32 amount;                                  // datalong2
            uint32 flags;                                   // datalong3, eRemoveItemFlags
        } removeItem;

                                                            // SCRIPT_COMMAND_REMOVE_OBJECT (41)

        struct                                              // SCRIPT_COMMAND_SET_MELEE_ATTACK (42)
        {
            uint32 enabled;                                 // datalong
        } enableMelee;

        struct                                              // SCRIPT_COMMAND_SET_COMBAT_MOVEMENT (43)
        {
            uint32 enabled;                                 // datalong
        } combatMovement;

        struct                                              // SCRIPT_COMMAND_SET_PHASE (44)
        {
            uint32 phase;                                   // datalong
            uint32 mode;                                    // datalong2
        } setPhase;

        struct                                              // SCRIPT_COMMAND_SET_PHASE_RANDOM (45)
        {
            uint32 phase[MAX_TEXT_ID];                      // datalong
        } setPhaseRandom;

        struct                                              // SCRIPT_COMMAND_SET_PHASE_RANGE (46)
        {
            uint32 phaseMin;                                // datalong
            uint32 phaseMax;                                // datalong2
        } setPhaseRange;

        struct                                              // SCRIPT_COMMAND_FLEE (47)
        {
            uint32 seekAssistance;                          // datalong
        } flee;

        struct                                              // SCRIPT_COMMAND_DEAL_DAMAGE (48)
        {
            uint32 damage;                                  // datalong
            uint32 isPercent;                               // datalong2, eDealDamagePercent
            uint32 drain;                                   // datalong3
            uint32 power;                                   // datalong4, eDealDamagePowers
            uint32 unused;                                  // data_flags
            int32 schoolMask;                               // dataint: 0 = physical direct hit, 1 to 127 = DOT of that SpellSchoolMask
        } dealDamage;

        struct                                              // SCRIPT_COMMAND_ZONE_COMBAT_PULSE (49)
        {
            uint32 initialPulse;                            // datalong
            uint32 attackRadius;                            // datalong2: radius in yards of the AttackStart loop, 0 = the whole map
            uint32 flags;                                   // datalong3: 0x1 AttackStart loop over Map::GetPlayers(), 0x2 skip the zone pulse
        } combatPulse;

                                                            // SCRIPT_COMMAND_CALL_FOR_HELP (50)

        struct                                              // SCRIPT_COMMAND_SET_SHEATH (51)
        {
            uint32 sheathState;                             // datalong
        } setSheath;

        struct                                              // SCRIPT_COMMAND_INVINCIBILITY (52)
        {
            uint32 health;                                  // datalong
            uint32 isPercent;                               // datalong2
        } invincibility;

        struct                                              // SCRIPT_COMMAND_GAME_EVENT (53)
        {
            uint32 eventId;                                 // datalong
            uint32 start;                                   // datalong2
            uint32 overwrite;                               // datalong3
            uint32 mode;                                    // datalong4: 0 start (datalong2 1) or stop (datalong2 0) as before; 1 disable the event in memory only (GameEventMgr::EnableEvent(eventId, false, false)); 2 enable it in memory only (EnableEvent(eventId, true, false))
        } gameEvent;

        struct                                              // SCRIPT_COMMAND_SET_SERVER_VARIABLE (54)
        {
            uint32 index;                                   // datalong
            uint32 value;                                   // datalong2
            uint32 mode;                                    // datalong3, eServerVariableModes
            uint32 flags;                                   // datalong4, eServerVariableFlags
        } serverVariable;

        struct                                              // SCRIPT_COMMAND_RESURRECT_PLAYER (152)
        {
            uint32 percent;                                 // datalong, the health percent 1-100
            uint32 flags;                                   // datalong2, eResurrectPlayerFlags
            uint32 corpseMapId;                             // datalong3, the map the corpse must be on (0 = any)
        } resurrectPlayer;

        struct                                              // SCRIPT_COMMAND_THREAT_POOL (153)
        {
            uint32 poolId;                                  // datalong, 1 to THREAT_POOL_ID_MAX
            uint32 action;                                  // datalong2, eThreatPoolAction
        } threatPool;

        struct                                              // SCRIPT_COMMAND_SEND_WORLD_STATE (111)
        {
            uint32 stateId;                                 // datalong, the world state field
            uint32 varIndex;                                // datalong2, a saved variable the value is read from; 0 = dataint
            uint32 unused3;                                 // datalong3
            uint32 unused4;                                 // datalong4
            uint32 unused5;                                 // data_flags
            int32  value;                                   // dataint
        } worldState;

        struct                                              // SCRIPT_COMMAND_CREATURE_SPELLS (55)
        {
            uint32 spellListId[4];                          // datalong to datalong4
            uint32 unused;                                  // data_flags
            int32 chance[4];                                // dataint to dataint4
        } creatureSpells;

        struct                                              // SCRIPT_COMMAND_REMOVE_GUARDIANS (56)
        {
            uint32 creatureId;                              // datalong
        } removeGuardian;

        struct                                              // SCRIPT_COMMAND_ADD_SPELL_COOLDOWN (57)
        {
            uint32 spellId;                                 // datalong
            uint32 cooldown;                                // datalong2
        } addCooldown;

        struct                                              // SCRIPT_COMMAND_REMOVE_SPELL_COOLDOWN (58)
        {
            uint32 spellId;                                 // datalong
        } removeCooldown;

        struct                                              // SCRIPT_COMMAND_SET_REACT_STATE (59)
        {
            uint32 state;                                   // datalong
        } setReactState;

        struct                                              // SCRIPT_COMMAND_START_WAYPOINTS (60)
        {
            uint32 wpSource;                                // datalong
            uint32 startPoint;                              // datalong2
            uint32 initialDelay;                            // datalong3
            uint32 canRepeat;                               // datalong4
            uint32 unused;                                  // data_flags
            int32  overwriteGuid;                           // dataint
            int32  overwriteEntry;                          // dataint2
        } startWaypoints;
        
        struct                                              // SCRIPT_COMMAND_START_MAP_EVENT (61)
        {
            uint32 eventId;                                 // datalong
            uint32 timeLimit;                               // datalong2
            uint32 failureCheckEvery;                       // datalong3, the failure conditions are read every N whole seconds, 0 or 1 = every tick
            uint32 escortFlags;                             // datalong4, eMapEventEscortFlags
            uint32 unused3;                                 // data_flags
            int32  successCondition;                        // dataint
            int32  successScript;                           // dataint2
            int32  failureCondition;                        // dataint3
            int32  failureScript;                           // dataint4
        } startMapEvent;

        struct                                              // SCRIPT_COMMAND_END_MAP_EVENT (62)
        {
            uint32 eventId;                                 // datalong
            uint32 success;                                 // datalong2
        } endMapEvent;

        struct                                              // SCRIPT_COMMAND_ADD_MAP_EVENT_TARGET (63)
        {
            uint32 eventId;                                 // datalong
            uint32 unused1;                                 // datalong2
            uint32 unused2;                                 // datalong3
            uint32 unused3;                                 // datalong4
            uint32 unused4;                                 // data_flags
            int32  successCondition;                        // dataint
            int32  successScript;                           // dataint2
            int32  failureCondition;                        // dataint3
            int32  failureScript;                           // dataint4
        } addMapEventTarget;

        struct                                              // SCRIPT_COMMAND_REMOVE_MAP_EVENT_TARGET (64)
        {
            uint32 eventId;                                 // datalong
            uint32 conditionId;                             // datalong2
            uint32 targets;                                 // datalong3
        } removeMapEventTarget;

        struct                                              // SCRIPT_COMMAND_SET_MAP_EVENT_DATA (65)
        {
            uint32 eventId;                                 // datalong
            uint32 index;                                   // datalong2
            uint32 data;                                    // datalong3
            uint32 type;                                    // datalong4
        } setMapEventData;

        struct                                              // SCRIPT_COMMAND_SEND_MAP_EVENT (66)
        {
            uint32 eventId;                                 // datalong
            uint32 data;                                    // datalong2
            uint32 targets;                                 // datalong3
        } sendMapEvent;

        struct                                              // SCRIPT_COMMAND_SET_DEFAULT_MOVEMENT (67)
        {
            uint32 movementType;                            // datalong
            uint32 alwaysReplace;                           // datalong2
            uint32 param1;                                  // datalong3
        } setDefaultMovement;

        struct                                              // SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (68)
        {
            uint32 scriptId;                                // datalong
            uint32 objectType;                              // datalong2: eStartScriptForAllOptions, the type in the low byte (SO_STARTFORALL_TYPE_MASK), SO_STARTFORALL_SKIP_SOURCE above it
            uint32 objectEntry;                             // datalong3
            uint32 searchRadius;                            // datalong4; 0 with type 0 or 2 and an entry: every such object of the map, by the map's object store
            uint32 unused;                                  // data_flags
            int32 conditionId;                              // dataint: a condition each found object must pass (0 = none)
            int32 secondScriptId;                           // dataint2: 0, or the generic script of the second half of a shuffled split
            int32 listIndex;                                // dataint3: the source creature's unit list (0-3) of type 7 SO_STARTFORALL_UNIT_LIST; 0 for every other type
        } startScriptForAll;

        struct                                              // SCRIPT_COMMAND_EDIT_MAP_EVENT (69)
        {
            uint32 eventId;                                 // datalong
            uint32 switchRange;                             // datalong2, yards; 0 = no switch
            uint32 flags;                                   // datalong3: eEditMapEventFlags, they need datalong2
            uint32 unused3;                                 // datalong4
            uint32 unused4;                                 // data_flags
            int32  successCondition;                        // dataint
            int32  successScript;                           // dataint2
            int32  failureCondition;                        // dataint3
            int32  failureScript;                           // dataint4
        } editMapEvent;

        struct                                              // SCRIPT_COMMAND_FAIL_QUEST (70)
        {
            uint32 questId;                                 // datalong
            uint32 scope;                                   // datalong2: 0 = the group, 1 = the player only while incomplete, 2 = the player only whatever its status
        } failQuest;

        struct                                              // SCRIPT_COMMAND_RESPAWN_CREATURE (71)
        {
            uint32 evenAlive;                               // datalong
            uint32 inPlace;                                 // datalong2: revive where it lies (a summon has no spawn point to go back to)
        } respawnCreature;

        struct                                              // SCRIPT_COMMAND_ASSIST_UNIT (72)
        {
            uint32 range;                                   // datalong, yards; 0 = 40
        } assistUnit;

                                                            // SCRIPT_COMMAND_COMBAT_STOP (73)

        struct                                              // SCRIPT_COMMAND_ADD_AURA (74)
        {
            uint32 spellId;                                 // datalong
            uint32 flags;                                   // datalong2
            uint32 casterFlags;                             // datalong3, eAddAuraScriptFlags
            uint32 duration;                                // datalong4, ms, 0 keeps the spell's
        } addAura;

        struct                                              // SCRIPT_COMMAND_ADD_THREAT (75)
        {
            uint32 threat;                                  // datalong
            uint32 maxThreat;                               // datalong2: 0, or the upper bound of a random threat
            uint32 flags;                                   // datalong3, eAddThreatScriptFlags
        } addThreat;

        struct                                              // SCRIPT_COMMAND_THREAT_COPY (99)
        {
            uint32 flags;                                   // datalong, eThreatCopyFlags
        } threatCopy;

        struct                                              // SCRIPT_COMMAND_SET_RESPAWN_DELAY (100)
        {
            uint32 delay;                                   // datalong, seconds
            uint32 flags;                                   // datalong2, 0x1 a dead source also respawns at now + delay, 0x2 the delay is scaled for a busy realm
            uint32 maxDelay;                                // datalong3, seconds: 0 = the delay is datalong, else it is urand(datalong, datalong3), rolled once per step
        } setRespawnDelay;

        struct                                              // SCRIPT_COMMAND_SPELL_IMMUNITY (101)
        {
            uint32 type;                                    // datalong, SpellImmunity
            uint32 mask;                                    // datalong2, a mask; for effect and state one value
            uint32 apply;                                   // datalong3
        } spellImmunity;
        struct                                              // SCRIPT_COMMAND_SET_EVENT_SPACING (102)
        {
            uint32 queue;                                   // datalong, 1 or 2
            uint32 gap;                                     // datalong2, ms
            uint32 retry;                                   // datalong3, ms
            uint32 abortRetry;                              // datalong4, ms
            uint32 unused;                                  // data_flags
            int32  startNow;                                // dataint
            int32  abortFree;                               // dataint2, 1 = a pop whose action aborted (CHECK_RESULT) takes no gap
            int32  abortRetryMs;                            // dataint3, ms: this event's own abort retry in place of the queue's abortRetry (with abortRetryEvent; 0 = none)
            uint32 abortRetryEvent;                         // dataint4, the creature_ai_events id of that event (a spaced event of the queue in datalong)
        } setEventSpacing;

        struct                                              // SCRIPT_COMMAND_SET_VISIBILITY (103)
        {
            uint32 visible;                                 // datalong
            uint32 flags;                                   // datalong2, eSetVisibilityFlags
        } setVisibility;

        struct                                              // SCRIPT_COMMAND_SET_HEALTH_MARK (104)
        {
            uint32 mode;                                    // datalong, eSetHealthMarkMode
        } setHealthMark;

        struct                                              // SCRIPT_COMMAND_COMBAT_HOLD (106)
        {
            uint32 hold;                                    // datalong, 1 hold, 0 release
            uint32 flags;                                   // datalong2, eCombatHoldFlags
        } combatHold;

        struct                                              // SCRIPT_COMMAND_REMEMBER_UNIT (107)
        {
            uint32 slot;                                    // datalong, 0 or 1
            uint32 clear;                                   // datalong2, 1 empties the slot and needs no target
            uint32 keep;                                    // datalong3, 1 the slot survives CreatureEventAI::Reset (set only)
        } rememberUnit;

        struct                                              // SCRIPT_COMMAND_SET_SPEED_RATE (108)
        {
            uint32 moveType;                                // datalong, UnitMoveType
            uint32 rate;                                    // datalong2, hundredths; 0 the template rate
        } setSpeedRate;

        struct                                              // SCRIPT_COMMAND_SET_BASE_DAMAGE (109)
        {
            uint32 attType;                                 // datalong, WeaponAttackType
            uint32 entry;                                   // datalong2, 0 = the source's entry
            uint32 radius;                                  // datalong3, yards
            uint32 flags;                                   // datalong4, eSetBaseDamageFlags (SBD_COUNT_ALIVE, SBD_NO_REFRESH)
            uint32 unused4;                                 // data_flags
            int32  offset;                                  // dataint
        } setBaseDamage;

        struct                                              // SCRIPT_COMMAND_SET_LOOT_BLOCK (110)
        {
            uint32 block;                                   // datalong, 1 block, 0 free
            uint32 flags;                                   // datalong2, SET_LOOT_BLOCK_CLEAR_RECIPIENT
        } setLootBlock;

        struct                                              // SCRIPT_COMMAND_DYNOBJECT (123)
        {
            uint32 spellId;                                 // datalong, the spell of the source's dynamic objects
            uint32 mode;                                    // datalong2, DynObjectModes
            uint32 unused3;                                 // datalong3
            uint32 unused4;                                 // datalong4
            uint32 unused5;                                 // data_flags
            int32  lengthenMs;                              // dataint, mode 1
        } dynObject;

        struct                                              // SCRIPT_COMMAND_SWING_CAST (151)
        {
            uint32 spellId;                                 // datalong, 0 = off
            uint32 castFlags;                               // datalong2, CF_* cast flags
            uint32 chance;                                  // datalong3, N: one roll urand(0, N - 1) == 0
            uint32 flags;                                   // datalong4, eSwingCastFlags
            uint32 unused;                                  // data_flags
            int32  conditionId;                             // dataint, a condition id or 0
        } swingCast;

        struct                                              // SCRIPT_COMMAND_SET_SUMMON_LIMIT (142)
        {
            uint32 limit;                                   // datalong, 1 to 1000, 0 = the config default
        } setSummonLimit;

        struct                                              // SCRIPT_COMMAND_SET_AURA_STACKS (141)
        {
            uint32 spellId;                                 // datalong
            uint32 index;                                   // datalong2, the source's object data index, below WorldObject::SCRIPT_DATA_SLOTS
        } setAuraStacks;

        struct                                              // SCRIPT_COMMAND_LAUNCH (140)
        {
            uint32 mode;                                    // datalong, eLaunchMode
            uint32 param;                                   // datalong2, mode 0 the flight time in ms, mode 1 the horizontal speed / 10
            uint32 anchor;                                  // datalong3, eLaunchAnchor
            uint32 unused4;                                 // datalong4
            uint32 unused5;                                 // data_flags
            int32  verticalBase;                            // dataint, mode 0: the vertical speed's base / 10
            int32  verticalScale;                           // dataint2, / 100
        } launch;

        struct                                              // SCRIPT_COMMAND_PICK_FREE_BIT (134)
        {
            uint32 poolIndex;                               // datalong, the source's object data index
            uint32 bits;                                    // datalong2, 1-32
            uint32 targetIndex;                             // datalong3, the target's object data index
            uint32 flags;                                   // datalong4, ePickFreeBitFlags
        } pickFreeBit;

        struct                                              // SCRIPT_COMMAND_SET_COMBAT_GEOMETRY (133)
        {
            uint32 mode;                                    // datalong, eCombatGeometryMode; x and y are the ScriptInfo's own
        } combatGeometry;

        struct                                              // SCRIPT_COMMAND_CLEAR_TRACKING (126)
        {
            uint32 flags;                                   // datalong, eClearTrackingFlags
            uint32 killDelayed;                             // datalong2, 0 / 1, only with CLEAR_TRACKING_SPELLS_ON_ME
        } clearTracking;

        struct                                              // SCRIPT_COMMAND_SET_ROOTED (155)
        {
            uint32 rooted;                                  // datalong, 1 root, 0 unroot
        } setRooted;

        struct                                              // SCRIPT_COMMAND_SET_SCALE (125)
        {
            uint32 mode;                                    // datalong, eSetScaleMode; x is the ScriptInfo's own
        } setScale;

        struct                                              // SCRIPT_COMMAND_SET_CREATURE_STATE (159)
        {
            uint32 stateBits;                               // datalong, CSTATE_REGEN_HEALTH and / or CSTATE_REGEN_MANA
            uint32 on;                                      // datalong2, 0 clears, 1 sets
        } setCreatureState;

        struct                                              // SCRIPT_COMMAND_SET_COMBAT_TIMER (158)
        {
            uint32 ms;                                      // datalong
            uint32 force;                                   // datalong2, 1 sets UNIT_FLAG_IN_COMBAT before the timer, 0 leaves a unit out of combat alone
        } setCombatTimer;

        struct                                              // SCRIPT_COMMAND_HEALTH_LINK (124)
        {
            uint32 link;                                    // datalong, 1 link, 0 unlink
            uint32 flags;                                   // datalong2, eHealthLinkFlags
        } healthLink;

        struct                                              // SCRIPT_COMMAND_MELEE_PICKER (122)
        {
            uint32 on;                                      // datalong, 0 = off, 1 = on, 2 = on in REACH_ONLY mode
            uint32 percent;                                 // datalong2, 0-100
            uint32 classMask;                               // datalong3, MELEE_REACH_PLAYER / _PET / _OTHER, 0 = all
            uint32 flags;                                   // datalong4, eMeleePickerFlags
        } meleePicker;

        struct                                              // SCRIPT_COMMAND_MELEE_SPELL (121)
        {
            uint32 spellId;                                 // datalong, 0 = clear
            uint32 flags;                                   // datalong2, CF_* cast flags
        } meleeSpell;

        struct                                              // SCRIPT_COMMAND_SET_TARGET_GUID (120)
        {
            uint32 flags;                                   // datalong, SetTargetGuidFlags
        } setTargetGuid;

        struct                                              // SCRIPT_COMMAND_SET_EVENT_TIMER (115)
        {
            uint32 eventId;                                 // datalong, creature_ai_events id
            uint32 ms;                                      // datalong2
            uint32 shrinkIndex;                             // datalong3: 0 = no shrink, 1-4 = object data index + 1
            uint32 randomMaxMs;                             // datalong4: not 0 = a random ms from datalong2 up to it
            uint32 dataFlags;                               // data_flags (the generic SF_* bits, read elsewhere)
            int32  shrinkPerStep;                           // dataint: the ms taken off per n (shrink form)
            int32  shrinkFloorMs;                           // dataint2: the least ms the shrink form gives
            uint32 mode;                                    // dataint3: eSetEventTimerMode
            uint32 modeFlags;                               // dataint4: eSetEventTimerFlags
        } setEventTimer;

        struct                                              // SCRIPT_COMMAND_SET_OBJECT_DATA (114)
        {
            uint32 index;                                   // datalong, below WorldObject::SCRIPT_DATA_SLOTS
            int32  value;                                   // datalong2
            uint32 mode;                                    // datalong3, SetObjectDataModes: SET / ADD, or MEASURE_SOURCE / MEASURE_TARGET with value = a SetObjectDataMeasures
        } setObjectData;

        struct                                              // SCRIPT_COMMAND_MAP_TIMER (113)
        {
            uint32 scriptId;                                // datalong, generic_scripts
            uint32 minMs;                                   // datalong2
            uint32 maxMs;                                   // datalong3
        } mapTimer;

        struct                                              // SCRIPT_COMMAND_SET_DETECTION (112)
        {
            uint32 noCallAssistance;                        // datalong, 1 on, 0 off
            uint32 flags;                                   // datalong2, SET_DETECTION_KEEP_CALL_ASSISTANCE, SET_DETECTION_KEEP_DISTANCE
            uint32 sightAggro;                              // datalong3, SetDetectionSightAggro (0 kept, 1 off, 2 on, 3 on without the height gate)
            uint32 callsForHelp;                            // datalong4, SetDetectionCallsForHelp
        } setDetection;

        struct                                              // SCRIPT_COMMAND_GO_TIMER (105)
        {
            uint32 delayMs;                                 // datalong
            uint32 scriptId;                                // datalong2
            uint32 maxDelayMs;                              // datalong3, the longest delay in ms (0 = the delay is fixed); the delay is urand(delayMs, maxDelayMs)
        } goTimer;

        struct                                              // SCRIPT_COMMAND_SUMMON_OBJECT (76)
        {
            uint32 gameobject_entry;                        // datalong
            uint32 respawn_time;                            // datalong2
            uint32 positionType;                            // datalong3, eScriptPosition
            uint32 useBySource;                             // datalong4, 1 = GameObject::Use(source) after the summon, 2 = GameObject::Use(target) after the summon with the owner cleared
            uint32 unused;                                  // data_flags
            int32  scale;                                   // dataint, in hundredths, 0 = the template's
            int32  entryDataIndex;                          // dataint2, with gameobject_entry 0: the index 0 to 3 of the source's object data that holds the entry
            int32  deleteAtOnce;                            // dataint3, 1 = SetRespawnTime(0) and Delete() on the object once the step is done (the summon only plays its create), 0 = no
        } summonObject;

        struct                                              // SCRIPT_COMMAND_SET_FLY (77)
        {
            uint32 enabled;                                 // datalong
            uint32 mode;                                    // datalong2, eSetFlyMode
        } setFly;

        struct                                              // SCRIPT_COMMAND_JOIN_CREATURE_GROUP (78)
        {
            uint32 options;                                 // datalong
        } joinCreatureGroup;

                                                            // SCRIPT_COMMAND_LEAVE_CREATURE_GROUP (79)
        struct                                              // SCRIPT_COMMAND_SET_GO_STATE (80)
        {
            uint32 state;                                   // datalong
        } setGoState;

        struct                                              // SCRIPT_COMMAND_DESPAWN_GAMEOBJECT (81)
        {
            uint32 goGuid;                                  // datalong
            uint32 respawnDelay;                            // datalong2
            uint32 flags;                                   // datalong3, 0x1 immediate, 0x2 Despawn only (not with 0x1)
        } despawnGo;

        struct                                              // SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN (82)
        {
            uint32 goGuid;                                  // datalong
        } loadGo;

        struct                                              // SCRIPT_COMMAND_QUEST_CREDIT (83)
        {
            uint32 flags;                                   // datalong, QUEST_CREDIT_CASTED_OR_GO
        } questCredit;

        struct                                              // SCRIPT_COMMAND_SET_GOSSIP_MENU (84)
        {
            uint32 gossipMenuId;                            // datalong
        } setGossipMenu;

        struct                                              // SCRIPT_COMMAND_SEND_SCRIPT_EVENT (85)
        {
            uint32 eventId;                                 // datalong
            uint32 eventData;                               // datalong2
        } sendScriptEvent;

        struct                                              // SCRIPT_COMMAND_SET_PVP (86)
        {
            uint32 enabled;                                 // datalong
        } setPvP;

                                                            // SCRIPT_COMMAND_RESET_DOOR_OR_BUTTON (87)

        struct                                              // SCRIPT_COMMAND_SET_COMMAND_STATE (88)
        {
            uint32 commandState;                            // datalong
        } setCommandState;

        struct                                              // SCRIPT_COMMAND_PLAY_CUSTOM_ANIM (89)
        {
            uint32 animId;                                  // datalong
        } playCustomAnim;

        struct                                              // SCRIPT_COMMAND_LOAD_CREATURE_SPAWN (91)
        {
            uint32 dbGuid;                                  // datalong
            uint32 withGroup;                               // datalong2
        } loadCreature;

        struct                                              // SCRIPT_COMMAND_START_SCRIPT_ON_ZONE (92)
        {
            uint32 scriptId;                                // datalong
            uint32 zoneId;                                  // datalong2
        } startScriptOnZone;

        struct                                              // SCRIPT_COMMAND_TAKE_MONEY (93)
        {
            uint32 amount;                                  // datalong
        } takeMoney;

        struct                                              // SCRIPT_COMMAND_SET_HEALTH (94)
        {
            uint32 amount;                                  // datalong (with SET_HEALTH_FROM_TARGET_DATA, the target's object data index)
            uint32 mode;                                    // datalong2
            uint32 keepPercent;                             // datalong3
            uint32 power;                                   // datalong4, eSetHealthPowers
            uint32 unused;                                  // data_flags
            int32 allowZero;                                // dataint: 1 = SET_HEALTH_VALUE with amount 0 sets health 0 on a Creature
        } setHealth;

        struct                                              // SCRIPT_COMMAND_UNIT_STATE (95)
        {
            uint32 add;                                     // datalong
            uint32 mask;                                    // datalong2: the bits are past what datalong
                                                            // (mediumint) holds, as MODIFY_FLAGS's are
        } unitState;

        struct                                              // SCRIPT_COMMAND_SET_WEATHER (96)
        {
            uint32 type;                                    // datalong, WeatherType
            uint32 grade;                                   // datalong2, hundredths
            uint32 permanent;                               // datalong3
        } setWeather;

        struct                                              // SCRIPT_COMMAND_MODIFY_REPUTATION (97)
        {
            uint32 factionId;                               // datalong
            uint32 scope;                                   // datalong2, eModifyReputationScope
            uint32 noSpillover;                             // datalong3
            uint32 unused;                                  // datalong4
            uint32 dataFlags;                               // data_flags
            int32 amount;                                   // dataint
        } modifyReputation;

        struct                                              // SCRIPT_COMMAND_THREAT_STORE (98)
        {
            uint32 mode;                                    // datalong, eThreatStoreModes
            uint32 slot;                                    // datalong2
            uint32 flags;                                   // datalong3, eThreatStoreFlags
        } threatStore;

        // one fenced block per group for the structs of its commands (docs/script-table-groups.md)
        // ---- group: A22/A23 (reserved ids) ---- begin
        // the ScriptInfo union structs of the commands 160-165 go here (struct // SCRIPT_COMMAND_..., one per command)
        struct                                              // SCRIPT_COMMAND_ATTACK_STATE_UPDATE (160)
        {
            uint32 hitInfo;                                 // datalong, HitInfo flags
            uint32 victimState;                             // datalong2, VictimState
            uint32 unused1;                                 // datalong3
            uint32 unused2;                                 // datalong4
            uint32 unused3;                                 // data_flags
            int32  damage;                                  // dataint
        } attackStateUpdate;

        // ---- group: A22/A23 (reserved ids) ---- end

        // ---- group: C'Thun (B3xx) ---- begin
        // the ScriptInfo union structs of the commands 166-174 go here (struct // SCRIPT_COMMAND_..., one per command)
        // ---- group: C'Thun (B3xx) ---- end

        // ---- group: AQ20 (B3xx) ---- begin
        // the ScriptInfo union structs of the commands 175-183 go here (struct // SCRIPT_COMMAND_..., one per command)
        // ---- group: AQ20 (B3xx) ---- end

        // ---- group: spare1 ---- begin
        // the ScriptInfo union structs of the commands 184-191 go here (struct // SCRIPT_COMMAND_..., one per command)
        struct                                              // SCRIPT_COMMAND_RESET_SKILL (184)
        {
            uint32 skillId;                                 // datalong
            uint32 flags;                                   // datalong2, eResetSkillFlags
            uint32 restoreDelayMs;                          // datalong3
            uint32 unused1;                                 // datalong4
            uint32 unused2;                                 // data_flags
            int32  learnSpell[4];                           // dataint-dataint4
        } resetSkill;

        struct                                              // SCRIPT_COMMAND_RESET_QUEST (185)
        {
            uint32 questId;                                 // datalong
        } resetQuest;

        struct                                              // SCRIPT_COMMAND_SEND_GOSSIP_MENU (186)
        {
            uint32 menuId;                                  // datalong
        } sendGossipMenu;

        struct                                              // SCRIPT_COMMAND_UNIT_LIST (188)
        {
            uint32 action;                                  // datalong, eUnitListAction
            uint32 listIndex;                               // datalong2, 0 to Creature::MAX_SCRIPT_UNIT_LISTS - 1
        } unitList;

        struct                                              // SCRIPT_COMMAND_SET_ATTACK_TIMER (189)
        {
            uint32 timeMs;                                  // datalong
            uint32 hand;                                    // datalong2, 0 BASE_ATTACK, 1 OFF_ATTACK
        } setAttackTimer;
        // ---- group: spare1 ---- end

        // ---- group: spare2 ---- begin
        // the ScriptInfo union structs of the commands 192-199 go here (struct // SCRIPT_COMMAND_..., one per command)
        // ---- group: spare2 ---- end

        struct
        {
            uint32 data[9];
        } raw;
    };

    uint32 target_param1;
    uint32 target_param2;
    uint8 target_type;
    uint8 trace_table;                                      // the table the row was loaded from (ServerTrace::TableOf), 0 = built in C++
    uint16 trace_step;                                      // the row's position in its script, from 0

    float x;
    float y;
    float z;
    float o;

    TwScriptInfo() : id(0), delay(0), command(0), condition(0), target_param1(0), target_param2(0), target_type(0),
        trace_table(0), trace_step(0),
        x(0), y(0), z(0), o(0)
    {
        memset(raw.data, 0, sizeof(raw.data));
    }

    // helpers
    uint32 GetGOGuid() const
    {
        switch(command)
        {
            case SCRIPT_COMMAND_RESPAWN_GAMEOBJECT: return respawnGo.goGuid;
            case SCRIPT_COMMAND_DESPAWN_GAMEOBJECT: return despawnGo.goGuid;
            case SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN: return loadGo.goGuid;
            case SCRIPT_COMMAND_OPEN_DOOR: return openDoor.goGuid;
            case SCRIPT_COMMAND_CLOSE_DOOR: return closeDoor.goGuid;
            default: return 0;
        }
    }
};
