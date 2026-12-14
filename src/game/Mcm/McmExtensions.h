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

#define MCM_SCRIPT_COMMAND_BASE 1000        // script command ids >= this are MCM commands
#define MCM_CONDITION_BASE      1000        // condition types >= this are MCM conditions

// The registries are sealed once the world has started (after every OnStartup): later registrations are refused, so the tables are
// read-only while maps run on several threads. A second registration of an id is refused too; the first one stands.
void McmSealRegistries();

// ---- script commands -----------------------------------------------------------------------------------------------------
typedef bool (*McmScriptCommandFn)(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target);
// load-time check of a row of this command; false = the row is refused (the function logs why)
typedef bool (*McmScriptCommandCheckFn)(ScriptInfo const& script, char const* table);

void McmRegisterScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check = nullptr);
bool McmScriptCommandKnown(uint32 id);
bool McmScriptCommandCheck(ScriptInfo const& script, char const* table);
bool McmRunScriptCommand(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target);

// ---- conditions ----------------------------------------------------------------------------------------------------------
typedef bool (*McmConditionMeetsFn)(ConditionEntry const& cond, WorldObject const* target, Map const* map, WorldObject const* source);
typedef bool (*McmConditionValidFn)(ConditionEntry const& cond);

void McmRegisterCondition(int32 type, uint8 targetRequirement, McmConditionMeetsFn meets, McmConditionValidFn valid = nullptr);
bool McmConditionKnown(int32 type);
uint8 McmConditionTargetRequirement(int32 type);          // 0 (CONDITION_REQ_NONE) for an unknown type
bool McmConditionMeets(ConditionEntry const& cond, WorldObject const* target, Map const* map, WorldObject const* source);
bool McmConditionValid(ConditionEntry const& cond);

// ---- loaders -------------------------------------------------------------------------------------------------------------
typedef void (*McmScriptLoaderFn)();
void McmRegisterScriptLoader(McmScriptLoaderFn loader);
void McmRunScriptLoaders();                               // after the core's own script tables are loaded

#endif
