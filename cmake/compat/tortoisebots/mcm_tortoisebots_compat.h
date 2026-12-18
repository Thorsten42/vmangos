#pragma once
// Force-included before every translation unit of the TortoiseBots module.
// Maps names the module uses onto what this core provides. Adds nothing that
// would pretend to implement a feature the core does not have.

#include "mcm_tortoisebots_members.h"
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
#define AREA_FLAG_CAPITAL                       AREA_FLAG_LINKED_CHAT    // 0x100, the main capital city flag; 0x8 is the slave capital flag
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
constexpr NPCFlags UNIT_NPC_FLAG_OUTDOORPVP                = static_cast<NPCFlags>(0x20000000);
constexpr AuraType SPELL_AURA_MOD_ATTACK_AND_SPELL_RANGE   = static_cast<AuraType>(207);

// ---- hardcore and challenge modes: forwarded to mod-hardcore and mod-challenge-modes (their API headers) ----
#include "../../../modules/mod-hardcore/src/mod_hardcore_api.h"
#include "../../../modules/mod-challenge-modes/src/mod_challenge_modes_api.h"

constexpr uint8 HARDCORE_MODE_STATUS_NONE     = mod_hardcore::HARDCORE_STATUS_NONE;
constexpr uint8 HARDCORE_MODE_STATUS_ALIVE    = mod_hardcore::HARDCORE_STATUS_ALIVE;
constexpr uint8 HARDCORE_MODE_STATUS_IMMORTAL = mod_hardcore::HARDCORE_STATUS_IMMORTAL;
constexpr uint8 HARDCORE_MODE_STATUS_DEAD     = mod_hardcore::HARDCORE_STATUS_DEAD;
constexpr uint8 HARDCORE_MODE_STATUS_HC60     = mod_hardcore::HARDCORE_STATUS_INFERNO;

// PlayerCacheData has no hardcore status of its own here: the status is mod-hardcore's, found by character guid.
#define uiHardcoreStatus McmTbHardcoreStatus()

inline uint8 PlayerCacheData::McmTbHardcoreStatus() const { return mod_hardcore::GetStatusByGuid(uiGuid); }
inline bool Player::HasChallenge(uint32 challenge) const { return ::HasChallenge(this, static_cast<Challenges>(challenge)); }
inline bool Player::IsHardcore() const { return mod_hardcore::IsHardcore(this); }

// ---- PLAYER_EXTRA_GM_DISABLE_SOCIAL: a bit of Player extra flags (persisted per character) that neither this
// core (0x1-0x200, 0x400 city protector, 0x1000 reserved for modules) nor the Tortoise core (0x1-0x400 social,
// 0x800 transferred, 0x1000 hardcore chat off) uses, so a migrated character never carries it by accident.
// The core does not act on it; the module keeps it on its own bots.
constexpr uint32 PLAYER_EXTRA_GM_DISABLE_SOCIAL = 0x00002000;

// ---- names that differ ----
#define beast_family            pet_family
#define isTameable              IsTameable
#define unit_flags              unit_flags_residual      // the static flags of the template are not one word here
#define DestItemId              McmTbDestItemId()
#define Name1                   McmTbName1()
#define PublicNote              Pnote
#define m_InstanceValid         McmTbInstanceValid()
#define watching_cinematic_entry McmTbWatchingCinematic()
#define m_modMeleeHitChance     McmTbModMeleeHitChance()
#define m_modRangedHitChance    McmTbModRangedHitChance()
#define PLAYER_FIELD_LIFETIME_HONORABLE_KILLS PLAYER_FIELD_LIFETIME_HONORBALE_KILLS
#define SPELL_ATTR_OUTDOORS_ONLY SPELL_ATTR_ONLY_OUTDOORS
#define MAP_DEEPRUN_TRAM        McmTbMapDeeprunTram
#define _Bank                   McmTbBank()
#define opponent                McmTbOpponent()
#define PlayerTeam              playerTeam
#define Buff_Entries            g_buffEntries
// custom spell flags of the mount-speed rows: this core's spell rows do not carry them, so they never match
constexpr uint32 SPELL_CUSTOM_MOUNT_SPEED_100 = 0;
constexpr uint32 SPELL_CUSTOM_IGNORE_RIDING_SKILL_MOUNT_SPEED = 0;
// this core has no instance-bind flag on the creature template; the flag never matches
constexpr CreatureFlagsExtra McmTbNoCreatureFlag = static_cast<CreatureFlagsExtra>(0);
#undef CREATURE_FLAG_EXTRA_INSTANCE_BIND
#define CREATURE_FLAG_EXTRA_INSTANCE_BIND McmTbNoCreatureFlag

constexpr BattleGroundTypeId BATTLEGROUND_BR = static_cast<BattleGroundTypeId>(4);
constexpr BattleGroundTypeId BATTLEGROUND_SV = static_cast<BattleGroundTypeId>(5);

// a config file's value read as the text type of the other core's config
typedef std::string ACE_TString;

// GetClassName is a Windows API macro too; the module means the class names of the data
#ifdef GetClassName
#undef GetClassName
#endif
inline char const* GetClassName(uint8 classId, uint8 locale) { return GetUnitClassName(classId, locale); }

// case-blind search of the module's own, called with an item name: an exact overload so the name's two ways
// to convert (char const*, std::string) do not tie
char* strstri(char const* haystack, char const* needle);
inline char* strstri(McmTbCName const& haystack, char const* needle) { return strstri(haystack.c_str(), needle); }
inline char* strstri(McmTbCName const& haystack, std::string const& needle) { return strstri(haystack.c_str(), needle.c_str()); }
inline char* strstri(char const* haystack, McmTbCName const& needle) { return strstri(haystack, needle.c_str()); }

// ---- members declared at the core's hooks (mcm_tortoisebots_members.h) ----
#include "ObjectMgr.h"
#include "Objects/Creature.h"
#include "Objects/DynamicObject.h"
#include "Battlegrounds/BattleGround.h"
#include "Battlegrounds/BattleGroundMgr.h"
#include "Guild/Guild.h"
#include "Chat/Chat.h"
#include "Conditions.h"
#include "ReputationMgr.h"
#include "AuctionHouse/AuctionHouseMgr.h"
#include "Database/DBCStores.h"
#include "Opcodes.h"

inline void Player::SendAddonMessage(std::string prefix, std::string message)
{
    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, (prefix + "\t" + message).c_str(), Language(LANG_ADDON),
        GetChatTag(), GetObjectGuid(), GetName());
    GetSession()->SendPacket(&data);
}

inline void Unit::SendPlaySpellVisual(uint32 visualId) const
{
    WorldPacket data(SMSG_PLAY_SPELL_VISUAL, 12);
    data << GetObjectGuid() << visualId;
    const_cast<Unit*>(this)->SendMessageToSet(&data, true);
}

// the hit chance the character's auras add, as the other core keeps it in a member
inline float Player::McmTbModMeleeHitChance() const { return GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE); }
inline float Player::McmTbModRangedHitChance() const { return GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE); }

inline bool Unit::isVisibleFor(Player const* viewer, WorldObject const* viewPoint) const { return IsVisibleForInState(viewer, viewPoint, false); }

inline bool Unit::IsTargetable(bool /*forAttack*/, bool /*isAttackerPlayer*/, bool /*forAoE*/, bool checkAlive) const
{
    if (checkAlive && !IsAlive())
        return false;
    return !(GetUInt32Value(UNIT_FIELD_FLAGS) & (UNIT_FLAG_NON_ATTACKABLE_2 | UNIT_FLAG_NOT_SELECTABLE));
}

// seconds left of a spell's own cooldown, 0 when it is ready
inline time_t Unit::GetSpellCooldownDelay(uint32 spellId) const
{
    CooldownContainer const& cooldowns = GetCooldownMap();
    auto itr = cooldowns.FindBySpellId(spellId);
    TimePoint expire;
    if (itr == cooldowns.end() || !itr->second->GetSpellCDExpireTime(expire))
        return 0;
    TimePoint const now = World::GetCurrentClockTime();
    return expire > now ? time_t(std::chrono::duration_cast<std::chrono::seconds>(expire - now).count()) + 1 : 0;
}

inline Item* Item::CreateItem(uint32 item, uint32 count, Player const* player)
{
    return CreateItem(item, count, player ? player->GetObjectGuid() : ObjectGuid());
}

template <typename ConditionSourceT>
inline bool ObjectMgr::IsConditionSatisfied(uint32 conditionId, WorldObject const* target, Map const* map,
    WorldObject const* source, ConditionSourceT conditionSource) const
{
    return ::IsConditionSatisfied(conditionId, target, map, source, conditionSource);
}

inline uint32 ScriptMgr::GetAreaTriggerScriptId(uint32 triggerId) const
{
    AreaTriggerEntry const* entry = sObjectMgr.GetAreaTrigger(triggerId);
    return entry ? entry->script_name : 0;
}

inline SkillRaceClassInfoEntry const* SpellMgr::GetSkillRaceClassInfo(uint32 skillId, uint32 race, uint32 playerClass) const
{
    auto bounds = GetSkillRaceClassInfoMapBounds(skillId);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
    {
        SkillRaceClassInfoEntry const* entry = itr->second;
        if ((!entry->raceMask || (entry->raceMask & (1u << (race - 1)))) &&
            (!entry->classMask || (entry->classMask & (1u << (playerClass - 1)))))
            return entry;
    }
    return nullptr;
}

inline bool ReputationMgr::IsAtWar(FactionEntry const* factionEntry) const
{
    FactionState const* state = factionEntry ? GetState(factionEntry) : nullptr;
    return state && (state->Flags & FACTION_FLAG_AT_WAR);
}

inline void WorldSession::SendAuctionOutbiddedMail(AuctionEntry* auction)
{
    SendAuctionOutbiddedMail(auction, auction->bidder, auction->bid);
}

// the core's queue lives on the queue's own thread; the world thread does not read it, so nobody counts as queued
inline bool LFGMgr::IsPlayerInQueue(ObjectGuid const&) const { return false; }

// the duel opponent as the other core keeps it: a guid that also answers "is there one"
struct McmTbDuelGuid : ObjectGuid
{
    McmTbDuelGuid(ObjectGuid guid) : ObjectGuid(guid) {}
    explicit operator bool() const { return !IsEmpty(); }
};
#undef opponent
inline McmTbDuelGuid DuelInfo::McmTbOpponent() const { return McmTbDuelGuid(opponent ? opponent->GetObjectGuid() : ObjectGuid()); }
#define opponent McmTbOpponent()

inline uint32 Creature::GetLootId() const { return GetCreatureInfo() ? GetCreatureInfo()->loot_id : 0; }

inline void BattleGround::FillInitialWorldStates(WorldPacket& data, uint32& count)
{
    std::vector<std::pair<uint32, int32>> states;
    FillInitialWorldStates(states);
    for (auto const& state : states)
        data << state.first << state.second;
    count += uint32(states.size());
}

inline void ObjectMgr::GetPlayerDataForAccount(uint32 accountId, std::vector<PlayerCacheData*>& out) const
{
    std::vector<PlayerCacheData const*> found;
    GetPlayerDataForAccount(accountId, found);
    for (PlayerCacheData const* data : found)
        out.push_back(const_cast<PlayerCacheData*>(data));
}

// std::max of an int and the float of an aura amount
namespace std
{
inline float max(int a, float b) { return b < static_cast<float>(a) ? static_cast<float>(a) : b; }
}

// the one query-result guard of the module is a second owner of a result that is already owned
#define results_guard(x)        results_guard = nullptr

// ---- MANGOS_ASSERT used with or without a closing semicolon ----
#undef MANGOS_ASSERT
#define MANGOS_ASSERT(condition) if (!(condition)) { MaNGOS::Errors::PrintStacktraceAndThrow(__FILE__, __LINE__, __FUNCTION__, #condition); }

// ---- creatures a unit searches for in range, as the other core names the check ----
namespace MaNGOS
{
class AllCreaturesInRange
{
public:
    AllCreaturesInRange(WorldObject const* object, float maxRange) : m_object(object), m_range(maxRange) {}
    bool operator()(Unit* unit) { return m_object->IsWithinDist(unit, m_range, false); }
private:
    WorldObject const* m_object;
    float m_range;
};
}

// ---- typed packet handlers and queueing from plain packets ----
#ifndef countof
#define countof(a) (sizeof(a) / sizeof((a)[0]))
#endif
#include "mcm_tortoisebots_packet_facade.h"
