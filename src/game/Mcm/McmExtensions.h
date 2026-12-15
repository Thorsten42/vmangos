#ifndef MANGOS_MCM_EXTENSIONS_H
#define MANGOS_MCM_EXTENSIONS_H

// Extension points of the script engine for the MCM layer: three small registries the core consults where it has a table or a
// switch that cannot grow without changing a class layout. Ids at or above the base constants belong to MCM; the ids below them
// are the core's own and are never routed here. Registration happens at start-up (single thread), lookups afterwards are read-only.
#include "Common.h"

class Map;
class WorldObject;
class ConditionEntry;
struct ScriptInfo;
class SpellEntry;
class Player;

#define MCM_SCRIPT_COMMAND_BASE 1000        // script command ids >= this are MCM commands
#define MCM_CONDITION_BASE      1000        // condition types >= this are MCM conditions

// The registries are sealed once the world has started (after every OnStartup): later registrations are refused, so the tables are
// read-only while maps run on several threads. A second registration of an id is refused too; the first one stands.
void McmSealRegistries();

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
typedef void (*McmAreaTriggerFn)(Player* player, uint32 triggerId);
void McmRegisterAreaTriggerHook(McmAreaTriggerFn fn);
void McmRunAreaTriggerHooks(Player* player, uint32 triggerId);

#endif
