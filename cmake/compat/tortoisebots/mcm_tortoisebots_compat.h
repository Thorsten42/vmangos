#pragma once
// Force-included before every translation unit of the TortoiseBots module.
// Maps names the module uses onto what this core provides. Adds nothing that
// would pretend to implement a feature the core does not have.

#include "Common.h"
#include "Server/WorldSocket.h"
#include "Objects/Item.h"
#include "Objects/Bag.h"
#include "Objects/Unit.h"
#include "Objects/Player.h"
#include "Spells/SpellDefines.h"
#include "LFG/LFGDefines.h"
#include "LFG/LFGMgr.h"
#include "LFG/LFGQueue.h"
#include "Group/Group.h"
#include "Maps/Map.h"
#include "Transports/Transport.h"
#include "Transports/TransportMgr.h"
#include "ObjectAccessor.h"
#include "Objects/TradeData.h"
#include "Movement/spline/MoveSpline.h"
#include "Movement/MotionMaster.h"
#include "Utilities/Random.h"
#include "ProgressBar.h"

// ---- unit state flags (UNIT_STAT_* are UNIT_STATE_* here) ----
#define UNIT_STAT_CAN_NOT_REACT                 UNIT_STATE_CAN_NOT_REACT
#define UNIT_STAT_CAN_NOT_REACT_OR_LOST_CONTROL UNIT_STATE_CAN_NOT_REACT_OR_LOST_CONTROL
#define UNIT_STAT_CHASE                         UNIT_STATE_CHASE
#define UNIT_STAT_CONFUSED                      UNIT_STATE_CONFUSED
#define UNIT_STAT_FEIGN_DEATH                   UNIT_STATE_FEIGN_DEATH
#define UNIT_STAT_FLEEING                       UNIT_STATE_FLEEING
#define UNIT_STAT_FOLLOW                        UNIT_STATE_FOLLOW
#define UNIT_STAT_IGNORE_PATHFINDING            UNIT_STATE_IGNORE_PATHFINDING
#define UNIT_STAT_MELEE_ATTACKING               UNIT_STATE_MELEE_ATTACKING
#define UNIT_STAT_NO_FREE_MOVE                  UNIT_STATE_NO_FREE_MOVE
#define UNIT_STAT_PENDING_STUNNED               UNIT_STATE_PENDING_STUNNED
#define UNIT_STAT_ROOT                          UNIT_STATE_ROOT
#define UNIT_STAT_STUNNED                       UNIT_STATE_STUNNED

// ---- area / spell attribute names ----
#define AREA_FLAG_CAPITAL                       AREA_FLAG_ALLOW_TRADE_CHANNEL
#define AREA_FLAG_DUEL                          AREA_FLAG_ALLOW_DUELING
#define SPELL_ATTR_RANGED                       SPELL_ATTR_USES_RANGED_SLOT
#define SPELL_ATTR_CASTABLE_WHILE_MOUNTED       SPELL_ATTR_ALLOW_WHILE_MOUNTED
#define SPELL_ATTR_EX2_IGNORE_LOS               SPELL_ATTR_EX2_IGNORE_LINE_OF_SIGHT
#define SPELL_ATTR_ON_NEXT_SWING_1              SPELL_ATTR_ON_NEXT_SWING_NO_DAMAGE
#define SPELL_ATTR_ON_NEXT_SWING_2              SPELL_ATTR_ON_NEXT_SWING
#define SPELL_ATTR_EX2_AUTOREPEAT_FLAG          SPELL_ATTR_EX2_AUTO_REPEAT

// ---- role names of the module's group-finder vocabulary, on top of the core's role enums ----
typedef LfgRoles        ClassRoles;
typedef LfgRolePriority RolesPriority;
constexpr LfgRoles LFG_ROLE_NONE   = PLAYER_ROLE_NONE;
constexpr LfgRoles LFG_ROLE_TANK   = PLAYER_ROLE_TANK;
constexpr LfgRoles LFG_ROLE_HEALER = PLAYER_ROLE_HEALER;
constexpr LfgRoles LFG_ROLE_DPS    = PLAYER_ROLE_DAMAGE;

// ---- names the module's own shim defines for itself, while the core already owns them.
// The core headers above are already read, so only the module's later text is renamed;
// the module's definitions then sit beside the core's instead of redefining them.
#define Transport               GenericTransport
#define BarGoLink               McmTbShimBarGoLink
#define GetApplicationStartTime McmTbShimGetApplicationStartTime
#define LfgRoles                McmTbShimLfgRoles
#define LfgRolePriority         McmTbShimLfgRolePriority

// ---- constants the module uses that this core does not name; values as in the data the module reads ----
constexpr int      ITEM_SPELLTRIGGER_ON_NO_DELAY_USE       = 5;          // item spell without an equip cooldown
constexpr uint32   AREA_FLAG_SLAVE_CAPITAL                 = 0x00000008;
constexpr uint32   AREA_FLAG_CITY                          = 0x00000200;
constexpr uint32   AURA_INTERRUPT_FLAG_NOT_SEATED          = 0x00040000; // removed by standing up
constexpr uint32   TARGET_FLAG_UNK1                        = 0x00004000; // opening object/lock
constexpr uint32   CREATURE_FLAG_EXTRA_INSTANCE_BIND       = 0x00000001; // killing it binds players to the raid
constexpr uint32   SPELL_ATTR_TRADESPELL                   = 0x00000020;
constexpr uint32   SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY  = 0x00008000;
constexpr uint32   SPELL_ATTR_EX2_TAME_BEAST               = 0x00010000;
constexpr uint32   PLAYER_FLAGS_SANCTUARY                  = 0x00010000;
constexpr uint32   SPELL_INTERRUPT_FLAG_INTERRUPT          = 0x04;
constexpr uint32   UNIT_NPC_FLAG_OUTDOORPVP                = 0x20000000;
constexpr AuraType SPELL_AURA_MOD_ATTACK_AND_SPELL_RANGE   = static_cast<AuraType>(207);

// ---- typed packet handlers and queueing from plain packets ----
#ifndef countof
#define countof(a) (sizeof(a) / sizeof((a)[0]))
#endif
#include "mcm_tortoisebots_packet_facade.h"
