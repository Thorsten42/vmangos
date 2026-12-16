/* Copyright (C) 2006 - 2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
* This program is free software licensed under GPL version 2
* Please see the included DOCS/LICENSE.TXT for more information */

#ifndef SC_PRECOMPILED_H
#define SC_PRECOMPILED_H

#include "Mail.h"
#include "ScriptMgr.h"
#include "Object.h"
#include "ObjectMgr.h"
#include "Unit.h"
#include "Spell.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "GameEventMgr.h"
#include "ScriptedAI.h"
#include "ScriptedPetAI.h"
#include "ScriptedGameObject.h"
#include "ScriptedFollowerAI.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "GridSearchers.h"
#include "ScriptedInstance.h"
#include "SpellAuras.h"
#include "TemporarySummon.h"
#include "NullCreatureAI.h"
#include "BattleGroundAV.h"
#include "World.h"
#include "Weather.h"
#include "TotemAI.h"
#include "Utilities/Random.h"
#include "Utilities/EventMap.h"
#include "Chat.h"
#include "Group.h"

// Tortoise module compatibility: names the Tortoise core spells differently (shared, so the 105 modules stay untouched).
using CanCastResult = SpellCastResult;
#define UNIT_STAT_STUNNED UNIT_STATE_STUNNED
#define UNIT_STAT_ROOT UNIT_STATE_ROOT
#define UNIT_FLAG_DISABLE_MOVE UNIT_FLAG_REMOVE_CLIENT_CONTROL
#define UNIT_VIRTUAL_ITEM_DISPLAY UNIT_VIRTUAL_ITEM_SLOT_DISPLAY
#define UNIT_STAT_ISOLATED UNIT_STATE_ISOLATED
#define UNIT_STAT_POSSESSED UNIT_STATE_POSSESSED
#define UNIT_STAT_DISTRACTED UNIT_STATE_DISTRACTED
#define UNIT_STAT_CONFUSED UNIT_STATE_CONFUSED
#define UNIT_STAT_FLEEING UNIT_STATE_FLEEING
#define UNIT_STAT_FEIGN_DEATH UNIT_STATE_FEIGN_DEATH
#define UNIT_STAT_CHASE UNIT_STATE_CHASE
#define UNIT_STAT_FOLLOW UNIT_STATE_FOLLOW
#define UNIT_STAT_ROAMING UNIT_STATE_ROAMING
#define UNIT_STAT_MELEE_ATTACKING UNIT_STATE_MELEE_ATTACKING
#define UNIT_STAT_TAXI_FLIGHT UNIT_STATE_TAXI_FLIGHT
#define UNIT_STAT_NO_KILL_REWARD UNIT_STATE_NO_KILL_REWARD
#define UNIT_STAT_IGNORE_PATHFINDING UNIT_STATE_IGNORE_PATHFINDING
#define UNIT_STAT_RUNNING UNIT_STATE_RUNNING
#define UNIT_STAT_PENDING_STUNNED UNIT_STATE_PENDING_STUNNED
#define UNIT_STAT_ALLOW_INCOMPLETE_PATH UNIT_STATE_ALLOW_INCOMPLETE_PATH
#define UNIT_STAT_CAN_NOT_MOVE UNIT_STATE_CAN_NOT_MOVE
#define UNIT_STAT_CAN_NOT_REACT UNIT_STATE_CAN_NOT_REACT

#endif
