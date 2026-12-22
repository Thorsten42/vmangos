// MCM: the ABI fingerprints. Header-only and inline on purpose: the core and every module compile this
// from the headers each of them really saw, so the numbers are the layouts each side was built with, and the core exports
// nothing for the check. Include it in a .cpp that already has the game headers (McmAbi.cpp, DynamicModules.cpp, the
// generated module loader).
//
//   McmAbiStrict(): sizeof (and the reserved-block offset) of every class whose change breaks a module: the base classes of
//                   the script hierarchies and the structs modules read or fill.
//   (classes that may grow at the tail are not in any runtime value: their reserved block is the tail. The offline layout
//   dump and abi_diff.py still watch them, list MCM_ABI_LOOSE_LIST.)
//   McmToolchainTag(): the compiler/STL/CRT line. Different tag = different binary interface, whatever the layouts say.
//
// The runtime hash is a tripwire: the full truth is the layout dump of the gate (tools/mcm/abi_probe.cpp, abi_diff.py).
// The rows layer is not in any value: the profiles are identical by the ABI invariant.
#ifndef MANGOS_MCM_ABI_LAYOUT_H
#define MANGOS_MCM_ABI_LAYOUT_H

#include "McmModuleInfo.h"
#include "Object.h"
#include "Unit.h"
#include "Creature.h"
#include "Player.h"
#include "GameObject.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "ScriptObjects.h"
#include "InstanceData.h"
#include "CreatureAI.h"
#include "GameObjectAI.h"
#include "ScriptedInstance.h"
#include "ScriptedAI.h"
#include "Spells/Spell.h"
#include "Spells/SpellAuras.h"
#include "Chat.h"
#include "AI/CreatureEventAI.h"
#include "AI/AbilityTimer.h"
#include "Utilities/EventMap.h"
#include "ObjectMgr.h"
#include "LootMgr.h"
#include "CreatureGroups.h"
#include "Threat/ThreatManager.h"
#include "Server/WorldPacket.h"
#include "Objects/MovementInfo.h"
#include "Maps/Map.h"
#include "Database/DBCStructure.h"

#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4200 4127)
#elif defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Winvalid-offsetof"
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// The reserved block is the last member of its class: after m_mcmExt there is at most the padding of the class. If a member
// is ever added behind it, the block is no longer the tail and the one-time freeze is broken.
#define MCM_ASSERT_RESERVED_LAST(T) \
    static_assert(McmReservedAccess::ExtOffset<T>() + sizeof(void*) + alignof(T) > sizeof(T), #T ": MCM_RESERVED_BLOCK must be the last member"); \
    static_assert(McmReservedAccess::ReservedOffset<T>() + sizeof(std::uint64_t) * 4 == McmReservedAccess::ExtOffset<T>(), #T ": reserved words and pointer are one block")

MCM_ASSERT_RESERVED_LAST(WorldObject);
MCM_ASSERT_RESERVED_LAST(Unit);
MCM_ASSERT_RESERVED_LAST(Creature);
MCM_ASSERT_RESERVED_LAST(Player);
MCM_ASSERT_RESERVED_LAST(GameObject);
MCM_ASSERT_RESERVED_LAST(Map);

namespace mcm_abi_detail
{
    constexpr void MixStr(std::uint64_t& h, char const* s)
    {
        for (; *s; ++s)
        {
            h ^= static_cast<unsigned char>(*s);
            h *= 1099511628211ull;
        }
        h ^= 0xFFu;                                 // end of string
        h *= 1099511628211ull;
    }

    constexpr void Mix(std::uint64_t& h, std::uint64_t v)
    {
        for (int i = 0; i < 8; ++i)
        {
            h ^= (v >> (i * 8)) & 0xFFu;
            h *= 1099511628211ull;                  // FNV-1a 64
        }
    }
}

// Strict or loose (the rule): STRICT = the DBC-style entries (AreaTriggerEntry, MapEntry, FactionEntry) and the runtime/engine structs
// that no database column feeds (the EventAI classes, EventMap, WorldPacket, CreatureGroup, HostileReference, MovementInfo,
// AbilityTimer, ScriptedEvent, PlayerCacheData): any size change is a break and is part of the runtime hash. LOOSE (tail growth
// allowed, offline dump only, MCM_ABI_EXTRA_LIST in tools/mcm/abi_probe.cpp) = the template/data structs fed from our DB schema
// where a parity port may add a column: Quest, ItemPrototype, GameObjectInfo, GameObjectData, CreatureData, CreatureDataAddon,
// ConditionEntry. Until the mcm-api-1.0 tag a baseline correction is a MINOR with a regenerated dump and an all-modules rebuild.
// Names the classes in the order they are hashed; the order is part of the contract.
#define MCM_ABI_STRICT_LIST(X) \
    X(ObjectGuid) X(Object) X(WorldObject) X(Unit) X(ZoneScript) X(InstanceData) X(ScriptedInstance) \
    X(CreatureAI) X(ScriptedAI) X(GameObjectAI) X(SpellScript) X(AuraScript) X(Script) X(ScriptInfo) \
    X(ChatHandler) X(SpellEntry) X(CreatureInfo) \
    X(AreaTriggerEntry) X(MapEntry) X(FactionEntry) X(CreatureEventAI) X(CreatureEventAI_Event) X(CreatureEventAIHolder) \
    X(EventMap) X(WorldPacket) X(CreatureGroup) X(HostileReference) X(MovementInfo) X(AbilityTimer) X(ScriptedEvent) X(PlayerCacheData) \
    X(LootStoreItem) X(LootItem) X(LootTemplate)
#define MCM_ABI_LOOSE_LIST(X) \
    X(Map) X(Creature) X(Player) X(GameObject) X(Spell) X(Aura) X(SpellAuraHolder) X(ScriptMgr)

// The hook enums: every name and its value, in order. Insert, remove, rename or reorder one and the hash changes.
// The script families: the size of every class a module derives from (a virtual added to one changes its size).
#define MCM_SCRIPT_FAMILY_LIST(X)     X(ScriptObject) X(WorldScript) X(PlayerScript) X(CreatureScript) X(GameObjectScript) X(ItemScript) X(SpellScriptLoader)     X(AreaTriggerScript) X(CommandScript) X(ModuleScript) X(AccountScript) X(AllCommandScript) X(AllMapScript) X(WorldMapScript)     X(InstanceMapScript) X(TransportScript) X(WeatherScript) X(DynamicObjectScript) X(UnitScript) X(WorldObjectScript)     X(AllCreatureScript) X(AllGameObjectScript) X(AllItemScript) X(AllSpellScript) X(DatabaseScript) X(GlobalScript)     X(ServerScript) X(MiscScript) X(FormulaScript) X(ConditionScript) X(LootScript) X(GameEventScript) X(AuctionHouseScript)     X(BattlegroundScript) X(BattlegroundMapScript) X(AllBattlegroundScript) X(GroupScript) X(GuildScript) X(MailScript)     X(MovementHandlerScript) X(OutdoorPvPScript) X(PetScript) X(TicketScript)

constexpr std::uint64_t McmHookEnumHash()
{
    std::uint64_t h = 14695981039346656037ull;
    std::uint64_t i = 0;
#define MCM_HOOK(n) mcm_abi_detail::MixStr(h, #n); mcm_abi_detail::Mix(h, i++);
    mcm_abi_detail::MixStr(h, "WorldHook");
#include "Mcm/WorldHooks.inc"
    mcm_abi_detail::Mix(h, WORLDHOOK_END);
    i = 0; mcm_abi_detail::MixStr(h, "PlayerHook");
#include "Mcm/PlayerHooks.inc"
    mcm_abi_detail::Mix(h, PLAYERHOOK_END);
    i = 0; mcm_abi_detail::MixStr(h, "UnitHook");
#include "Mcm/UnitHooks.inc"
    mcm_abi_detail::Mix(h, UNITHOOK_END);
    i = 0; mcm_abi_detail::MixStr(h, "ServerHook");
#include "Mcm/ServerHooks.inc"
    mcm_abi_detail::Mix(h, SERVERHOOK_END);
#undef MCM_HOOK
    return h;
}

constexpr std::uint64_t McmAbiStrict()
{
    std::uint64_t h = 14695981039346656037ull;
#define MCM_ABI_MIX(T) mcm_abi_detail::Mix(h, sizeof(T));
    MCM_ABI_STRICT_LIST(MCM_ABI_MIX)
#undef MCM_ABI_MIX
    // the reserved blocks of the base classes: where the block starts is part of the layout of everything derived
    mcm_abi_detail::Mix(h, McmReservedAccess::ReservedOffset<WorldObject>());
    mcm_abi_detail::Mix(h, McmReservedAccess::ReservedOffset<Unit>());
    // loot structs: modules (TortoiseBots) walk LootStoreItem vectors, read LootItem fields inline and mirror LootTemplate (its
    // private Entries and Groups) by a reinterpret_cast, so its sizeof is pinned too (LootGroup lives in the .cpp, not reachable). The bit-fields cannot be
    // offsetof-ed, so the width of the id that once was a 16-bit bit-field and the offsets of the plain members are pinned too
    // (LootItem kept its sizeof when conditionId grew, only the sizeof of the member shows it).
    mcm_abi_detail::Mix(h, sizeof(decltype(LootStoreItem::conditionId)));
    mcm_abi_detail::Mix(h, offsetof(LootStoreItem, conditionId));
    mcm_abi_detail::Mix(h, offsetof(LootStoreItem, mincountOrRef));
    mcm_abi_detail::Mix(h, sizeof(decltype(LootItem::conditionId)));
    mcm_abi_detail::Mix(h, offsetof(LootItem, conditionId));
    mcm_abi_detail::Mix(h, offsetof(LootItem, randomPropertyId));
    mcm_abi_detail::Mix(h, offsetof(LootItem, lootOwner));
    mcm_abi_detail::Mix(h, McmHookEnumHash());
#define MCM_ABI_MIX(T) mcm_abi_detail::MixStr(h, #T); mcm_abi_detail::Mix(h, sizeof(T));
    MCM_SCRIPT_FAMILY_LIST(MCM_ABI_MIX)
#undef MCM_ABI_MIX
    mcm_abi_detail::Mix(h, MCM_API_MAJOR);
    return h;
}

#if defined(_MSC_VER)
#  pragma warning(pop)
#elif defined(__clang__)
#  pragma clang diagnostic pop
#elif defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif

#define MCM_STR_(x) #x
#define MCM_STR(x) MCM_STR_(x)

#if defined(_MSC_VER)
#  define MCM_TC_COMPILER "msvc-v14x"
#elif defined(__clang__)
#  define MCM_TC_COMPILER "clang"
#elif defined(__GNUC__)
#  define MCM_TC_COMPILER "gcc"
#else
#  define MCM_TC_COMPILER "cc"
#endif

#if defined(_MSC_VER)
#  if defined(_ITERATOR_DEBUG_LEVEL)
#    define MCM_TC_IDL "-idl" MCM_STR(_ITERATOR_DEBUG_LEVEL)
#  else
#    define MCM_TC_IDL "-idl?"
#  endif
#  if defined(_DLL)
#    ifdef _DEBUG
#      define MCM_TC_CRT "-mdd"
#    else
#      define MCM_TC_CRT "-md"
#    endif
#  else
#    define MCM_TC_CRT "-mt"
#  endif
#elif defined(_GLIBCXX_USE_CXX11_ABI)
#  define MCM_TC_IDL "-cxx11abi" MCM_STR(_GLIBCXX_USE_CXX11_ABI)
#  define MCM_TC_CRT ""
#else
#  define MCM_TC_IDL ""
#  define MCM_TC_CRT ""
#endif

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
#  define MCM_TC_PTR "-x64"
#else
#  define MCM_TC_PTR "-x86"
#endif

#ifdef ENABLE_ELUNA
#  define MCM_TC_ELUNA "-eluna1"
#else
#  define MCM_TC_ELUNA "-eluna0"
#endif

#ifdef NDEBUG
#  define MCM_TC_CONFIG "-rel"
#else
#  define MCM_TC_CONFIG "-dbg"
#endif

// The client build the headers were compiled for: SUPPORTED_CLIENT_BUILD selects whole layouts (183 #if in the headers).
#define MCM_TC_CLIENT "-cb" MCM_STR(SUPPORTED_CLIENT_BUILD)

#define MCM_TOOLCHAIN_TAG MCM_TC_COMPILER MCM_TC_PTR MCM_TC_CRT MCM_TC_IDL MCM_TC_ELUNA MCM_TC_CLIENT MCM_TC_CONFIG

inline char const* McmToolchainTag()
{
    return MCM_TOOLCHAIN_TAG;
}

#endif
