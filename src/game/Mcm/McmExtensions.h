#ifndef MANGOS_MCM_EXTENSIONS_H
#define MANGOS_MCM_EXTENSIONS_H

// Extension points of the script engine for the MCM layer: three small registries the core consults where it has a table or a
// switch that cannot grow without changing a class layout. Ids at or above the base constants belong to MCM; the ids below them
// are the core's own and are never routed here. Registration happens at start-up (single thread), lookups afterwards are read-only.
#include "Common.h"

class Map;
class WorldObject;
class Item;
class ConditionEntry;
struct ScriptInfo;
class SpellEntry;
class Player;
class Aura;
class SpellAuraHolder;
class Unit;
class Spell;
class Creature;
class InstanceData;

#define MCM_SCRIPT_COMMAND_BASE 1000        // script command ids >= this are MCM commands, except 9999 (SCRIPT_COMMAND_DISABLED, reserved)
#define MCM_CONDITION_BASE      1000        // condition types >= this are MCM conditions

// The registries are sealed once the world has started (after every OnStartup): startup-only registrations are refused,
// while runtime-swappable registrations (McmWantHook, single-slot lookups/filters, area trigger hooks) are allowed inside a
// loading module's scope and undone on unload. A second registration of an id or occupied slot is refused; the first one stands.
void McmSealRegistries();

namespace mcm_swap
{
    void SetExtensionModuleScope(char const* moduleKey);
    bool HasRejectedRuntimeExtension(char const* moduleKey);
    bool CanUnregisterModuleExtensions(char const* moduleKey, std::string& refusal);
    void UnregisterModuleExtensions(char const* moduleKey);
    void NoteLegacyModuleOverride(char const* moduleKey);

    struct ExtensionScopeGuard
    {
        explicit ExtensionScopeGuard(char const* moduleKey) { SetExtensionModuleScope(moduleKey); }
        ~ExtensionScopeGuard() { SetExtensionModuleScope(nullptr); }
        ExtensionScopeGuard(ExtensionScopeGuard const&) = delete;
        ExtensionScopeGuard& operator=(ExtensionScopeGuard const&) = delete;
    };
}

typedef void (*McmScriptLoaderFn)();

// ---- script commands -----------------------------------------------------------------------------------------------------
typedef bool (*McmScriptCommandFn)(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target);
// load-time check of a row of this command; false = the row is refused (the function logs why)
typedef bool (*McmScriptCommandCheckFn)(ScriptInfo const& script, char const* table);

void McmRegisterScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check = nullptr);
bool McmScriptCommandKnown(uint32 id);
bool McmScriptCommandCheck(ScriptInfo const& script, char const* table);
bool McmRunScriptCommand(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target);
// A module that carries its own version of the core's script commands (the rows layer): replaces the handler of a core command id
// (id < SCRIPT_COMMAND_MAX) or claims an id between SCRIPT_COMMAND_MAX and MCM_SCRIPT_COMMAND_BASE. The same rules as the registries
// above: before the seal, the first registration of an id stands. Without a registration the core's own handler runs.
void McmOverrideScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check = nullptr);

// the override of a core command id, or nullptr (read-only after the seal; one array read on the dispatch path)
McmScriptCommandFn McmScriptCommandOverride(uint32 id);

// ---- conditions ----------------------------------------------------------------------------------------------------------
typedef bool (*McmConditionMeetsFn)(ConditionEntry const& cond, WorldObject const* target, Map const* map, WorldObject const* source);
typedef bool (*McmConditionValidFn)(ConditionEntry const& cond);

void McmRegisterCondition(int32 type, uint8 targetRequirement, McmConditionMeetsFn meets, McmConditionValidFn valid = nullptr);
bool McmConditionKnown(int32 type);
uint8 McmConditionTargetRequirement(int32 type);          // 0 (CONDITION_REQ_NONE) for an unknown type
bool McmConditionMeets(ConditionEntry const& cond, WorldObject const* target, Map const* map, WorldObject const* source);
bool McmConditionValid(ConditionEntry const& cond);

// ---- row translation -----------------------------------------------------------------------------------------------------
// A module whose rows were written for another numbering of target types, script flags and condition types (the rows layer) gets the
// row before the core validates it: it rewrites the row onto the core's own ids, or onto MCM ids registered below. One translator per
// kind; the first registration stands. Nothing here knows any module's numbering.
typedef void (*McmScriptRowTranslateFn)(char const* table, ScriptInfo& row);
typedef void (*McmConditionRowTranslateFn)(uint32 entry, ConditionEntry& cond);
void McmRegisterScriptRowTranslator(McmScriptRowTranslateFn fn);
void McmRegisterConditionRowTranslator(McmConditionRowTranslateFn fn);
void McmTranslateScriptRow(char const* table, ScriptInfo& row);          // no-op without a translator
void McmTranslateConditionRow(uint32 entry, ConditionEntry& cond);       // no-op without a translator

// ---- target types and script flags ---------------------------------------------------------------------------------------------
// target_type is a byte: ids from MCM_TARGET_TYPE_BASE up are MCM target types, resolved by the registered function.
#define MCM_TARGET_TYPE_BASE 128
typedef WorldObject* (*McmTargetResolveFn)(WorldObject* source, WorldObject* target, Map* map, uint32 param1, uint32 param2, SpellEntry const* spell);
typedef bool (*McmTargetCheckFn)(uint32 param1, uint32 param2, char const* table, uint32 tableEntry);
void McmRegisterTargetType(uint8 id, McmTargetResolveFn resolve, McmTargetCheckFn check = nullptr);
// A resolver that reads the step itself (its condition, data_flags): the step is the script row being run, or null when the target is
// found for no step. McmSetTargetStep brackets the core's target search for one step.
typedef WorldObject* (*McmTargetResolveStepFn)(WorldObject* source, WorldObject* target, Map* map, uint32 param1, uint32 param2, SpellEntry const* spell, ScriptInfo const* step);
void McmRegisterTargetTypeStep(uint8 id, McmTargetResolveStepFn resolve, McmTargetCheckFn check = nullptr);
void McmSetTargetStep(ScriptInfo const* step);
bool McmTargetTypeKnown(uint8 id);
bool McmTargetTypeCheck(uint8 id, uint32 param1, uint32 param2, char const* table, uint32 tableEntry);
WorldObject* McmResolveTargetType(uint8 id, WorldObject* source, WorldObject* target, Map* map, uint32 param1, uint32 param2, SpellEntry const* spell);
// Script flag bits (data_flags) beyond the core's own ALL_DB_SCRIPT_FLAGS that a module accepts: the loader lets them through and the
// module's commands and target types read them; the core scheduler does not act on them.
void McmRegisterScriptFlags(uint32 mask);
uint32 McmScriptFlagMask();

// ---- early module loading ------------------------------------------------------------------------------------------------------
// The tables the translators and registries serve are read before ScriptMgr::Initialize adds the modules' script objects. The host
// sets a loader that opens the dynamic modules and runs their optional McmRegisterExtensions entry; the world runs it before the
// condition table is read. Without a host loader (tools linking the game library) nothing happens.
void McmSetEarlyModuleLoader(McmScriptLoaderFn loader);
void McmRunEarlyModuleLoader();

// ---- loaders -------------------------------------------------------------------------------------------------------------
void McmRegisterScriptLoader(McmScriptLoaderFn loader);
void McmRunScriptLoaders();                               // after the core's own script tables are loaded


// ---- area triggers -------------------------------------------------------------------------------------------------------
// Called from the area trigger packet handler for a trigger the player is inside, before the core's own script of it. A module
// that carries its own area trigger tables starts them here. Several hooks may be registered; each runs.
// ---- chat channels ---------------------------------------------------------------------------------------------------------
// A module that keeps its own channel table (instead of ChatChannels.dbc) answers the core's lookups first; null = ask the dbc.
// The returned entry must stay valid for the life of the process.
struct ChatChannelsEntry;
typedef ChatChannelsEntry const* (*McmChannelLookupByIdFn)(uint32 channelId);
typedef ChatChannelsEntry const* (*McmChannelLookupByNameFn)(std::string const& name);
void McmRegisterChannelLookup(McmChannelLookupByIdFn byId, McmChannelLookupByNameFn byName);
ChatChannelsEntry const* McmChannelLookupById(uint32 channelId);
ChatChannelsEntry const* McmChannelLookupByName(std::string const& name);

// ---- visibility distance ---------------------------------------------------------------------------------------------------
// A module that gives areas their own visibility distance answers here: it gets the object and the map's distance and returns the
// distance to use. One function, registered at start-up; without one the map's distance stands.
// Spell hooks for the rows of a module, asked only where no spell script is bound to the spell (a script's own hook stands).
typedef bool (*McmSpellTargetFilterFn)(Spell const* spell, Unit const* target, uint32 effIndex);   // false: the effect skips this target
typedef float (*McmSpellDamageFn)(Spell const* spell, Unit const* target, uint32 effIndex, float damage); // the school damage of the effect
void McmRegisterSpellTargetFilter(McmSpellTargetFilterFn fn);
void McmRegisterSpellDamage(McmSpellDamageFn fn);
bool McmSpellTargetAllowed(Spell const* spell, Unit const* target, uint32 effIndex);
float McmSpellDamage(Spell const* spell, Unit const* target, uint32 effIndex, float damage);

typedef bool (*McmVisibilityFilterFn)(WorldObject const* object, Player const* viewer);
// A module may hide a Creature / GameObject from a (non-GM) player: the filter returns false to hide. One filter, registered at startup.
void McmRegisterVisibilityFilter(McmVisibilityFilterFn fn);
bool McmVisibleTo(WorldObject const* object, Player const* viewer);

typedef float (*McmVisibilityDistanceFn)(WorldObject const* object, float mapDistance);
void McmRegisterVisibilityDistance(McmVisibilityDistanceFn fn);
float McmVisibilityDistance(WorldObject const* object, float mapDistance);

typedef uint32 (*McmVisibleItemEntryFn)(Item const* item, uint32 entry);
// A module may change the item entry a Player shows in PLAYER_VISIBLE_ITEM_*: the callback gets the item and its own entry and returns the entry to show. One callback, registered at startup.
void McmRegisterVisibleItemEntry(McmVisibleItemEntryFn fn);
uint32 McmVisibleItemEntry(Item const* item, uint32 entry);

// ---- skill / race / class rows -----------------------------------------------------------------------------------------------
// A module that keeps its own (merged) SkillRaceClassInfo rows answers the core's GetSkillRaceClassInfo first; null = ask the dbc.
struct SkillRaceClassInfoEntry;
typedef SkillRaceClassInfoEntry const* (*McmSkillRaceClassLookupFn)(uint32 skill, uint8 race, uint8 classId);
void McmRegisterSkillRaceClassLookup(McmSkillRaceClassLookupFn fn);
SkillRaceClassInfoEntry const* McmSkillRaceClassLookup(uint32 skill, uint8 race, uint8 classId);

struct WorldSafeLocsEntry;

// ---- WorldSafeLocs aliases ---------------------------------------------------------------------------------------------------
// A data set whose WorldSafeLocs.dbc numbers the locations differently gives the core's fixed ids (battleground start points
// and graveyards) the record of its own id: LookupEntry(aliasId) returns the target's record (its ID field stays the target's).
// Startup only (before the battleground templates load: OnLoadCustomDatabaseTable). Refused (false) when the target is not in
// the dbc or the alias id already has a record.
bool McmAddWorldSafeLocAlias(uint32 aliasId, uint32 targetId);

// An id the dbc already uses for another place: the core's fixed lookups that expect a location on a known map go through
// McmWorldSafeLocOnMap(id, mapId), which returns the record of targetId when (id, mapId) was registered here, else
// LookupEntry(id) (no registration = the core's own lookup). Startup only; refused (false) when the target is not in the dbc,
// the target is not on mapId, or (id, mapId) is already registered.
bool McmAddWorldSafeLocMapAlias(uint32 id, uint32 mapId, uint32 targetId);
WorldSafeLocsEntry const* McmWorldSafeLocOnMap(uint32 id, uint32 mapId);

typedef void (*McmAreaTriggerFn)(Player* player, uint32 triggerId);
void McmRegisterAreaTriggerHook(McmAreaTriggerFn fn);
void McmRunAreaTriggerHooks(Player* player, uint32 triggerId);

// A module's rows for the places the core has no table of its own for: a player entering or leaving a map, a map's own clock, an
// aura applied / removed / ticking / dispelled, and the instance data of a dungeon that has no script. One module may register
// them (the first registration stands). A null member is skipped. Every call site first asks McmGetWorldHooks(), which is null
// when no module registered, so a core with no such module pays one test.
struct McmWorldHooks
{
    // event 0: after the player is on the map and the instance script's OnPlayerEnter ran; 1: before he is taken off it.
    void (*mapPlayer)(Player* player, Map* map, uint32 event);
    // once per Map::Update, after the instance script's update, with the update's diff in ms.
    void (*mapUpdate)(Map* map, uint32 diff);
    // an aura effect applied (0), removed (1), removed by expiry (2), end of a periodic tick (3), removed in any mode but dispel (5);
    // only for auras with no module AuraScript bound.
    void (*auraEvent)(Aura* aura, uint32 event);
    // does a row exist for this spell / effect / event (used to let rows own a dummy aura's tick)
    bool (*hasAuraEvent)(uint32 spellId, uint32 effIndex, uint32 event);
    // dispel: the holder about to be removed (event 4), and once removed (event 6; caster given as raw guid)
    void (*auraDispel)(SpellAuraHolder* holder);
    void (*auraDispelAfter)(uint32 spellId, Unit* target, uint64 casterRawGuid);
    // the instance data of a dungeon or raid map that no script made one for (called from Map::CreateInstanceData); may return null
    InstanceData* (*instanceData)(Map* map);
    // a creature's point movement ended (arrived, or its generator was removed): after its AI's MovementInform; null = skipped
    void (*pointArrived)(Creature* creature, uint32 pointId);
};
void McmRegisterWorldHooks(McmWorldHooks const& hooks);
McmWorldHooks const* McmGetWorldHooks();

// Content phases above the core's own list (WOW_PATCH_102 .. 112 = 0 .. 10): a module names a phase id 11..255 for the WowPatch config value and the
// boot line. The phase has no content of its own: every database row filter sees min(phase, 10) (World::GetContentPatch), conditions of type
// "patch" see the phase itself. The ids are stable: they end up in data and config, so a module never renumbers one. First registration of an id
// stands; ids 0..10 are the core's and are refused; registering after start-up is refused.
void McmRegisterPatchName(uint32 id, char const* name);
char const* McmGetPatchName(uint32 id);

#endif
