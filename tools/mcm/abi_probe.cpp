// MCM ABI probe: one translation unit that includes everything a module sees, so the compiler's own class-layout report
// (MSVC /d1reportAllClassLayout, clang -Xclang -fdump-record-layouts -fdump-vtable-layouts) covers the classes the layout
// gate watches. It is never linked or run. abi_dump.py compiles it and filters the report to MCM_ABI_STRICT_LIST /
// MCM_ABI_LOOSE_LIST plus the extra classes below.
#include "Mcm/abi_layout.h"
#include "ScriptedAI.h"
#include "DynamicObject.h"
#include "Corpse.h"
#include "Pet.h"
#include "TemporarySummon.h"
#include "Totem.h"
#include "Group.h"
#include "Item.h"
#include "CreatureEventAI.h"
#include "AbilityTimer.h"
#include "EventMap.h"
#include "ObjectMgr.h"
#include "Conditions.h"
#include "CreatureGroups.h"
#include "Threat/ThreatManager.h"
#include "Server/WorldPacket.h"
#include "Objects/MovementInfo.h"
#include "Maps/Map.h"

// classes that are not in the fingerprint lists but that modules derive from or read through inline code
#define MCM_ABI_EXTRA_LIST(X) \
    X(WorldObject) X(Item) X(DynamicObject) X(Corpse) X(Pet) X(TemporarySummon) X(Totem) X(Group) \
    X(ThreatManager) X(MotionMaster) X(Aura) X(SpellCastTargets) X(SpellScript) X(AuraScript) \
    X(CreatureEventAI) X(CreatureEventAI_Event) X(CreatureEventAIHolder) X(CreatureData) X(CreatureDataAddon) X(GameObjectInfo) X(GameObjectData) \
    X(ItemPrototype) X(MapEntry) X(AreaTriggerEntry) X(FactionEntry) X(PlayerCacheData) X(Quest) X(CreatureGroup) X(HostileReference) \
    X(AbilityTimer) X(EventMap) X(WorldPacket) X(MovementInfo) X(ScriptedEvent) X(ConditionEntry)

// every class is named by sizeof, so it must be complete here and the compiler reports it
#define MCM_ABI_USE(T) + sizeof(T)
extern "C" unsigned long long const mcm_abi_probe_sum =
    0 MCM_ABI_STRICT_LIST(MCM_ABI_USE) MCM_ABI_LOOSE_LIST(MCM_ABI_USE) MCM_ABI_EXTRA_LIST(MCM_ABI_USE);
