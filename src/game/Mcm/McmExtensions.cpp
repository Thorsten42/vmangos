#include "McmExtensions.h"
#include "Conditions.h"
#include "Log.h"
#include "Maps/ScriptCommands.h"
#include <map>
#include <vector>

namespace
{
    struct CommandEntry { McmScriptCommandFn run; McmScriptCommandCheckFn check; };
    struct ConditionEntryReg { uint8 target; McmConditionMeetsFn meets; McmConditionValidFn valid; };

    std::map<uint32, CommandEntry>& Commands() { static std::map<uint32, CommandEntry> m; return m; }
    std::map<int32, ConditionEntryReg>& Conditions() { static std::map<int32, ConditionEntryReg> m; return m; }
    std::vector<McmScriptLoaderFn>& Loaders() { static std::vector<McmScriptLoaderFn> v; return v; }
    McmScriptCommandFn g_override[SCRIPT_COMMAND_MAX] = {};
    bool g_sealed = false;

    bool Sealed(char const* what)
    {
        if (g_sealed)
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: %s registered after start-up refused: the registries are sealed once the world has started.", what);
        return g_sealed;
    }
}

void McmSealRegistries()
{
    g_sealed = true;
}

void McmRegisterScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check)
{
    if (id < MCM_SCRIPT_COMMAND_BASE || !run)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: ids below %u belong to the core.", id, (unsigned)MCM_SCRIPT_COMMAND_BASE);
        return;
    }
    if (Sealed("script command"))
        return;
    if (!Commands().emplace(id, CommandEntry{ run, check }).second)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: the id is already registered (ids are claimed first come, by one module).", id);
}

void McmOverrideScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check)
{
    if (id >= MCM_SCRIPT_COMMAND_BASE || !run)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command override %u refused: ids from %u are registered with McmRegisterScriptCommand.", id, (unsigned)MCM_SCRIPT_COMMAND_BASE);
        return;
    }
    if (Sealed("script command override"))
        return;
    if (id < SCRIPT_COMMAND_MAX)
    {
        if (g_override[id])
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command override %u refused: the id is already overridden.", id);
        else
            g_override[id] = run;
        return;
    }
    if (!Commands().emplace(id, CommandEntry{ run, check }).second)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: the id is already registered.", id);
}

McmScriptCommandFn McmScriptCommandOverride(uint32 id)
{
    return id < SCRIPT_COMMAND_MAX ? g_override[id] : nullptr;
}

bool McmScriptCommandKnown(uint32 id)
{
    return Commands().find(id) != Commands().end();
}

bool McmScriptCommandCheck(ScriptInfo const& script, char const* table)
{
    auto const it = Commands().find(script.command);
    if (it == Commands().end())
        return false;
    return !it->second.check || it->second.check(script, table);
}

bool McmRunScriptCommand(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    auto const it = Commands().find(script.command);
    return it != Commands().end() && it->second.run(map, script, source, target);
}

void McmRegisterCondition(int32 type, uint8 targetRequirement, McmConditionMeetsFn meets, McmConditionValidFn valid)
{
    if (type < MCM_CONDITION_BASE || !meets)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition type %i refused: types below %i belong to the core.", type, (int)MCM_CONDITION_BASE);
        return;
    }
    if (Sealed("condition"))
        return;
    if (!Conditions().emplace(type, ConditionEntryReg{ targetRequirement, meets, valid }).second)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition type %i refused: the id is already registered.", type);
}

bool McmConditionKnown(int32 type)
{
    return Conditions().find(type) != Conditions().end();
}

uint8 McmConditionTargetRequirement(int32 type)
{
    auto const it = Conditions().find(type);
    return it == Conditions().end() ? 0 : it->second.target;
}

bool McmConditionMeets(ConditionEntry const& cond, WorldObject const* target, Map const* map, WorldObject const* source)
{
    auto const it = Conditions().find(cond.McmType());
    return it != Conditions().end() && it->second.meets(cond, target, map, source);
}

bool McmConditionValid(ConditionEntry const& cond)
{
    auto const it = Conditions().find(cond.McmType());
    if (it == Conditions().end())
        return false;
    return !it->second.valid || it->second.valid(cond);
}

void McmRegisterScriptLoader(McmScriptLoaderFn loader)
{
    if (!loader || Sealed("script loader"))
        return;
    for (McmScriptLoaderFn known : Loaders())
        if (known == loader)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script loader registered twice, the second is refused.");
            return;
        }
    Loaders().push_back(loader);
}

void McmRunScriptLoaders()
{
    for (McmScriptLoaderFn loader : Loaders())
        loader();
}
