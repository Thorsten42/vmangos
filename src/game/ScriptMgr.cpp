/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) vMaNGOS contributors <https://github.com/vmangos/core>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "ScriptMgr.h"
#include "Policies/SingletonImp.h"
#include "Log.h"
#include "ProgressBar.h"
#include "ObjectMgr.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include "Mcm/McmSwap.h"
#include "WaypointManager.h"
#include "World.h"
#include "GossipDef.h"
#include "SpellAuras.h"
#include "ScriptLoader.h"
#include "Conditions.h"
#include "GameEventMgr.h"
#include "CreatureGroups.h"
#include "InstanceData.h"
#include "ServerTrace.h"
#include "MapManager.h"
#include "Mcm/McmStore.h"
#include "Mcm/McmLab.h"
#include <cctype>
#include <unordered_map>

typedef std::vector<Script*> ScriptVector;
int num_sc_scripts;

// the one instance of each script family's registry (see ScriptMgr.h)
#define MCM_INSTANTIATE_FAMILY(f) template class MCM_CORE_API ScriptRegistry<f>;
MCM_SCRIPT_FAMILIES(MCM_INSTANTIATE_FAMILY)
#undef MCM_INSTANTIATE_FAMILY
ScriptVector m_scripts;

ScriptMapMap sAreaTriggerScripts;
ScriptMapMap sCreatureAIScripts;
ScriptMapMap sCreatureMovementScripts;
ScriptMapMap sCreatureSpellScripts;
ScriptMapMap sEventScripts;
ScriptMapMap sGameObjectScripts;
ScriptMapMap sGenericScripts;
ScriptMapMap sGossipScripts;
ScriptMapMap sQuestEndScripts;
ScriptMapMap sQuestStartScripts;
ScriptMapMap sSpellScripts;

INSTANTIATE_SINGLETON_1(ScriptMgr);

namespace
{
    template<class TScript>
    void AddAfterDatabaseLoadScripts()
    {
        ScriptRegistry<TScript>::AddAfterDatabaseLoadScripts();
    }

    void AddScriptObjectRegistriesAfterDatabaseLoad()
    {
        AddAfterDatabaseLoadScripts<CreatureScript>();
        AddAfterDatabaseLoadScripts<GameObjectScript>();
        AddAfterDatabaseLoadScripts<ItemScript>();
        AddAfterDatabaseLoadScripts<SpellScriptLoader>();
        AddAfterDatabaseLoadScripts<AreaTriggerScript>();
        AddAfterDatabaseLoadScripts<InstanceMapScript>();
        AddAfterDatabaseLoadScripts<TransportScript>();
        AddAfterDatabaseLoadScripts<WeatherScript>();
        AddAfterDatabaseLoadScripts<ConditionScript>();
        AddAfterDatabaseLoadScripts<GameEventScript>();
        AddAfterDatabaseLoadScripts<BattlegroundScript>();
        AddAfterDatabaseLoadScripts<OutdoorPvPScript>();
    }

    // A script name served by a database-bound script object instead of a Script.
    bool IsScriptObjectBound(uint32 id)
    {
        return ScriptRegistry<CreatureScript>::GetScriptById(id) || ScriptRegistry<GameObjectScript>::GetScriptById(id) ||
            ScriptRegistry<SpellScriptLoader>::GetScriptById(id) || ScriptRegistry<AreaTriggerScript>::GetScriptById(id) ||
            ScriptRegistry<InstanceMapScript>::GetScriptById(id) || ScriptRegistry<GameEventScript>::GetScriptById(id);
    }
}

// ---- runtime module swap ---------------------------------------------------------------------------------------------------
namespace
{
    typedef bool (*ModuleObjectOp)(void*, std::set<uint32>&, bool, bool);
    struct ModuleObject { void* object; bool named; ModuleObjectOp op; };
    typedef void* (*ModuleRestoreFn)(void*, std::vector<uint32> const&, std::vector<uint16> const&);

    struct ModuleLegacyScript { uint32 id; Script* script; Script* previous; };
    struct ModuleReplacedObject { void* object; ModuleRestoreFn restore; std::vector<uint32> ids; std::vector<uint16> hooks; };
    struct ModuleRecord
    {
        std::vector<ModuleObject> objects;
        std::vector<ModuleLegacyScript> legacy;
        std::vector<ModuleReplacedObject> replaced;
    };
    // keyed by the lower-case name: a file name is not case-sensitive on Windows
    std::map<std::string, ModuleRecord> g_moduleRecords;
    ModuleRecord* g_moduleScope = nullptr;
    ScriptMgr::ModuleOpenFunction g_moduleOpen = nullptr;
    ScriptMgr::ModuleCloseFunction g_moduleClose = nullptr;
    // Script objects of a module that went: never deleted (an AI or an instance made from them may still run their code),
    // so their address is never reused; a record that would put one back skips it.
    std::set<void const*> g_unregistered;
    // checksum of the file each module was opened from (by lower-case name) and of the build that made each retired script object
    std::map<std::string, unsigned long long> g_buildOfModule;
    std::map<void const*, unsigned long long> g_buildOfRetired;
    // the legacy scripts a module held when it went, by script id and the build that made them: an instance made by that build
    // goes on running its code, and what it summons later needs the script of the same build
    struct RetiredLegacyScript { Script* script; unsigned long long build; };
    std::map<uint32, std::vector<RetiredLegacyScript>> g_retiredLegacy;
    // the module that owns a script id now (database-bound objects and legacy scripts); rebuilt after every load and unload
    std::unordered_map<uint32, std::string> g_idOwner;
    // every id a module ever held, a core script it replaced included: the scripts of these ids run beside instance data of
    // their dungeon, whoever registers them now. Filled after start-up registration and at every swap.
    std::set<uint32> g_moduleIdsEver;
    bool g_swapped = false;                                 // a module was loaded or unloaded while running: nothing is stale before
    char const* const kInstanceMaker = "mcm.instance_maker";

    std::string LowerName(char const* name)
    {
        std::string key = name;
        for (char& c : key)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        return key;
    }

    // the ids a module's scripts hold now
    std::set<uint32> ModuleScriptIds(ModuleRecord const& record)
    {
        std::set<uint32> ids;
        for (auto const& object : record.objects)
            object.op(object.object, ids, false, object.named);
        // a legacy script counts while it is the one standing at its id: the newest registration owns the name
        for (ModuleLegacyScript const& legacy : record.legacy)
            if (legacy.id < m_scripts.size() && m_scripts[legacy.id] == legacy.script)
                ids.insert(legacy.id);
        return ids;
    }

    void RebuildIdOwners()
    {
        g_idOwner.clear();
        for (auto const& module : g_moduleRecords)
            for (uint32 id : ModuleScriptIds(module.second))
            {
                g_idOwner[id] = module.first;
                g_moduleIdsEver.insert(id);
            }
    }

    // taken out: the objects of the registries, the legacy scripts (the one they replaced comes back); returns the ids they held.
    // Nothing is deleted, and no virtual of a script object is called (the library of a refused module may be gone):
    // the pointers are compared and the registry lists edited only.
    std::set<uint32> RemoveModuleScripts(ModuleRecord& record)
    {
        std::set<uint32> ids;
        unsigned long long build = 0;
        for (auto const& module : g_moduleRecords)
            if (&module.second == &record)
            {
                auto const found = g_buildOfModule.find(module.first);
                build = found != g_buildOfModule.end() ? found->second : 0;
            }
        for (auto const& object : record.objects)
        {
            object.op(object.object, ids, true, object.named);
            g_unregistered.insert(object.object);
            if (build)
                g_buildOfRetired[object.object] = build;
        }
        for (ModuleLegacyScript const& legacy : record.legacy)
        {
            ids.insert(legacy.id);
            g_unregistered.insert(legacy.script);
            if (build)
            {
                g_buildOfRetired[legacy.script] = build;
                g_retiredLegacy[legacy.id].push_back({ legacy.script, build });
            }
            if (legacy.id < m_scripts.size() && m_scripts[legacy.id] == legacy.script)
            {
                // the one it replaced, unless that one went too
                m_scripts[legacy.id] = (legacy.previous && !g_unregistered.count(legacy.previous)) ? legacy.previous : nullptr;
                --num_sc_scripts;
            }
            else
            {
                // another module took the id over from this one: that one now stands over what this one replaced
                for (auto& module : g_moduleRecords)
                    for (ModuleLegacyScript& other : module.second.legacy)
                        if (other.id == legacy.id && other.previous == legacy.script)
                            other.previous = legacy.previous;
            }
        }
        for (ModuleReplacedObject const& replaced : record.replaced)
        {
            if (g_unregistered.count(replaced.object))
                continue;
            void* const holder = replaced.restore(replaced.object, replaced.ids, replaced.hooks);
            if (!holder)
                continue;
            // another module stands at the name now: this one is given back when that one goes
            for (auto& module : g_moduleRecords)
            {
                bool owns = false;
                for (auto const& object : module.second.objects)
                    owns = owns || object.object == holder;
                if (owns && &module.second != &record)
                {
                    module.second.replaced.push_back(replaced);
                    break;
                }
            }
        }
        record.objects.clear();
        record.legacy.clear();
        record.replaced.clear();
        return ids;
    }

    // An instance whose data was not made by the instance script that answers at its id now: made while the module was off (the
    // rows store), by an earlier build of the module, or by the module that has gone while the core's script stands at the id
    // again. A hook casting that data to its class would read and write past the end of another object. Whoever registers
    // the script now does not matter. Nothing is stale before the first swap.
    bool InstanceDataStale(Map const* map)
    {
        if (!g_swapped || !map || !map->Instanceable() || !map->GetScriptId())
            return false;
        uint32 const id = map->GetScriptId();
        void const* current = nullptr;
        if (id < m_scripts.size() && m_scripts[id] && m_scripts[id]->GetInstanceData)
            current = m_scripts[id];
        else
            current = ScriptRegistry<InstanceMapScript>::GetScriptById(id);
        void const* const maker = McmMapDataFind(map, kInstanceMaker);
        if (maker == current)
            return false;
        // made by a retired build whose library file is the one registered now: the same code, the same data class
        auto const retired = g_buildOfRetired.find(maker);
        if (retired == g_buildOfRetired.end() || !current)
            return true;
        for (auto const& module : g_moduleRecords)
        {
            auto const built = g_buildOfModule.find(module.first);
            if (built == g_buildOfModule.end() || built->second != retired->second)
                continue;
            for (auto const& object : module.second.objects)
                if (object.object == current)
                    return false;
            for (ModuleLegacyScript const& legacy : module.second.legacy)
                if (legacy.script == current)
                    return false;
        }
        return true;
    }

    // the hook of a script that belongs to a module's dungeon (the module's own or the core script it replaced) acts as absent in
    // an instance whose data is stale: the rows run until the instance is made again
    bool ModuleHookSkipped(uint32 id, WorldObject const* where)
    {
        if (!g_swapped || !where || !g_moduleIdsEver.count(id))
            return false;
        Map const* const map = where->FindMap();
        return map && InstanceDataStale(map);
    }

    uint32 ReinitializeCreatureAIsOfScripts(std::set<uint32> const& ids)
    {
        uint32 count = 0;
        if (ids.empty())
            return count;
        for (auto const& map : sMapMgr.Maps())
            if (!InstanceDataStale(map.second))             // its creatures keep their AI: a new one would cast another object's data
                count += map.second->ReinitializeCreatureAIs(ids);
        return count;
    }

    // The script of the generation that made an instance's data: a creature made in a stale instance (a summon of a boss that runs
    // there) must be of the class its boss's code expects, not of the generation that answers at the id now. The instance made
    // by a retired build gets that build's script; one made by the core script a module stands over (made while the module
    // was off) gets that core script. None when no such script is known: the creature then has no script, as before.
    Script* GenerationScript(uint32 id, WorldObject const* where)
    {
        Map const* const map = where ? where->FindMap() : nullptr;
        void const* const maker = map ? McmMapDataFind(map, kInstanceMaker) : nullptr;
        if (!maker)
            return nullptr;
        auto const retired = g_buildOfRetired.find(maker);
        if (retired != g_buildOfRetired.end())
        {
            auto const scripts = g_retiredLegacy.find(id);
            if (scripts != g_retiredLegacy.end())
                for (RetiredLegacyScript const& entry : scripts->second)
                    if (entry.build == retired->second)
                        return entry.script;
            return nullptr;
        }
        // an instance of the core's own making (the module was off): the core's script of that id, i.e. the replaced
        // script that no module made -- not the one an earlier module generation had put in front of it
        std::set<Script const*> moduleMade;
        for (auto const& module : g_moduleRecords)
            for (ModuleLegacyScript const& legacy : module.second.legacy)
                moduleMade.insert(legacy.script);
        for (auto const& scripts : g_retiredLegacy)
            for (RetiredLegacyScript const& entry : scripts.second)
                moduleMade.insert(entry.script);
        for (auto const& module : g_moduleRecords)
            for (ModuleLegacyScript const& legacy : module.second.legacy)
                if (legacy.id == id && legacy.previous && !moduleMade.count(legacy.previous) && !g_unregistered.count(legacy.previous))
                    return legacy.previous;
        return nullptr;
    }

    // the legacy script of a creature or object for a hook: the one of the generation that made the instance where the module
    // hook is skipped
    Script* ScriptFor(uint32 id, WorldObject const* where)
    {
        if (ModuleHookSkipped(id, where))
            return GenerationScript(id, where);
        return id < m_scripts.size() ? m_scripts[id] : nullptr;
    }

    template<class TScript>
    TScript* ScriptObjectFor(uint32 id, WorldObject const* where)
    {
        TScript* const script = ScriptRegistry<TScript>::GetScriptById(id);
        return script && ModuleHookSkipped(id, where) ? nullptr : script;
    }

    std::string OwnerModuleOfScriptObject(void const* script)
    {
        if (!script)
            return {};
        for (auto const& module : g_moduleRecords)
            for (auto const& object : module.second.objects)
                if (object.object == script)
                    return module.first;
        return {};
    }

    bool RunCustomDatabaseTableHooksOfModule(char const* moduleName, ModuleRecord const& record)
    {
        try
        {
            ScriptRegistry<WorldScript>::ForEachEnabledHook(WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE, [&](WorldScript* script)
            {
                for (auto const& object : record.objects)
                    if (object.object == script)
                    {
                        script->OnLoadCustomDatabaseTable();
                        break;
                    }
            });
            return true;
        }
        catch (std::exception const& e)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Module %s: OnLoadCustomDatabaseTable threw %s; load rolled back.", moduleName, e.what());
            return false;
        }
        catch (...)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Module %s: OnLoadCustomDatabaseTable threw an exception; load rolled back.", moduleName);
            return false;
        }
    }
}

namespace mcm_swap
{
    void RunWorldCustomDatabaseTableHooks()
    {
        ScriptRegistry<WorldScript>::ForEachEnabledHook(WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE, [](WorldScript* script)
        {
            std::string const owner = OwnerModuleOfScriptObject(script);
            if (!owner.empty())
                sScriptMgr.BeginModuleScope(owner.c_str());
            struct Guard { bool active; ~Guard() { if (active) sScriptMgr.EndModuleScope(); } } guard{ !owner.empty() };
            script->OnLoadCustomDatabaseTable();
        });
    }

    void RunWorldStartupHooks()
    {
        ScriptRegistry<WorldScript>::ForEachEnabledHook(WORLDHOOK_ON_STARTUP, [](WorldScript* script)
        {
            std::string const owner = OwnerModuleOfScriptObject(script);
            if (!owner.empty())
                sScriptMgr.BeginModuleScope(owner.c_str());
            struct Guard { bool active; ~Guard() { if (active) sScriptMgr.EndModuleScope(); } } guard{ !owner.empty() };
            script->OnStartup();
        });
    }
}

void McmNoteModuleScriptObject(void* script, bool named, bool (*op)(void*, std::set<uint32>&, bool, bool))
{
    if (g_moduleScope && script)
        g_moduleScope->objects.push_back({ script, named, op });
}

void McmNoteModuleOverride()
{
    if (!g_moduleScope)
        return;
    for (auto const& module : g_moduleRecords)
        if (&module.second == g_moduleScope)
        {
            mcm_swap::NoteLegacyModuleOverride(module.first.c_str());
            break;
        }
}

bool McmNoteReplacedScriptObject(void* script, void* replacer, void* (*restore)(void*, std::vector<uint32> const&, std::vector<uint16> const&),
                                 std::vector<uint32> const& ids, std::vector<uint16> const& hooks)
{
    if (!script)
        return false;
    if (g_moduleScope)
    {
        g_moduleScope->replaced.push_back({ script, restore, ids, hooks });
        return true;
    }
    // at start-up the objects are put in the registries after every module scope has ended: the replacer's module owns the entry
    for (auto& module : g_moduleRecords)
        for (auto const& object : module.second.objects)
            if (object.object == replacer)
            {
                module.second.replaced.push_back({ script, restore, ids, hooks });
                return true;
            }
    return false;
}

void McmNoteModuleBuild(char const* moduleName, unsigned long long checksum)
{
    g_buildOfModule[LowerName(moduleName)] = checksum;
}

void McmForgetModuleScriptObject(void* script)
{
    for (auto& module : g_moduleRecords)
    {
        auto& objects = module.second.objects;
        objects.erase(std::remove_if(objects.begin(), objects.end(), [&](ModuleObject const& o) { return o.object == script; }), objects.end());
        auto& replaced = module.second.replaced;
        replaced.erase(std::remove_if(replaced.begin(), replaced.end(), [&](ModuleReplacedObject const& r) { return r.object == script; }), replaced.end());
    }
}

void ScriptMgr::SetModuleSwapper(ModuleOpenFunction open, ModuleCloseFunction close)
{
    g_moduleOpen = open;
    g_moduleClose = close;
}

void ScriptMgr::BeginModuleScope(char const* moduleName)
{
    std::string const key = LowerName(moduleName);
    g_moduleScope = &g_moduleRecords[key];
    mcm_swap::SetExtensionModuleScope(key.c_str());
}

void ScriptMgr::EndModuleScope()
{
    g_moduleScope = nullptr;
    mcm_swap::SetExtensionModuleScope(nullptr);
}

bool ScriptMgr::LoadModuleWhileRunning(char const* moduleName, uint32& replacedScripts, uint32& newCreatureAIs)
{
    replacedScripts = 0;
    newCreatureAIs = 0;
    if (!g_moduleOpen)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Module %s: this server has no dynamic modules to swap.", moduleName);
        return false;
    }
    std::string const key = LowerName(moduleName);
    if (g_moduleRecords.count(key))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Module %s is loaded already: unload it first.", moduleName);
        return false;
    }

    g_swapped = true;
    BeginModuleScope(moduleName);
    bool const libraryOpened = g_moduleOpen(moduleName);
    bool opened = libraryOpened;
    if (opened)
    {
        AddScriptObjectRegistriesAfterDatabaseLoad();
        if (!RunCustomDatabaseTableHooksOfModule(moduleName, g_moduleRecords[key]) || mcm_swap::HasRejectedRuntimeExtension(key.c_str()))
            opened = false;
    }
    EndModuleScope();

    ModuleRecord& record = g_moduleRecords[key];
    if (!opened)
    {
        // what a half-registered module left is taken out again, and the host retires its library entry so a later load retries from disk
        mcm_swap::UnregisterModuleExtensions(key.c_str());
        RemoveModuleScripts(record);
        g_moduleRecords.erase(key);
        RebuildIdOwners();
        if (libraryOpened && g_moduleClose && !g_moduleClose(moduleName))
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Module %s: the rejected load could not be retired (see the line above): its library entry stays, a restart is needed to load it again.", moduleName);
        return false;
    }

    RebuildIdOwners();
    std::set<uint32> const ids = ModuleScriptIds(record);
    for (ModuleLegacyScript const& legacy : record.legacy)
        if (legacy.previous)
            ++replacedScripts;
    replacedScripts += uint32(record.replaced.size());
    newCreatureAIs = ReinitializeCreatureAIsOfScripts(ids);
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Module %s loaded while running: %u script ids, %u creatures given a new AI.", moduleName, uint32(ids.size()), newCreatureAIs);
    return true;
}

bool ScriptMgr::UnloadModuleWhileRunning(char const* moduleName, uint32& removedScripts, uint32& newCreatureAIs, std::string& refusal)
{
    removedScripts = 0;
    newCreatureAIs = 0;
    auto const itr = g_moduleRecords.find(LowerName(moduleName));
    if (itr == g_moduleRecords.end())
    {
        refusal = "has no script registered -- not loaded, or unloaded already";
        return false;
    }
    if (!mcm_swap::CanUnregisterModuleExtensions(itr->first.c_str(), refusal))
        return false;
    if (g_moduleClose && !g_moduleClose(moduleName))
    {
        refusal = "cannot be unloaded: the server log says why (it registers more than scripts, which only a restart takes out, or it was built before the swap existed)";
        return false;
    }

    if (LowerName(moduleName) == "mod-lab")
        McmLabResetHooks();                                 // the roll, pick and instance-gone hooks pointed into it
    g_swapped = true;
    mcm_swap::UnregisterModuleExtensions(itr->first.c_str());
    for (uint32 id : ModuleScriptIds(itr->second))
        g_moduleIdsEver.insert(id);
    std::set<uint32> const ids = RemoveModuleScripts(itr->second);
    g_moduleRecords.erase(itr);
    RebuildIdOwners();
    removedScripts = uint32(ids.size());
    newCreatureAIs = ReinitializeCreatureAIsOfScripts(ids);
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Module %s unloaded while running: %u script ids removed, %u creatures given the core's AI.", moduleName, removedScripts, newCreatureAIs);
    return true;
}

ScriptMgr::ScriptMgr()
    : m_scheduledScripts(0),
      m_scriptLoaderCallback(nullptr),
      m_modulesLoaderCallback(nullptr)
{
}

ScriptMgr::~ScriptMgr()
{
    // Free resources before library unload. One object can stand at more than one id (a module registering the same object under
    // several names): each distinct object is deleted once, a second delete is a double free that aborts glibc at exit.
    // An object a module took out (g_unregistered) is never deleted: code of it may still run.
    std::set<void const*> freed;
    uint32 sharedIds = 0;
    for (const auto& script : m_scripts)
    {
        if (!script)
            continue;
        if (g_unregistered.count(script))
            continue;
        if (!freed.insert(script).second)
        {
            ++sharedIds;
            continue;
        }
        delete script;
    }
    if (sharedIds)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "ScriptMgr shutdown: %u script ids shared an object already freed (skipped).", sharedIds);

    m_scripts.clear();

    num_sc_scripts = 0;
}

void DisableScriptAction(ScriptInfo& script)
{
    script.command = SCRIPT_COMMAND_DISABLED;
    script.target_type = TARGET_T_PROVIDED_TARGET;
    script.raw.data[4] = 0;
    script.condition = 0;
}

void ScriptMgr::LoadScripts(ScriptMapMap& scripts, char const* tablename)
{
    if (IsScriptScheduled())                                // function don't must be called in time scripts use.
        return;

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "%s :", tablename);

    scripts.clear();                                        // need for reload support

    //                                                                  0     1        2          3           4            5            6            7                8                9              10            11         12          13          14         15   16   17   18       19
    std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT `id`, `delay`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id` FROM %s ORDER BY `id`, `delay`, `priority`", tablename);

    uint32 count = 0;

    if (!result)
    {
        BarGoLink bar(1);
        bar.step();

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u script definitions", count);
        return;
    }

    BarGoLink bar(result->GetRowCount());

    do
    {
        bar.step();

        Field* fields = result->Fetch();
        ScriptInfo tmp;
        tmp.id           = fields[0].GetUInt32();
        tmp.delay        = fields[1].GetUInt32();
        tmp.command      = fields[2].GetUInt32();
        tmp.raw.data[0]  = fields[3].GetUInt32();
        tmp.raw.data[1]  = fields[4].GetUInt32();
        tmp.raw.data[2]  = fields[5].GetUInt32();
        tmp.raw.data[3]  = fields[6].GetUInt32();

        tmp.target_param1     = fields[7].GetUInt32();
        tmp.target_param2 = fields[8].GetUInt32();
        tmp.target_type   = fields[9].GetUInt8();

        tmp.raw.data[4]  = fields[10].GetUInt32();
        tmp.raw.data[5]  = fields[11].GetInt32();
        tmp.raw.data[6]  = fields[12].GetInt32();
        tmp.raw.data[7]  = fields[13].GetInt32();
        tmp.raw.data[8]  = fields[14].GetInt32();
        tmp.x            = fields[15].GetFloat();
        tmp.y            = fields[16].GetFloat();
        tmp.z            = fields[17].GetFloat();
        tmp.o            = fields[18].GetFloat();
        tmp.condition    = fields[19].GetUInt32();

        McmTranslateScriptRow(tablename, tmp);                  // MCM: a module may rewrite the row onto the core's ids before validation

        if (tmp.condition && !sConditionStorage.LookupEntry<ConditionEntry>(tmp.condition))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has condition = %u for script id %u, but this condition entry does not exist.", tablename, tmp.condition, tmp.id);
            continue;
        }

        if (!CheckScriptTargets(tmp.target_type, tmp.target_param1, tmp.target_param2, tablename, tmp.id))
            DisableScriptAction(tmp);

        if (tmp.raw.data[4] != (tmp.raw.data[4] & (ALL_DB_SCRIPT_FLAGS | McmScriptFlagMask())))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has unknown script flags (data_flags = %u) for script id %u", tablename, tmp.raw.data[4], tmp.id);
            continue;
        }

        if (!tmp.target_type && (tmp.raw.data[4] & SF_GENERAL_SWAP_INITIAL_TARGETS) && (tmp.raw.data[4] & SF_GENERAL_SWAP_FINAL_TARGETS))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has nonsensical flag combination (data_flags = %u) without a buddy for script id %u", tablename, tmp.raw.data[4], tmp.id);
            continue;
        }

        if (tmp.target_type && (tmp.raw.data[4] & SF_GENERAL_TARGET_SELF) && !(tmp.raw.data[4] & (SF_GENERAL_SWAP_INITIAL_TARGETS | SF_GENERAL_SWAP_FINAL_TARGETS)))
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has nonsensical flag and target combination (data_flags = %u) (target_type = %u) for script id %u", tablename, tmp.raw.data[4], tmp.target_type, tmp.id);
            continue;
        }

        // MCM commands (ids >= MCM_SCRIPT_COMMAND_BASE) are checked by their own function; any other id the core does not know is refused here,
        // because Map would index its command table with it
        // a row this loader disabled above (DisableScriptAction: a refused target, already reported) carries SCRIPT_COMMAND_DISABLED; it is kept as a no-op step
        if (tmp.command >= SCRIPT_COMMAND_MAX && tmp.command != SCRIPT_COMMAND_DISABLED)
        {
            if (!McmScriptCommandKnown(tmp.command) || !McmScriptCommandCheck(tmp, tablename))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has unknown or refused command %u for script id %u", tablename, tmp.command, tmp.id);
                continue;
            }
        }

        // generic command args check
        switch (tmp.command)
        {
            case SCRIPT_COMMAND_TALK:
            {
                if (tmp.talk.chatType >= CHAT_TYPE_MAX && !McmScriptCommandOverride(tmp.command))   // MCM: a module's own TALK reads the chat types it knows
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid CHAT_TYPE_ (datalong = %u) in SCRIPT_COMMAND_TALK for script id %u", tablename, tmp.talk.chatType, tmp.id);
                    continue;
                }

                if (tmp.talk.textId[0] == 0)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid talk text id (dataint = %i) in SCRIPT_COMMAND_TALK for script id %u", tablename, tmp.talk.textId[0], tmp.id);
                    continue;
                }

                for (int i : tmp.talk.textId)
                {
                    if (i < 0)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has out of range broadcast text id (dataint = %i, expected positive value) in SCRIPT_COMMAND_TALK for script id %u", tablename, i, tmp.id);
                        continue;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_EMOTE:
            {
                if (!sEmotesStore.LookupEntry(tmp.emote.emoteId[0]))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid emote id (datalong = %u) in SCRIPT_COMMAND_EMOTE for script id %u", tablename, tmp.emote.emoteId[0], tmp.id);
                    continue;
                }
                for (uint32 i = 1; i < MAX_EMOTE_ID; i++)
                {
                    if (tmp.emote.emoteId[i] && !sEmotesStore.LookupEntry(tmp.emote.emoteId[i]))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid emote id (datalong%u = %u) in SCRIPT_COMMAND_EMOTE for script id %u", tablename, i, tmp.emote.emoteId[i], tmp.id);
                        tmp.emote.emoteId[i] = 0;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_FIELD_SET:
            {
                tmp.setField.fieldId = GetIndexOfUpdateFieldForCurrentBuild(tmp.setField.fieldId);
                break;
            }
            case SCRIPT_COMMAND_MOVE_TO:
            {
                if (tmp.moveTo.coordinatesType >= MOVETO_COORDINATES_MAX && !McmScriptCommandOverride(tmp.command))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid coordinates type (datalong = %u) in SCRIPT_COMMAND_MOVE_TO for script id %u", tablename, tmp.moveTo.coordinatesType, tmp.id);
                    continue;
                }

                // combined flags of MoveOptions enum
                if (tmp.moveTo.movementOptions > 511)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid movement options (datalong3 = %u) in SCRIPT_COMMAND_MOVE_TO for script id %u", tablename, tmp.moveTo.movementOptions, tmp.id);
                    continue;
                }

                break;
            }
            case SCRIPT_COMMAND_MODIFY_FLAGS:
            {
                tmp.modFlags.fieldId = GetIndexOfUpdateFieldForCurrentBuild(tmp.modFlags.fieldId);
                break;
            }
            case SCRIPT_COMMAND_INTERRUPT_CASTS:
            {
                if (tmp.interruptCasts.spellId && !sSpellMgr.GetSpellEntry(tmp.interruptCasts.spellId))
                {
                    if (!sSpellMgr.IsExistingSpellId(tmp.interruptCasts.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_INTERRUPT_CASTS for script id %u", tablename, tmp.interruptCasts.spellId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }

                break;
            }
            case SCRIPT_COMMAND_TELEPORT_TO:
            {
                if (!sMapStorage.LookupEntry<MapEntry>(tmp.teleportTo.mapId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid map (Id: %u) in SCRIPT_COMMAND_TELEPORT_TO for script id %u", tablename, tmp.teleportTo.mapId, tmp.id);
                    continue;
                }

                if (!MaNGOS::IsValidMapCoord(tmp.x, tmp.y, tmp.z, tmp.o))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid coordinates (X: %f Y: %f) in SCRIPT_COMMAND_TELEPORT_TO for script id %u", tablename, tmp.x, tmp.y, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_QUEST_EXPLORED:
            {
                Quest const* quest = sObjectMgr.GetQuestTemplate(tmp.questExplored.questId);
                if (!quest)
                {
                    if (!sObjectMgr.IsExistingQuestId(tmp.questExplored.questId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid quest (ID: %u) in SCRIPT_COMMAND_QUEST_EXPLORED in `datalong` for script id %u", tablename, tmp.questExplored.questId, tmp.id);
                        continue;
                    }
                    else
                    {
                        DisableScriptAction(tmp);
                        break;
                    }
                }

                if (!quest->HasSpecialFlag(QUEST_SPECIAL_FLAG_EXPLORATION_OR_EVENT))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has quest (ID: %u) in SCRIPT_COMMAND_QUEST_EXPLORED in `datalong` for script id %u, but quest not have flag QUEST_SPECIAL_FLAG_EXPLORATION_OR_EVENT in quest flags. Script command or quest flags wrong. Quest modified to require objective.", tablename, tmp.questExplored.questId, tmp.id);

                    // this will prevent quest completing without objective
                    const_cast<Quest*>(quest)->SetSpecialFlag(QUEST_SPECIAL_FLAG_EXPLORATION_OR_EVENT);

                    // continue; - quest objective requirement set and command can be allowed
                }

                if (float(tmp.questExplored.distance) > DEFAULT_VISIBILITY_DISTANCE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has too large distance (%u) for exploring objective complete in `datalong2` in SCRIPT_COMMAND_QUEST_EXPLORED in `datalong` for script id %u",
                                    tablename, tmp.questExplored.distance, tmp.id);
                    continue;
                }

                if (tmp.questExplored.distance && float(tmp.questExplored.distance) > DEFAULT_VISIBILITY_DISTANCE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has too large distance (%u) for exploring objective complete in `datalong2` in SCRIPT_COMMAND_QUEST_EXPLORED in `datalong` for script id %u, max distance is %f or 0 for disable distance check",
                                    tablename, tmp.questExplored.distance, tmp.id, DEFAULT_VISIBILITY_DISTANCE);
                    continue;
                }

                if (tmp.questExplored.distance && float(tmp.questExplored.distance) < INTERACTION_DISTANCE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has too small distance (%u) for exploring objective complete in `datalong2` in SCRIPT_COMMAND_QUEST_EXPLORED in `datalong` for script id %u, min distance is %f or 0 for disable distance check",
                                    tablename, tmp.questExplored.distance, tmp.id, INTERACTION_DISTANCE);
                    continue;
                }

                break;
            }
            case SCRIPT_COMMAND_KILL_CREDIT:
            {
                if (!sObjectMgr.GetCreatureTemplate(tmp.killCredit.creatureEntry))
                {
                    if (!sObjectMgr.IsExistingCreatureId(tmp.killCredit.creatureEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid creature (Entry: %u) in SCRIPT_COMMAND_KILL_CREDIT for script id %u", tablename, tmp.killCredit.creatureEntry, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                break;
            }
            case SCRIPT_COMMAND_RESPAWN_GAMEOBJECT:
            {
                if (tmp.GetGOGuid()) // cant check when using buddy\source\target instead
                {
                    GameObjectData const* data = sObjectMgr.GetGOData(tmp.GetGOGuid());
                    if (!data)
                    {
                        if (!sObjectMgr.IsExistingGameObjectGuid(tmp.GetGOGuid()))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid gameobject (GUID: %u) in SCRIPT_COMMAND_RESPAWN_GAMEOBJECT for script id %u", tablename, tmp.GetGOGuid(), tmp.id);
                            continue;
                        }
                        else
                        {
                            DisableScriptAction(tmp);
                            break;
                        }
                    }

                    GameObjectInfo const* info = sObjectMgr.GetGameObjectTemplate(data->id);
                    if (!info)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has gameobject with invalid entry (GUID: %u Entry: %u) in SCRIPT_COMMAND_RESPAWN_GAMEOBJECT for script id %u", tablename, tmp.GetGOGuid(), data->id, tmp.id);
                        continue;
                    }

                    if (info->type == GAMEOBJECT_TYPE_FISHINGNODE ||
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
                        info->type == GAMEOBJECT_TYPE_FISHINGHOLE ||
#endif
                        info->type == GAMEOBJECT_TYPE_DOOR)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` have gameobject type (%u) unsupported by command SCRIPT_COMMAND_RESPAWN_GAMEOBJECT for script id %u", tablename, info->id, tmp.id);
                        continue;
                    }
                }
                
                break;
            }
            case SCRIPT_COMMAND_TEMP_SUMMON_CREATURE:
            {
                if (!MaNGOS::IsValidMapCoord(tmp.x, tmp.y, tmp.z, tmp.o))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid coordinates (X: %f Y: %f) in SCRIPT_COMMAND_TEMP_SUMMON_CREATURE for script id %u", tablename, tmp.x, tmp.y, tmp.id);
                    continue;
                }

                if (!sObjectMgr.GetCreatureTemplate(tmp.summonCreature.creatureEntry))
                {
                    if (!sObjectMgr.IsExistingCreatureId(tmp.summonCreature.creatureEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid creature (Entry: %u) in SCRIPT_COMMAND_TEMP_SUMMON_CREATURE for script id %u", tablename, tmp.summonCreature.creatureEntry, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                break;
            }
            case SCRIPT_COMMAND_OPEN_DOOR:
            case SCRIPT_COMMAND_CLOSE_DOOR:
            {
                if (tmp.GetGOGuid()) // cant check when using buddy\source\target instead
                {
                    GameObjectData const* data = sObjectMgr.GetGOData(tmp.GetGOGuid());
                    if (!data)
                    {
                        if (!sObjectMgr.IsExistingGameObjectGuid(tmp.GetGOGuid()))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid gameobject (GUID: %u) in %s for script id %u", tablename, tmp.GetGOGuid(), (tmp.command == SCRIPT_COMMAND_OPEN_DOOR ? "SCRIPT_COMMAND_OPEN_DOOR" : "SCRIPT_COMMAND_CLOSE_DOOR"), tmp.id);
                            continue;
                        }
                        else
                        {
                            DisableScriptAction(tmp);
                            break;
                        }
                    }

                    GameObjectInfo const* info = sObjectMgr.GetGameObjectTemplate(data->id);
                    if (!info)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has gameobject with invalid entry (GUID: %u Entry: %u) in %s for script id %u", tablename, tmp.GetGOGuid(), data->id, (tmp.command == SCRIPT_COMMAND_OPEN_DOOR ? "SCRIPT_COMMAND_OPEN_DOOR" : "SCRIPT_COMMAND_CLOSE_DOOR"), tmp.id);
                        continue;
                    }

                    if (info->type != GAMEOBJECT_TYPE_DOOR)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has gameobject type (%u) non supported by command %s for script id %u", tablename, info->id, (tmp.command == SCRIPT_COMMAND_OPEN_DOOR ? "SCRIPT_COMMAND_OPEN_DOOR" : "SCRIPT_COMMAND_CLOSE_DOOR"), tmp.id);
                        continue;
                    }
                }

                break;
            }
            case SCRIPT_COMMAND_REMOVE_AURA:
            {
                if (tmp.removeAura.spellId && !sSpellMgr.GetSpellEntry(tmp.removeAura.spellId))
                {
                    if (!sSpellMgr.IsExistingSpellId(tmp.removeAura.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_REMOVE_AURA for script id %u",
                            tablename, tmp.removeAura.spellId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                break;
            }
            case SCRIPT_COMMAND_CAST_SPELL:
            {
                if (!sSpellMgr.GetSpellEntry(tmp.castSpell.spellId))
                {
                    if (!sSpellMgr.IsExistingSpellId(tmp.castSpell.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_CAST_SPELL for script id %u",
                            tablename, tmp.castSpell.spellId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                if ((tmp.castSpell.flags & ~ALL_CAST_FLAGS) && !McmScriptCommandOverride(tmp.command))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using unknown flags in datalong2 (%u) in SCRIPT_COMMAND_CAST_SPELL for script id %u",
                                    tablename, tmp.castSpell.flags, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_REMOVE_ITEM:
            case SCRIPT_COMMAND_CREATE_ITEM:
            {
                if (!sObjectMgr.GetItemPrototype(tmp.createItem.itemId))
                {
                    if (!sObjectMgr.IsExistingItemId(tmp.createItem.itemId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has nonexistent item (entry: %u) in SCRIPT_COMMAND_*_ITEM for script id %u",
                            tablename, tmp.createItem.itemId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                if (!tmp.createItem.amount)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` SCRIPT_COMMAND_*_ITEM but amount is %u for script id %u",
                                    tablename, tmp.createItem.amount, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_DESPAWN_CREATURE:
            {
                break;
            }
            case SCRIPT_COMMAND_SET_EQUIPMENT:
            {
                bool cancel = false;
                bool disable = false;

                for (int i = 0; i < 3; i++)
                {
                    if (tmp.setEquipment.slot[i] > 0)
                    {
                        if (!sObjectMgr.GetItemPrototype(tmp.setEquipment.slot[i]))
                        {
                            if (!sObjectMgr.IsExistingItemId(tmp.createItem.itemId))
                            {
                                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has nonexistent item (dataint%i: %u) in SCRIPT_COMMAND_SET_EQUIPMENT for script id %u",
                                    tablename, i, tmp.setEquipment.slot[i], tmp.id);
                                cancel = true;
                            }
                            else
                                disable = true;
                        }
                    }
                }
                
                if (cancel)
                    continue;

                if (disable)
                    DisableScriptAction(tmp);

                break;
            }
            case SCRIPT_COMMAND_MOVEMENT:
            {
                switch (tmp.movement.movementType)
                {
                    case IDLE_MOTION_TYPE:
                    case RANDOM_MOTION_TYPE:
                    case WAYPOINT_MOTION_TYPE:
                    case CONFUSED_MOTION_TYPE:
                    case CHASE_MOTION_TYPE:
                    case HOME_MOTION_TYPE:
                    case FLEEING_MOTION_TYPE:
                    case DISTRACT_MOTION_TYPE:
                    case FOLLOW_MOTION_TYPE:
                    case CHARGE_MOTION_TYPE:
                    case DISTANCING_MOTION_TYPE:
                        break;
                    default:
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` SCRIPT_COMMAND_MOVEMENT has invalid MovementType %u for script id %u",
                            tablename, tmp.movement.movementType, tmp.id);
                        continue;
                    }
                }

                if (tmp.movement.boolParam > 1)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` SCRIPT_COMMAND_MOVEMENT has wrong value in datalong2=%u (must be bool 0/1) for script id %u",
                                    tablename, tmp.movement.boolParam, tmp.id);
                    continue;
                }

                break;
            }
            case SCRIPT_COMMAND_SET_ACTIVEOBJECT:
            {
                break;
            }
            case SCRIPT_COMMAND_SET_FACTION:
            {
                if (tmp.faction.factionId && !sObjectMgr.GetFactionTemplateEntry(tmp.faction.factionId))
                {
                    switch (tmp.faction.factionId)
                    {
                        // Hacky fix for the Theramore Duel Event before 1.10, so we don't
                        // have to add a build column to script tables just for this case.
                        // Blizzard added new factions for the duelists, because the Red
                        // team was using a generic hostile faction previously, and would
                        // regularly aggro unsuspecting alliance players who passed nearby.
                        // See the wowhead comments on Gaurd Jarad, Guard Tark, Guard Lana.
                        case 1621: // Blue (added 1.10)
                            tmp.faction.factionId = 150; // Theramore (same on all patches)
                            break;
                        case 1622: // Red (added 1.10)
                            tmp.faction.factionId = 168; // Enemy (same on all patches)
                            break;
                        default:
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_SET_FACTION for script id %u, but this faction does not exist.", tablename, tmp.faction.factionId, tmp.id);
                            continue;
                        }
                    }
                }

                break;
            }
            case SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL:
            {
                if (tmp.morph.isDisplayId)
                {
                    if (tmp.morph.creatureOrModelEntry && !sCreatureDisplayInfoStore.LookupEntry(tmp.morph.creatureOrModelEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL for script id %u, but this model does not exist.", tablename, tmp.morph.creatureOrModelEntry, tmp.id);
                        continue;
                    }
                }
                else
                {
                    if (tmp.morph.creatureOrModelEntry && !sObjectMgr.GetCreatureTemplate(tmp.morph.creatureOrModelEntry))
                    {
                        if (!sObjectMgr.IsExistingCreatureId(tmp.morph.creatureOrModelEntry))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL for script id %u, but this creature_template does not exist.", tablename, tmp.morph.creatureOrModelEntry, tmp.id);
                            continue;
                        }
                        else
                            DisableScriptAction(tmp);
                    }
                }

                break;
            }
            case SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL:
            {
                if (tmp.mount.isDisplayId)
                {
                    if (tmp.mount.creatureOrModelEntry && !sCreatureDisplayInfoStore.LookupEntry(tmp.mount.creatureOrModelEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL for script id %u, but this model does not exist.", tablename, tmp.mount.creatureOrModelEntry, tmp.id);
                        continue;
                    }
                }
                else
                {
                    if (tmp.mount.creatureOrModelEntry && !sObjectMgr.GetCreatureTemplate(tmp.mount.creatureOrModelEntry))
                    {
                        if (!sObjectMgr.IsExistingCreatureId(tmp.mount.creatureOrModelEntry))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL for script id %u, but this creature_template does not exist.", tablename, tmp.mount.creatureOrModelEntry, tmp.id);
                            continue;
                        }
                        else
                            DisableScriptAction(tmp);
                    }
                }

                break;
            }
            case SCRIPT_COMMAND_SET_RUN:
            {
                break;
            }
            case SCRIPT_COMMAND_ATTACK_START:
            {
                break;
            }
            case SCRIPT_COMMAND_UPDATE_ENTRY:
            {
                if (!sObjectMgr.GetCreatureTemplate(tmp.updateEntry.creatureEntry))
                {
                    if (!sObjectMgr.IsExistingCreatureId(tmp.updateEntry.creatureEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid creature (Entry: %u) in SCRIPT_COMMAND_UPDATE_ENTRY for script id %u", tablename, tmp.updateEntry.creatureEntry, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }

                break;
            }
            case SCRIPT_COMMAND_STAND_STATE:
            {
                if (tmp.standState.standState >= MAX_UNIT_STAND_STATE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid stand state (datalong = %u) in SCRIPT_COMMAND_STAND_STATE for script id %u", tablename, tmp.standState.standState, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_MODIFY_THREAT:
            {
                if (tmp.modThreat.target > SO_MODIFYTHREAT_ALL_ATTACKERS)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid target type (datalong = %u) in SCRIPT_COMMAND_MODIFY_THREAT for script id %u", tablename, tmp.modThreat.target, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SEND_TAXI_PATH:
            {
                if (!sTaxiPathStore.LookupEntry(tmp.sendTaxiPath.taxiPathId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_SEND_TAXI_PATH for script id %u, but this taxi path does not exist.", tablename, tmp.sendTaxiPath.taxiPathId, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_TERMINATE_SCRIPT:
            {
                if (tmp.terminateScript.creatureEntry && !sObjectMgr.GetCreatureTemplate(tmp.terminateScript.creatureEntry))
                {
                    if (!sObjectMgr.IsExistingCreatureId(tmp.terminateScript.creatureEntry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_TERMINATE_SCRIPT for script id %u, but this npc entry does not exist.", tablename, tmp.terminateScript.creatureEntry, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                if (tmp.terminateScript.creatureEntry && !tmp.terminateScript.searchRadius)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in  SCRIPT_COMMAND_TERMINATE_SCRIPT for script id %u, but search radius is too small (datalong2 = %u).", tablename, tmp.terminateScript.creatureEntry, tmp.id, tmp.terminateScript.searchRadius);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_TERMINATE_CONDITION:
            {
                if (!sConditionStorage.LookupEntry<ConditionEntry>(tmp.terminateCond.conditionId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_TERMINATE_CONDITION for script id %u, but this condition_id does not exist.", tablename, tmp.terminateCond.conditionId, tmp.id);
                    continue;
                }
                if (tmp.terminateCond.failQuest && !sObjectMgr.GetQuestTemplate(tmp.terminateCond.failQuest))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_TERMINATE_CONDITION for script id %u, but this questId does not exist.", tablename, tmp.terminateCond.failQuest, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_ENTER_EVADE_MODE:
            {
                break;
            }
            case SCRIPT_COMMAND_SET_HOME_POSITION:
            {
                break;
            }
            case SCRIPT_COMMAND_TURN_TO:
            {
                if (tmp.turnTo.facingLogic > 1 && !McmScriptCommandOverride(tmp.command))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using unknown option in datalong (%u) in SCRIPT_COMMAND_TURN_TO for script id %u", tablename, tmp.turnTo.facingLogic, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_MEETINGSTONE:
            {
                if (!sAreaStorage.LookupEntry<AreaEntry>(tmp.meetingstone.areaId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in  SCRIPT_COMMAND_MEETINGSTONE for script id %u, but there is no area with this Id.", tablename, tmp.meetingstone.areaId, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SET_INST_DATA:
            {
                if (tmp.setData.type >= SO_INSTDATA_MAX)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid option datalong3 = %u in SCRIPT_COMMAND_SET_INST_DATA for script id %u.", tablename, tmp.setData.type, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SET_INST_DATA64:
            {
                if (tmp.setData64.type >= SO_INSTDATA64_MAX)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid option datalong3 = %u in SCRIPT_COMMAND_SET_INST_DATA64 for script id %u.", tablename, tmp.setData64.type, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_START_SCRIPT:
            case SCRIPT_COMMAND_START_SCRIPT_ON_GROUP:
            {
                if (100 < (tmp.startScript.chance[0] + tmp.startScript.chance[1] + tmp.startScript.chance[2] + tmp.startScript.chance[3]))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has a total chance exceeding 100%% in SCRIPT_COMMAND_START_SCRIPT for script id %u.", tablename, tmp.id);
                    continue;
                }
                bool abort = false;
                for (uint8 i = 0; i < 4; i++)
                {
                    if (tmp.startScript.chance[i] < 0)
                    {
                        abort = true;
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has dataint%u with negative chance in SCRIPT_COMMAND_START_SCRIPT for script id %u.", tablename, i, tmp.id);
                        break;
                    }
                    else if (!tmp.startScript.scriptId[i] && (tmp.startScript.chance[i] > 0))
                    {
                        abort = true;
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has dataint%u=%i but no provided script id in SCRIPT_COMMAND_START_SCRIPT for script id %u.", tablename, i, tmp.startScript.chance[i], tmp.id);
                        break;
                    }
                    else if (tmp.startScript.scriptId[i] && !tmp.startScript.chance[i])
                    {
                        abort = true;
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong%u=%u with 0%% chance in SCRIPT_COMMAND_START_SCRIPT for script id %u.", tablename, i, tmp.startScript.scriptId[i], tmp.id);
                        break;
                    }
                }

                if (abort)
                    continue;

                break;
            }
            case SCRIPT_COMMAND_SET_PHASE:
            {
                if (tmp.setPhase.phase >= 32) // Max EventAI phase.
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u above maximum allowed phase in SCRIPT_COMMAND_SET_PHASE for script id %u.", tablename, tmp.setPhase.phase, tmp.id);
                    continue;
                }
                if (tmp.setPhase.mode >= SO_SETPHASE_MAX)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid option datalong2 = %u in SCRIPT_COMMAND_SET_PHASE for script id %u.", tablename, tmp.setPhase.mode, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SET_PHASE_RANDOM:
            {
                bool error = false;
                for (uint8 i = 0; i < 4; i++)
                {
                    if (tmp.setPhaseRandom.phase[i] >= 32) // Max EventAI phase.
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong%u = %u above maximum allowed phase in SCRIPT_COMMAND_SET_PHASE_RANDOM for script id %u.", tablename, i, tmp.setPhaseRandom.phase[i], tmp.id);
                        error = true;
                        break;
                    }
                }

                if (error)
                    continue;

                break;
            }
            case SCRIPT_COMMAND_SET_PHASE_RANGE:
            {
                if (tmp.setPhaseRange.phaseMax >= 32) // Max EventAI phase.
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u above maximum allowed phase in SCRIPT_COMMAND_SET_PHASE_RANGE for script id %u.", tablename, tmp.setPhaseRange.phaseMax, tmp.id);
                    continue;
                }
                if (tmp.setPhaseRange.phaseMin >= tmp.setPhaseRange.phaseMax)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has phase_min (datalong=%u) >= phase_max (datalong2=%u) in SCRIPT_COMMAND_SET_PHASE_RANGE for script id %u.", tablename, tmp.setPhaseRange.phaseMin, tmp.setPhaseRange.phaseMax, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_DEAL_DAMAGE:
            {
                if (tmp.dealDamage.power == SO_DEALDAMAGE_KILL)
                {
                    if (tmp.dealDamage.damage != 0 || tmp.dealDamage.isPercent != 0 || tmp.dealDamage.drain != 0)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has SCRIPT_COMMAND_DEAL_DAMAGE datalong4 2 (kill) for script id %u needs datalong, datalong2 and datalong3 0.", tablename, tmp.id);
                        continue;
                    }
                    break;
                }
                if (tmp.dealDamage.damage == 0)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_DEAL_DAMAGE for script id %u.", tablename, tmp.dealDamage.damage, tmp.id);
                    continue;
                }
                if (tmp.dealDamage.isPercent)
                {
                    if (tmp.dealDamage.damage > 100)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u above 100% with datalong2 = %u in SCRIPT_COMMAND_DEAL_DAMAGE for script id %u.", tablename, tmp.dealDamage.damage, tmp.dealDamage.isPercent, tmp.id);
                        continue;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_SET_SHEATH:
            {
                if (tmp.setSheath.sheathState >= MAX_SHEATH_STATE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u above maximum sheath state in SCRIPT_COMMAND_SET_SHEATH for script id %u.", tablename, tmp.setSheath.sheathState, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_INVINCIBILITY:
            {
                if (tmp.invincibility.isPercent)
                {
                    if (tmp.invincibility.health > 100)
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u above 100% with datalong2 = %u in SCRIPT_COMMAND_INVINCIBILITY for script id %u.", tablename, tmp.invincibility.health, tmp.invincibility.isPercent, tmp.id);
                        continue;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_GAME_EVENT:
            {
                if (!sGameEventMgr.IsValidEvent(tmp.gameEvent.eventId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u for a non-existing game event in SCRIPT_COMMAND_GAME_EVENT for script id %u.", tablename, tmp.gameEvent.eventId, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_CREATURE_SPELLS:
            {
                if (100 < (tmp.creatureSpells.chance[0] + tmp.creatureSpells.chance[1] + tmp.creatureSpells.chance[2] + tmp.creatureSpells.chance[3]))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has a total chance exceeding 100%% in SCRIPT_COMMAND_CREATURE_SPELLS for script id %u.", tablename, tmp.id);
                    continue;
                }
                bool abort = false;
                for (uint8 i = 0; i < 4; i++)
                {
                    if (tmp.creatureSpells.chance[i] < 0)
                    {
                        abort = true;
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has dataint%u with negative chance in SCRIPT_COMMAND_CREATURE_SPELLS for script id %u.", tablename, i, tmp.id);
                        break;
                    }
                    else if (tmp.creatureSpells.spellListId[i])
                    {
                        if (!sObjectMgr.GetCreatureSpellsList(tmp.creatureSpells.spellListId[i]))
                        {
                            if (!sObjectMgr.IsExistingCreatureSpellsId(tmp.creatureSpells.spellListId[i]))
                            {
                                abort = true;
                                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong%u=%u for a non-existent creature spells template in SCRIPT_COMMAND_CREATURE_SPELLS for script id %u.", tablename, i, tmp.creatureSpells.spellListId[i], tmp.id);
                            }
                            else
                                DisableScriptAction(tmp);
                            break;
                        }
                        if (!tmp.creatureSpells.chance[i])
                        {
                            abort = true;
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong%u=%u with 0%% chance in SCRIPT_COMMAND_CREATURE_SPELLS for script id %u.", tablename, i, tmp.creatureSpells.spellListId[i], tmp.id);
                            break;
                        }
                    }
                }

                if (abort)
                    continue;

                break;
            }
            case SCRIPT_COMMAND_REMOVE_GUARDIANS:
            {
                if (tmp.removeGuardian.creatureId)
                {
                    if (!sObjectMgr.GetCreatureTemplate(tmp.removeGuardian.creatureId))
                    {
                        if (!sObjectMgr.IsExistingCreatureId(tmp.removeGuardian.creatureId))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid creature (Entry: %u) in SCRIPT_COMMAND_REMOVE_GUARDIANS for script id %u", tablename, tmp.removeGuardian.creatureId, tmp.id);
                            continue;
                        }
                        else
                            DisableScriptAction(tmp);
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_ADD_SPELL_COOLDOWN:
            {
                if (!sSpellMgr.GetSpellEntry(tmp.addCooldown.spellId))
                {
                    if (!sSpellMgr.IsExistingSpellId(tmp.addCooldown.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_ADD_SPELL_COOLDOWN for script id %u", tablename, tmp.addCooldown.spellId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                if (tmp.addCooldown.cooldown == 0)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_ADD_SPELL_COOLDOWN for script id %u.", tablename, tmp.addCooldown.cooldown, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_REMOVE_SPELL_COOLDOWN:
            {
                if (tmp.removeCooldown.spellId)
                {
                    if (!sSpellMgr.GetSpellEntry(tmp.removeCooldown.spellId))
                    {
                        if (!sSpellMgr.IsExistingSpellId(tmp.removeCooldown.spellId))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_REMOVE_SPELL_COOLDOWN for script id %u", tablename, tmp.removeCooldown.spellId, tmp.id);
                            continue;
                        }
                        else
                            DisableScriptAction(tmp);
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_SET_REACT_STATE:
            {
                if (tmp.setReactState.state > REACT_AGGRESSIVE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_SET_REACT_STATE for script id %u.", tablename, tmp.setReactState.state, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_START_WAYPOINTS:
            {
                if (tmp.startWaypoints.wpSource > PATH_FROM_SPECIAL)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_START_WAYPOINTS for script id %u.", tablename, tmp.startWaypoints.wpSource, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SET_DEFAULT_MOVEMENT:
            {
                if (tmp.setDefaultMovement.movementType >= MAX_DB_MOTION_TYPE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u in SCRIPT_COMMAND_SET_DEFAULT_MOVEMENT for script id %u.", tablename, tmp.setDefaultMovement.movementType, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_START_SCRIPT_FOR_ALL:
            {
                if (!tmp.startScriptForAll.searchRadius && !McmScriptCommandOverride(tmp.command))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong4 = %u in SCRIPT_COMMAND_START_SCRIPT_FOR_ALL for script id %u.", tablename, tmp.startScriptForAll.searchRadius, tmp.id);
                    continue;
                }
                switch (tmp.startScriptForAll.objectType)
                {
                    case SO_STARTFORALL_GAMEOBJECTS:
                    {
                        if (tmp.startScriptForAll.objectEntry)
                        {
                            if (!sObjectMgr.GetGameObjectTemplate(tmp.startScriptForAll.objectEntry))
                            {
                                if (!sObjectMgr.IsExistingGameObjectId(tmp.startScriptForAll.objectEntry))
                                {
                                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has gameobject with invalid entry (datalong3: %u) in SCRIPT_COMMAND_START_SCRIPT_FOR_ALL for script id %u", tablename, tmp.startScriptForAll.objectEntry, tmp.id);
                                    continue;
                                }
                                else
                                    DisableScriptAction(tmp);
                            }
                        }
                        break;
                    }
                    case SO_STARTFORALL_CREATURES:
                    {
                        if (tmp.startScriptForAll.objectEntry)
                        {
                            if (!sObjectMgr.GetCreatureTemplate(tmp.startScriptForAll.objectEntry))
                            {
                                if (!sObjectMgr.IsExistingCreatureId(tmp.startScriptForAll.objectEntry))
                                {
                                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid creature (datalong3: %u) in SCRIPT_COMMAND_START_SCRIPT_FOR_ALL for script id %u", tablename, tmp.startScriptForAll.objectEntry, tmp.id);
                                    continue;
                                }
                                else
                                    DisableScriptAction(tmp);
                            }
                        }
                        break;
                    }
                    case SO_STARTFORALL_UNITS:
                    case SO_STARTFORALL_PLAYERS:
                    {
                        break;
                    } 
                    default:
                    {
                        if (McmScriptCommandOverride(tmp.command))   // MCM: a module's own handler knows more object types
                            break;
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong2 = %u in SCRIPT_COMMAND_START_SCRIPT_FOR_ALL for script id %u.", tablename, tmp.startScriptForAll.objectType, tmp.id);
                        continue;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_FAIL_QUEST:
            {
                if (!sObjectMgr.GetQuestTemplate(tmp.failQuest.questId))
                {
                    if (!sObjectMgr.IsExistingQuestId(tmp.failQuest.questId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid quest (ID: %u) in SCRIPT_COMMAND_FAIL_QUEST in `datalong` for script id %u", tablename, tmp.failQuest.questId, tmp.id);
                        continue;
                    }
                    else
                    {
                        DisableScriptAction(tmp);
                        break;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_ADD_AURA:
            {
                if (auto pSpellEntry = sSpellMgr.GetSpellEntry(tmp.addAura.spellId))
                {
                    if (!pSpellEntry->IsSpellAppliesAura((1 << EFFECT_INDEX_0) | (1 << EFFECT_INDEX_1) | (1 << EFFECT_INDEX_2)) &&
                        !pSpellEntry->HasEffect(SPELL_EFFECT_PERSISTENT_AREA_AURA))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has a spell that does not apply any auras (id: %u) in SCRIPT_COMMAND_ADD_AURA for script id %u",
                            tablename, tmp.addAura.spellId, tmp.id);
                        continue;
                    }
                }
                else
                {
                    if (!sSpellMgr.IsExistingSpellId(tmp.addAura.spellId))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent spell (id: %u) in SCRIPT_COMMAND_ADD_AURA for script id %u",
                            tablename, tmp.addAura.spellId, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                break;
            }
            case SCRIPT_COMMAND_SUMMON_OBJECT:
            {
                if (!sObjectMgr.GetGameObjectTemplate(tmp.summonObject.gameobject_entry))
                {
                    if (!sObjectMgr.IsExistingGameObjectId(tmp.summonObject.gameobject_entry))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has datalong = %u for script id %u, but this gameobject_template does not exist.", tablename, tmp.summonObject.gameobject_entry, tmp.id);
                        continue;
                    }
                    else
                        DisableScriptAction(tmp);
                }
                break;
            }
            case SCRIPT_COMMAND_JOIN_CREATURE_GROUP:
            {
                if (tmp.joinCreatureGroup.options & ~ALL_CREATURE_GROUP_OPTIONS)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using unknown option in datalong (%u) in SCRIPT_COMMAND_JOIN_CREATURE_GROUP for script id %u",
                        tablename, tmp.joinCreatureGroup.options, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_SET_GO_STATE:
            {
                if (tmp.setGoState.state > GO_STATE_ACTIVE_ALTERNATIVE)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using invalid go state in datalong (%u) in SCRIPT_COMMAND_SET_GO_STATE for script id %u",
                        tablename, tmp.setGoState.state, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_DESPAWN_GAMEOBJECT:
            {
                if (tmp.GetGOGuid()) // cant check when using buddy\source\target instead
                {
                    GameObjectData const* data = sObjectMgr.GetGOData(tmp.GetGOGuid());
                    if (!data)
                    {
                        if (!sObjectMgr.IsExistingGameObjectGuid(tmp.GetGOGuid()))
                        {
                            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid gameobject (GUID: %u) in SCRIPT_COMMAND_DESPAWN_GAMEOBJECT for script id %u", tablename, tmp.GetGOGuid(), tmp.id);
                            continue;
                        }
                        else
                        {
                            DisableScriptAction(tmp);
                            break;
                        }
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN:
            {
                if (!sObjectMgr.GetGOData(tmp.GetGOGuid()))
                {
                    if (!sObjectMgr.IsExistingGameObjectGuid(tmp.GetGOGuid()))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has invalid gameobject (GUID: %u) in SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN for script id %u", tablename, tmp.GetGOGuid(), tmp.id);
                        continue;
                    }
                    else
                    {
                        DisableScriptAction(tmp);
                        break;
                    }
                }
                break;
            }
            case SCRIPT_COMMAND_SET_GOSSIP_MENU:
            {
                if (tmp.setGossipMenu.gossipMenuId && !sObjectMgr.IsExistingGossipMenuId(tmp.setGossipMenu.gossipMenuId))
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using nonexistent gossip menu (id: %u) in SCRIPT_COMMAND_SET_GOSSIP_MENU for script id %u",
                        tablename, tmp.setGossipMenu.gossipMenuId, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_PLAY_CUSTOM_ANIM:
            {
                if (tmp.playCustomAnim.animId > 3)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using invalid anim id in datalong (%u) in SCRIPT_COMMAND_PLAY_CUSTOM_ANIM for script id %u",
                        tablename, tmp.setGoState.state, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_LOAD_CREATURE_SPAWN:
            {
                if (!sObjectMgr.GetCreatureData(tmp.loadCreature.dbGuid))
                {
                    if (!sObjectMgr.IsExistingCreatureGuid(tmp.loadCreature.dbGuid))
                    {
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using invalid creature guid in datalong (%u) in SCRIPT_COMMAND_LOAD_CREATURE_SPAWN for script id %u",
                            tablename, tmp.loadCreature.dbGuid, tmp.id);
                        continue;
                    }
                    else
                    {
                        DisableScriptAction(tmp);
                        break;
                    }
                }
                
                break;
            }
            case SCRIPT_COMMAND_START_SCRIPT_ON_ZONE:
            {
                if (!tmp.startScriptOnZone.scriptId)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has no provided script id in SCRIPT_COMMAND_START_SCRIPT_ON_ZONE for script id %u.", tablename, tmp.id);
                    continue;
                }
                if (!tmp.startScriptOnZone.zoneId)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has no provided zone id in SCRIPT_COMMAND_START_SCRIPT_ON_ZONE for script id %u.", tablename, tmp.id);
                    continue;
                }
                break;
            }
            case SCRIPT_COMMAND_FOLLOW_ESCORT:
            {
                if (tmp.followEscort.doFollow > 1)
                {
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` using non-boolean value in datalong (%u) in SCRIPT_COMMAND_FOLLOW_ESCORT for script id %u",
                        tablename, tmp.followEscort.doFollow, tmp.id);
                    continue;
                }
                break;
            }
        }

        if (scripts.find(tmp.id) == scripts.end())
        {
            ScriptMap emptyMap;
            scripts[tmp.id] = emptyMap;
        }
        tmp.trace_table = ServerTrace::TableOf(tablename);
        tmp.trace_step = static_cast<uint16>(scripts[tmp.id].size());
        scripts[tmp.id].insert(ScriptMap::value_type(tmp.delay, tmp));

        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u script definitions", count);
}

bool ScriptMgr::CheckScriptTargets(uint32 targetType, uint32 targetParam1, uint32 targetParam2, char const* tableName, uint32 tableEntry)
{
    switch (targetType)
    {
        case TARGET_T_PROVIDED_TARGET:
        case TARGET_T_HOSTILE:
        case TARGET_T_OWNER_OR_SELF:
        case TARGET_T_OWNER:
        {
            if (targetParam1)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u with target_type = %u for id %u, but this target type has no parameters.", tableName, targetParam1, targetType, tableEntry);
            if (targetParam2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this target type has no parameters.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_HOSTILE_SECOND_AGGRO:
        case TARGET_T_HOSTILE_LAST_AGGRO:
        case TARGET_T_HOSTILE_RANDOM:
        case TARGET_T_HOSTILE_RANDOM_NOT_TOP:
        case TARGET_T_HOSTILE_NEAREST:
        case TARGET_T_HOSTILE_FARTHEST:                     // FARTHEST: param1 the select flags and 0x4000 (plain distance), param2 the maximum range in yards (0 = none)
        {
            if (targetParam1 & ~(MAX_SELECT_FLAG_MASK | (targetType == TARGET_T_HOSTILE_FARTHEST ? SELECT_FLAG_PLAIN_DISTANCE : 0)))
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has unknown select flag target_param1 = %u with target_type = %u for id %u.", tableName, targetParam1, targetType, tableEntry);
                return false;
            }
            if (targetParam2 && targetType != TARGET_T_HOSTILE_FARTHEST)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this parameter is unused.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_NEAREST_CREATURE_WITH_ENTRY:
        case TARGET_T_RANDOM_CREATURE_WITH_ENTRY:
        {
            if (!sObjectMgr.GetCreatureTemplate(targetParam1))
            {
                if (!sObjectMgr.IsExistingCreatureId(targetParam1))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u for id %u, but this creature_template does not exist.", tableName, targetParam1, tableEntry);
                return false;
            }
            if (!targetParam2)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u for id %u, but search radius is expected.", tableName, targetParam2, tableEntry);
                return false;
            }
            break;
        }
        case TARGET_T_CREATURE_WITH_GUID:
        {
            m_referencedCreatureGuids.insert(targetParam1);
            if (!sObjectMgr.GetCreatureData(targetParam1))
            {
                if (!sObjectMgr.IsExistingCreatureGuid(targetParam1))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u for id %u, but this creature guid does not exist.", tableName, targetParam1, tableEntry);
                return false;
            }
            if (targetParam2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this parameter is unused.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_NEAREST_GAMEOBJECT_WITH_ENTRY:
        case TARGET_T_RANDOM_GAMEOBJECT_WITH_ENTRY:
        {
            if (!sObjectMgr.GetGameObjectTemplate(targetParam1))
            {
                if (!sObjectMgr.IsExistingGameObjectId(targetParam1))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u for id %u, but this gameobject_template does not exist.", tableName, targetParam1, tableEntry);
                return false;
            }
            if (!targetParam2)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u for id %u, but search radius is expected.", tableName, targetParam2, tableEntry);
                return false;
            }
            break;
        }
        case TARGET_T_GAMEOBJECT_WITH_GUID:
        {
            m_referencedGameObjectGuids.insert(targetParam1);
            if (!sObjectMgr.GetGOData(targetParam1))
            {
                if (!sObjectMgr.IsExistingGameObjectGuid(targetParam1))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u for id %u, but this gameobject guid does not exist.", tableName, targetParam1, tableEntry);
                return false;

            }
            if (targetParam2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this parameter is unused.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_GAMEOBJECT_FROM_INSTANCE_DATA:
        case TARGET_T_FRIENDLY_CC:
        case TARGET_T_NEAREST_PLAYER:
        case TARGET_T_NEAREST_HOSTILE_PLAYER:
        case TARGET_T_NEAREST_FRIENDLY_PLAYER:
        {
            if (targetParam2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this parameter is unused.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_FRIENDLY:
        {
            if (targetParam2 > 1)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but a bool value is expected.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_FRIENDLY_INJURED:
        case TARGET_T_FRIENDLY_INJURED_EXCEPT:
        {
            if (targetParam2 > 100)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but a percent value is expected.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_FRIENDLY_MISSING_BUFF:
        case TARGET_T_FRIENDLY_MISSING_BUFF_EXCEPT:
        {
            if (targetParam2 && !sSpellMgr.GetSpellEntry(targetParam2))
            {
                if (!sSpellMgr.IsExistingSpellId(targetParam2))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but spell does not exist.", tableName, targetParam2, targetType, tableEntry);
   
                return false;
            }
            break;
        }
        case TARGET_T_MAP_EVENT_SOURCE:
        case TARGET_T_MAP_EVENT_TARGET:
        {
            if (!targetParam1)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u with target_type = %u for id %u, but a scripted map event id is expected.", tableName, targetParam1, targetType, tableEntry);
                return false;
            }
            if (targetParam2)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but this parameter is unused.", tableName, targetParam2, targetType, tableEntry);
            break;
        }
        case TARGET_T_MAP_EVENT_EXTRA_TARGET:
        {
            if (!targetParam1)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param1 = %u with target_type = %u for id %u, but a scripted map event id is expected.", tableName, targetParam1, targetType, tableEntry);
                return false;
            }
            if (!targetParam2)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `%s` has target_param2 = %u with target_type = %u for id %u, but a creature or gameobject entry is expected.", tableName, targetParam2, targetType, tableEntry);
                return false;
            }
            break;
        }
        default:
        {
            if (targetType >= MCM_TARGET_TYPE_BASE)
            {
                if (!McmTargetTypeCheck(targetType, targetParam1, targetParam2, tableName, tableEntry))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Table `%s` has an unknown or refused MCM target_type = %u used for id %u.", tableName, targetType, tableEntry);
                    return false;
                }
            }
            else if (targetType >= TARGET_T_END)
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Table `%s` has an unknown target_type = %u used for id %u.", tableName, targetType, tableEntry);
            break;
        }
    }
    return true;
}

void ScriptMgr::LoadAreaTriggerScripts()
{
    LoadScripts(sAreaTriggerScripts, "areatrigger_scripts");

    std::set<uint32> usedScripts;
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT DISTINCT `script_id` FROM `areatrigger_template` WHERE `script_id` != 0"));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 scriptId = fields[0].GetUInt32();
            usedScripts.insert(scriptId);
        } while (result->NextRow());
    }

    // check ids
    for (const auto& itr : sAreaTriggerScripts)
    {
        if (usedScripts.find(itr.first) == usedScripts.cend())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `areatrigger_scripts` has script (Id: %u) not referenced from anywhere", itr.first);
        else
            usedScripts.erase(itr.first);
    }

    for (auto const& scriptId : usedScripts)
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `areatrigger_template` has script (Id: %u) not found in `areatrigger_scripts`", scriptId);
    }
}

void ScriptMgr::LoadGameObjectScripts()
{
    LoadScripts(sGameObjectScripts, "gameobject_scripts");

    // check ids
    for (const auto& itr : sGameObjectScripts)
    {
        if (!sObjectMgr.GetGOData(itr.first))
            if (!sObjectMgr.IsExistingGameObjectGuid(itr.first))
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `gameobject_scripts` has not existing gameobject (GUID: %u) as script id", itr.first);
    }
}

void ScriptMgr::LoadQuestEndScripts()
{
    LoadScripts(sQuestEndScripts, "quest_end_scripts");

    std::set<uint32> usedQuestCompleteScripts;
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT DISTINCT `CompleteScript` FROM `quest_template`"));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 scriptId = fields[0].GetUInt32();
            usedQuestCompleteScripts.insert(scriptId);
        } while (result->NextRow());
    }

    // check ids
    for (const auto& itr : sQuestEndScripts)
    {
        if (usedQuestCompleteScripts.find(itr.first) == usedQuestCompleteScripts.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `quest_end_scripts` has script (Id: %u) not referenced from anywhere", itr.first);
    }
}

void ScriptMgr::LoadQuestStartScripts()
{
    LoadScripts(sQuestStartScripts, "quest_start_scripts");

    std::set<uint32> usedQuestStartScripts;
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT DISTINCT `StartScript` FROM `quest_template`"));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 scriptId = fields[0].GetUInt32();
            usedQuestStartScripts.insert(scriptId);
        } while (result->NextRow());
    }

    // check ids
    for (const auto& itr : sQuestStartScripts)
    {
        if (usedQuestStartScripts.find(itr.first) == usedQuestStartScripts.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `quest_start_scripts` has script (Id: %u) not referenced from anywhere", itr.first);
    }
}

void ScriptMgr::LoadSpellScripts()
{
    LoadScripts(sSpellScripts, "spell_scripts");

    std::set<uint32> scriptSpells;
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `entry` FROM `spell_template` WHERE 77 IN (`effect1`, `effect2`, `effect3`)"));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 spellId = fields[0].GetUInt32();
            scriptSpells.insert(spellId);
        } while (result->NextRow());
    }

    // check ids
    for (const auto& itr : sSpellScripts)
    {
        SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(itr.first);

        if (!spellInfo)
        {
            if (!sSpellMgr.IsExistingSpellId(itr.first))
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `spell_scripts` has not existing spell (Id: %u) as script id", itr.first);
            continue;
        }

        //check for correct spellEffect
        bool found = false;
        for (uint32 i : spellInfo->Effect)
        {
            // skip empty effects
            if (!i)
                continue;

            if (i == SPELL_EFFECT_SCRIPT_EFFECT)
            {
                found =  true;
                break;
            }
        }

        if (scriptSpells.find(itr.first) != scriptSpells.cend())
            found = true;

        if (!found)
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `spell_scripts` has unsupported spell (Id: %u) without SPELL_EFFECT_SCRIPT_EFFECT (%u) spell effect", itr.first, SPELL_EFFECT_SCRIPT_EFFECT);
    }
}

void ScriptMgr::LoadGenericScripts()
{
    LoadScripts(sGenericScripts, "generic_scripts");

    std::set<uint32> genericIds;                            // Store possible event ids
    CollectPossibleGenericIds(genericIds);

    // Then check if all scripts are in above list of possible script entries.
    for (const auto& itr : sGenericScripts)
    {
        auto const itr2 = genericIds.find(itr.first);
        if (itr2 == genericIds.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `generic_scripts` has script (Id: %u) not referenced from anywhere", itr.first);
    }

    // Check if any generic script ids are missing.
    for (uint32 id : genericIds)
    {
        auto const itr = sGenericScripts.find(id);
        if (itr == sGenericScripts.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `generic_scripts` does not contain script (Id: %u) referenced from another script", id);
    }
}

void ScriptMgr::LoadEventScripts()
{
    LoadScripts(sEventScripts, "event_scripts");

    std::set<uint32> eventIds;                              // Store possible event ids

    CollectPossibleEventIds(eventIds);

    // Then check if all scripts are in above list of possible script entries
    for (const auto& itr : sEventScripts)
    {
        std::set<uint32>::const_iterator itr2 = eventIds.find(itr.first);
        if (itr2 == eventIds.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `event_scripts` has script (Id: %u) not referring to any gameobject_template type 10 data2 field, type 3 data6 field, type 13 data 2 field, type 29 or any spell effect %u",
                itr.first, SPELL_EFFECT_SEND_EVENT);
    }
}

void ScriptMgr::LoadCreatureSpellScripts()
{
    LoadScripts(sCreatureSpellScripts, "creature_spells_scripts");

    // checks are done in LoadCreatureSpells
}

void ScriptMgr::LoadGossipScripts()
{
    LoadScripts(sGossipScripts, "gossip_scripts");

    // checks are done in LoadGossipMenuItems
}

void ScriptMgr::LoadCreatureMovementScripts()
{
    LoadScripts(sCreatureMovementScripts, "creature_movement_scripts");

    // checks are done in WaypointManager::Load
}

void ScriptMgr::LoadCreatureEventAIScripts()
{
    LoadScripts(sCreatureAIScripts, "creature_ai_scripts");

    std::unique_ptr<QueryResult> result;
    Field* fields;

    // Check for scripts with delay, which is not supported for this table.
    for (uint8 i = 1; i <= 3; i++)
    {
        result = WorldDatabase.Query("SELECT DISTINCT `id` FROM `creature_ai_scripts` WHERE `delay` != 0");

        if (result)
        {
            do
            {
                fields = result->Fetch();
                uint32 scriptId = fields[0].GetUInt32();
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `creature_ai_scripts` has script (Id: %u) with delay!=0 but this is not supported for creature AI events.", scriptId);
            } while (result->NextRow());
        }
    }

    // Get all script Ids referenced in creature_ai_events table.
    std::set<uint32> actionIds;
    for (uint8 i = 1; i <= 3; i++)
    {
        result = WorldDatabase.PQuery("SELECT `action%u_script` FROM `creature_ai_events`", i);

        if (result)
        {
            do
            {
                fields = result->Fetch();
                uint32 scriptId = fields[0].GetUInt32();
                if (scriptId)
                    actionIds.insert(scriptId);
            } while (result->NextRow());
        }
    }

    // Then check if all scripts are in above list of used script Ids.
    for (const auto& itr : sCreatureAIScripts)
    {
        std::set<uint32>::const_iterator itr2 = actionIds.find(itr.first);
        if (itr2 == actionIds.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `creature_ai_scripts` has script (Id: %u) not used by any creature AI events.", itr.first);
    }
}

void ScriptMgr::CheckAllScriptTexts()
{
    CheckScriptTexts(sAreaTriggerScripts);
    CheckScriptTexts(sCreatureAIScripts);
    CheckScriptTexts(sCreatureMovementScripts);
    CheckScriptTexts(sCreatureSpellScripts);
    CheckScriptTexts(sEventScripts);
    CheckScriptTexts(sGameObjectScripts);
    CheckScriptTexts(sGenericScripts);
    CheckScriptTexts(sGossipScripts);
    CheckScriptTexts(sQuestEndScripts);
    CheckScriptTexts(sQuestStartScripts);
    CheckScriptTexts(sSpellScripts);
}

void ScriptMgr::CheckScriptTexts(ScriptMapMap const& scripts)
{
    for (const auto& script : scripts)
    {
        for (ScriptMap::const_iterator itrM = script.second.begin(); itrM != script.second.end(); ++itrM)
        {
            if (itrM->second.command == SCRIPT_COMMAND_TALK)
            {
                for (int i : itrM->second.talk.textId)
                {
                    if (i && !sObjectMgr.GetBroadcastTextLocale(i))
                        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `broadcast_text` is missing text id %u, used in database script id %u.", i, script.first);
                }
            }
        }
    }
}

void ScriptMgr::LoadEventIdScripts()
{
    m_EventIdScripts.clear();                           // need for reload case
    std::unique_ptr<QueryResult> result = WorldDatabase.Query("SELECT `id`, `script_name` FROM `scripted_event_id`");

    uint32 count = 0;

    if (!result)
    {
        BarGoLink bar(1);
        bar.step();

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u scripted event id", count);
        return;
    }

    BarGoLink bar(result->GetRowCount());

    std::set<uint32> eventIds;                              // Store possible event ids

    CollectPossibleEventIds(eventIds);

    do
    {
        ++count;
        bar.step();

        Field* fields = result->Fetch();

        uint32 eventId          = fields[0].GetUInt32();
        char const* scriptName  = fields[1].GetString();

        std::set<uint32>::const_iterator itr = eventIds.find(eventId);
        if (itr == eventIds.end())
            sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Table `scripted_event_id` has id %u not referring to any gameobject_template type 10 data2 field, type 3 data6 field, type 13 data 2 field, type 29 or any spell effect %u or path taxi node data",
                            eventId, SPELL_EFFECT_SEND_EVENT);

        m_EventIdScripts[eventId] = GetScriptId(scriptName);
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u scripted event id", count);
}

void ScriptMgr::LoadScriptNames()
{
    m_scriptNames.emplace_back("");

    BarGoLink bar(6);
    uint32 count = 0;
    char const* tableNames[6] =
    {
        "areatrigger_template",
        "creature_template",
        "gameobject_template",
        "scripted_event_id",
        "spell_template",
        "map_template"
    };

    // item_template.script_name is an optional column (a module's SQL adds it); its names bind item scripts.
    std::vector<char const*> tables(tableNames, tableNames + 6);
    {
        std::unique_ptr<QueryResult> col(WorldDatabase.Query("SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_template' AND COLUMN_NAME = 'script_name'"));
        if (col)
            tables.push_back("item_template");
    }

    for (uint32 i = 0; i < tables.size(); ++i)
    {
        std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT DISTINCT(script_name) FROM %s WHERE script_name <> ''", tables[i]);
        bar.step();

        if (!result)
            continue;

        do
        {
            ++count;
            m_scriptNames.emplace_back((*result)[0].GetString());
        } while (result->NextRow());
    }

    std::sort(m_scriptNames.begin(), m_scriptNames.end());
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %d Script Names", count);
}

uint32 ScriptMgr::GetScriptId(char const* name) const
{
    // use binary search to find the script name in the sorted vector
    // assume "" is the first element
    if (!name)
        return 0;

    ScriptNameMap::const_iterator itr =
        std::lower_bound(m_scriptNames.begin(), m_scriptNames.end(), name);

    if (itr == m_scriptNames.end() || *itr != name)
        return 0;

    return uint32(itr - m_scriptNames.begin());
}

uint32 ScriptMgr::GetEventIdScriptId(uint32 eventId) const
{
    EventIdScriptMap::const_iterator itr = m_EventIdScripts.find(eventId);
    if (itr != m_EventIdScripts.end())
        return itr->second;

    return 0;
}

CreatureAI* ScriptMgr::GetCreatureAI(Creature* pCreature)
{
    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (!pTempScript || !pTempScript->GetAI)
    {
        if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
            if (CreatureAI* ai = script->GetAI(pCreature))
                return ai;

        CreatureAI* ai = nullptr;
        ScriptRegistry<AllCreatureScript>::ForEachWithReturn([&](AllCreatureScript* script)
        {
            ai = script->GetCreatureAI(pCreature);
            return ai != nullptr;
        });

        return ai;
    }

    return pTempScript->GetAI(pCreature);
}

GameObjectAI* ScriptMgr::GetGameObjectAI(GameObject* pGobj)
{
    Script* pTempScript = ScriptFor(pGobj->GetGOInfo()->ScriptId, pGobj);

    if (!pTempScript || !pTempScript->GOGetAI)
    {
        if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGobj->GetGOInfo()->ScriptId, pGobj))
            if (GameObjectAI* ai = script->GetAI(pGobj))
                return ai;

        GameObjectAI* ai = nullptr;
        ScriptRegistry<AllGameObjectScript>::ForEachWithReturn([&](AllGameObjectScript* script)
        {
            ai = script->GetGameObjectAI(pGobj);
            return ai != nullptr;
        });

        return ai;
    }

    return pTempScript->GOGetAI(pGobj);
}

InstanceData* ScriptMgr::CreateInstanceData(Map* pMap)
{
    Script* pTempScript = m_scripts[pMap->GetScriptId()];

    // who made this instance's data is kept: the instance data of another build of a module (or of none) must not be cast by it
    if (!pTempScript || !pTempScript->GetInstanceData)
    {
        if (InstanceMapScript* script = ScriptRegistry<InstanceMapScript>::GetScriptById(pMap->GetScriptId()))
        {
            InstanceData* const data = script->GetInstanceData(pMap);
            if (data)
                McmMapDataPut(pMap, kInstanceMaker, script, nullptr);
            return data;
        }

        return nullptr;
    }

    InstanceData* const data = pTempScript->GetInstanceData(pMap);
    if (data)
        McmMapDataPut(pMap, kInstanceMaker, pTempScript, nullptr);
    return data;
}

SpellScript* ScriptMgr::GetSpellScript(SpellEntry const* pSpell)
{
    Script* pTempScript = m_scripts[pSpell->ScriptId];

    if (!pTempScript || !pTempScript->GetSpellScript)
    {
        if (SpellScriptLoader* script = ScriptRegistry<SpellScriptLoader>::GetScriptById(pSpell->ScriptId))
            return script->GetSpellScript();

        return nullptr;
    }

    return pTempScript->GetSpellScript(pSpell);
}

AuraScript* ScriptMgr::GetAuraScript(SpellEntry const* pSpell)
{
    Script* pTempScript = m_scripts[pSpell->ScriptId];

    if (!pTempScript || !pTempScript->GetAuraScript)
    {
        if (SpellScriptLoader* script = ScriptRegistry<SpellScriptLoader>::GetScriptById(pSpell->ScriptId))
            return script->GetAuraScript();

        return nullptr;
    }

    return pTempScript->GetAuraScript(pSpell);
}

bool ScriptMgr::OnAddonMessage(Player* from, std::string const& msg)
{
    bool consumed = false;
    ScriptRegistry<PlayerScript>::ForEachEnabledHook(PLAYERHOOK_ON_ADDON_MESSAGE,
        [&](PlayerScript* script) { if (!consumed && script->OnAddonMessage(from, msg)) consumed = true; });
    return consumed;
}

bool ScriptMgr::OnGossipHello(Player* pPlayer, Creature* pCreature)
{
    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (pTempScript && pTempScript->pGossipHello)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pGossipHello(pPlayer, pCreature))
            return true;
    }

    if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (script->OnGossipHello(pPlayer, pCreature))
            return true;
    }

    return ScriptRegistry<AllCreatureScript>::ForEachWithReturn([&](AllCreatureScript* script)
    {
        return script->CanCreatureGossipHello(pPlayer, pCreature);
    });
}

bool ScriptMgr::OnGossipHello(Player* pPlayer, GameObject* pGameObject)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pGOGossipHello)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pGOGossipHello(pPlayer, pGameObject))
            return true;
    }

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (script->OnGossipHello(pPlayer, pGameObject))
            return true;
    }

    return ScriptRegistry<AllGameObjectScript>::ForEachWithReturn([&](AllGameObjectScript* script)
    {
        return script->CanGameObjectGossipHello(pPlayer, pGameObject);
    });
}

bool ScriptMgr::OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 sender, uint32 action, char const* code)
{
    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Gossip selection%s, sender: %d, action: %d", code ? " with code" : "", sender, action);

    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (code)
    {
        if (pTempScript && pTempScript->pGossipSelectWithCode)
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            if (pTempScript->pGossipSelectWithCode(pPlayer, pCreature, sender, action, code))
                return true;
        }

        if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            return script->OnGossipSelectCode(pPlayer, pCreature, sender, action, code);
        }
    }
    else
    {
        if (pTempScript && pTempScript->pGossipSelect)
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            if (pTempScript->pGossipSelect(pPlayer, pCreature, sender, action))
                return true;
        }

        if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            return script->OnGossipSelect(pPlayer, pCreature, sender, action);
        }
    }

    return false;
}

bool ScriptMgr::OnGossipSelect(Player* pPlayer, GameObject* pGameObject, uint32 sender, uint32 action, char const* code)
{
    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Gossip selection%s, sender: %d, action: %d", code ? " with code" : "", sender, action);

    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (code)
    {
        if (pTempScript && pTempScript->pGOGossipSelectWithCode)
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            if (pTempScript->pGOGossipSelectWithCode(pPlayer, pGameObject, sender, action, code))
                return true;
        }

        if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            return script->OnGossipSelectCode(pPlayer, pGameObject, sender, action, code);
        }
    }
    else
    {
        if (pTempScript && pTempScript->pGOGossipSelect)
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            if (pTempScript->pGOGossipSelect(pPlayer, pGameObject, sender, action))
                return true;
        }

        if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            return script->OnGossipSelect(pPlayer, pGameObject, sender, action);
        }
    }

    return ScriptRegistry<AllGameObjectScript>::ForEachWithReturn([&](AllGameObjectScript* script)
    {
        return script->CanGameObjectGossipSelect(pPlayer, pGameObject, sender, action, code);
    });
}

bool ScriptMgr::OnQuestAccept(Player* pPlayer, Creature* pCreature, Quest const* pQuest)
{
    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (pTempScript && pTempScript->pQuestAcceptNPC)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pQuestAcceptNPC(pPlayer, pCreature, pQuest))
            return true;
    }

    if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->OnQuestAccept(pPlayer, pCreature, pQuest);
    }

    return false;
}

bool ScriptMgr::OnQuestAccept(Player* pPlayer, GameObject* pGameObject, Quest const* pQuest)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pGOQuestAccept)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pGOQuestAccept(pPlayer, pGameObject, pQuest))
            return true;
    }

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->OnQuestAccept(pPlayer, pGameObject, pQuest);
    }

    return false;
}

bool ScriptMgr::OnQuestRewarded(Player* pPlayer, Creature* pCreature, Quest const* pQuest)
{
    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (pTempScript && pTempScript->pQuestRewardedNPC)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pQuestRewardedNPC(pPlayer, pCreature, pQuest))
            return true;
    }

    if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->OnQuestReward(pPlayer, pCreature, pQuest, 0);
    }

    return false;
}

bool ScriptMgr::OnQuestRewarded(Player* pPlayer, GameObject* pGameObject, Quest const* pQuest)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pQuestRewardedGO)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pQuestRewardedGO(pPlayer, pGameObject, pQuest))
            return true;
    }

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->OnQuestReward(pPlayer, pGameObject, pQuest, 0);
    }

    return false;
}

uint32 ScriptMgr::GetDialogStatus(Player* pPlayer, Creature* pCreature)
{
    Script* pTempScript = ScriptFor(pCreature->GetScriptId(), pCreature);

    if (pTempScript && pTempScript->pNPCDialogStatus)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return pTempScript->pNPCDialogStatus(pPlayer, pCreature);
    }

    if (CreatureScript* script = ScriptObjectFor<CreatureScript>(pCreature->GetScriptId(), pCreature))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->GetDialogStatus(pPlayer, pCreature);
    }

    return DIALOG_STATUS_UNDEFINED;
}

uint32 ScriptMgr::GetDialogStatus(Player* pPlayer, GameObject* pGameObject)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pGODialogStatus)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return pTempScript->pGODialogStatus(pPlayer, pGameObject);
    }

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->GetDialogStatus(pPlayer, pGameObject);
    }

    return DIALOG_STATUS_UNDEFINED;
}

bool ScriptMgr::OnItemUse(Player* pPlayer, Item* pItem, SpellCastTargets& targets)
{
    uint32 const scriptId = pItem->GetProto()->ScriptId;
    Script* pTempScript = scriptId ? ScriptFor(scriptId, pPlayer) : nullptr;

    if (ScriptRegistry<AllItemScript>::ForEachWithReturn([&](AllItemScript* script)
    {
        return script->CanItemUse(pPlayer, pItem, targets);
    }))
        return true;

    if (pTempScript && pTempScript->pItemUse && pTempScript->pItemUse(pPlayer, pItem, targets))
        return true;

    if (ItemScript* script = ScriptObjectFor<ItemScript>(scriptId, pPlayer))
        return script->OnUse(pPlayer, pItem, targets);

    return false;
}

bool ScriptMgr::OnItemUseSpell(Player* pPlayer, Item* pItem, SpellCastTargets const& targets)
{
    uint32 const scriptId = pItem->GetProto()->ScriptId;
    Script* pTempScript = scriptId ? ScriptFor(scriptId, pPlayer) : nullptr;

    if (pTempScript && pTempScript->pItemUseSpell && pTempScript->pItemUseSpell(pPlayer, pItem, targets))
        return true;

    if (ItemScript* script = ScriptObjectFor<ItemScript>(scriptId, pPlayer))
        return script->OnUseSpell(pPlayer, pItem, targets);

    return false;
}

bool ScriptMgr::OnGameObjectOpen(Player* pPlayer, GameObject* pGameObject)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pGOOpen && pTempScript->pGOOpen(pPlayer, pGameObject))
        return true;

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
        return script->OnGossipHello(pPlayer, pGameObject);

    return false;
}

bool ScriptMgr::OnGameObjectUse(Player* pPlayer, GameObject* pGameObject)
{
    Script* pTempScript = ScriptFor(pGameObject->GetGOInfo()->ScriptId, pGameObject);

    if (pTempScript && pTempScript->pGOHello)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        if (pTempScript->pGOHello(pPlayer, pGameObject))
            return true;
    }

    if (GameObjectScript* script = ScriptObjectFor<GameObjectScript>(pGameObject->GetGOInfo()->ScriptId, pGameObject))
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        return script->OnGossipHello(pPlayer, pGameObject);
    }

    return false;
}

bool ScriptMgr::OnAreaTrigger(Player* pPlayer, AreaTriggerEntry const* atEntry)
{
    Script* pTempScript = ScriptFor(atEntry->script_name, pPlayer);

    if (pTempScript && pTempScript->pAreaTrigger && pTempScript->pAreaTrigger(pPlayer, atEntry))
        return true;

    if (AreaTriggerScript* script = ScriptObjectFor<AreaTriggerScript>(atEntry->script_name, pPlayer))
        return script->OnTrigger(pPlayer, atEntry);

    return false;
}

bool ScriptMgr::OnProcessEvent(uint32 eventId, Object* pSource, Object* pTarget, bool isStart)
{
    WorldObject const* const where = pSource && pSource->IsType(TYPEMASK_WORLDOBJECT) ? static_cast<WorldObject const*>(pSource) :
        (pTarget && pTarget->IsType(TYPEMASK_WORLDOBJECT) ? static_cast<WorldObject const*>(pTarget) : nullptr);
    Script* pTempScript = ScriptFor(GetEventIdScriptId(eventId), where);

    // isStart may be false, when event is from taxi node events (arrival=false, departure=true)
    if (pTempScript && pTempScript->pProcessEventId)
        return pTempScript->pProcessEventId(eventId, pSource, pTarget, isStart);

    if (GameEventScript* script = ScriptObjectFor<GameEventScript>(GetEventIdScriptId(eventId), where))
    {
        if (isStart)
            script->OnStart(eventId);
        else
            script->OnStop(eventId);

        return true;
    }

    return false;
}

bool ScriptMgr::OnEffectDummy(WorldObject* pCaster, uint32 spellId, SpellEffectIndex effIndex, Creature* pTarget)
{
    Script* pTempScript = ScriptFor(pTarget->GetScriptId(), pTarget);

    if (!pTempScript || !pTempScript->pEffectDummyCreature)
        return false;

    return pTempScript->pEffectDummyCreature(pCaster, spellId, effIndex, pTarget);
}

bool ScriptMgr::OnEffectDummy(WorldObject* pCaster, uint32 spellId, SpellEffectIndex effIndex, GameObject* pTarget)
{
    Script* pTempScript = ScriptFor(pTarget->GetGOInfo()->ScriptId, pTarget);

    if (!pTempScript || !pTempScript->pEffectDummyGameObj)
        return false;

    return pTempScript->pEffectDummyGameObj(pCaster, spellId, effIndex, pTarget);
}

bool ScriptMgr::OnAuraDummy(Aura const* pAura, bool apply)
{
    Script* pTempScript = ScriptFor(((Creature*)pAura->GetTarget())->GetScriptId(), pAura->GetTarget());

    if (!pTempScript || !pTempScript->pEffectAuraDummy)
        return false;

    return pTempScript->pEffectAuraDummy(pAura, apply);
}

uint32 GetEventIdScriptId(uint32 eventId)
{
    return sScriptMgr.GetEventIdScriptId(eventId);
}

uint32 GetScriptId(char const* name)
{
    return sScriptMgr.GetScriptId(name);
}

char const* GetScriptName(uint32 id)
{
    return sScriptMgr.GetScriptName(id);
}

uint32 GetScriptIdsCount()
{
    return sScriptMgr.GetScriptIdsCount();
}

void ScriptMgr::Initialize()
{
    // Load database (must be called after SD2Config.SetSource).
    LoadDatabase();

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading C++ scripts");
    BarGoLink bar(1);
    bar.step();
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");

    // Resize script ids to needed ammount of assigned ScriptNames (from core)
    m_scripts.resize(GetScriptIdsCount(), nullptr);

    AddScripts();

    // Modules register their script objects here (mangosd sets the loader; tools
    // linking the game library have none).
    if (m_modulesLoaderCallback)
        m_modulesLoaderCallback();
    AddScriptObjectRegistriesAfterDatabaseLoad();
    RebuildIdOwners();

    // Check existance scripts for all registered by core script names
    for (uint32 i = 1; i < GetScriptIdsCount(); ++i)
    {
        if (!m_scripts[i] && !IsScriptObjectBound(i))
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "No script found for script_name '%s'.", GetScriptName(i));
    }

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %i C++ Scripts.", num_sc_scripts);
}

void ScriptMgr::LoadDatabase()
{
    LoadScriptTexts();
    LoadScriptTextsCustom();
    LoadScriptWaypoints();
    LoadEscortData();
}

void ScriptMgr::LoadScriptTexts()
{
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading Script Texts...");
    sObjectMgr.LoadMangosStrings(WorldDatabase, "script_texts", TEXT_SOURCE_TEXT_START, TEXT_SOURCE_TEXT_END, true);

    std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT `entry`, `sound`, `type`, `language`, `emote` FROM `script_texts` WHERE `entry` BETWEEN %i AND %i", TEXT_SOURCE_TEXT_END, TEXT_SOURCE_TEXT_START);

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading Script Texts additional data...");

    if (result)
    {
        BarGoLink bar(result->GetRowCount());
        uint32 uiCount = 0;

        do
        {
            bar.step();
            Field* pFields = result->Fetch();
            StringTextData pTemp;

            int32 iId           = pFields[0].GetInt32();
            pTemp.SoundId     = pFields[1].GetUInt32();
            pTemp.Type        = pFields[2].GetUInt32();
            pTemp.Language    = pFields[3].GetUInt32();
            pTemp.Emote       = pFields[4].GetUInt32();

            if (iId >= 0)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `script_texts` is not a negative value.", iId);
                continue;
            }

            if (pTemp.SoundId)
            {
                if (!sObjectMgr.GetSoundEntry(pTemp.SoundId))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `script_texts` has soundId %u but sound does not exist.", iId, pTemp.SoundId);
            }

            if (!GetLanguageDescByID(pTemp.Language))
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `script_texts` using Language %u but Language does not exist.", iId, pTemp.Language);

            if (pTemp.Type >= CHAT_TYPE_MAX)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `script_texts` has Type %u but this Chat Type does not exist.", iId, pTemp.Type);

            m_mTextDataMap[iId] = pTemp;
            ++uiCount;
        } while (result->NextRow());

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u additional Script Texts data.", uiCount);
    }
    else
    {
        BarGoLink bar(1);
        bar.step();
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 additional Script Texts data. DB table `script_texts` is empty.");
    }
}

void ScriptMgr::LoadScriptTextsCustom()
{
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading Custom Texts...");
    sObjectMgr.LoadMangosStrings(WorldDatabase, "custom_texts", TEXT_SOURCE_CUSTOM_START, TEXT_SOURCE_CUSTOM_END, true);

    std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT `entry`, `sound`, `type`, `language`, `emote` FROM `custom_texts` WHERE `entry` BETWEEN %i AND %i", TEXT_SOURCE_CUSTOM_END, TEXT_SOURCE_CUSTOM_START);

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading Custom Texts additional data...");

    if (result)
    {
        BarGoLink bar(result->GetRowCount());
        uint32 uiCount = 0;

        do
        {
            bar.step();
            Field* pFields = result->Fetch();
            StringTextData pTemp;

            int32 iId              = pFields[0].GetInt32();
            pTemp.SoundId        = pFields[1].GetUInt32();
            pTemp.Type           = pFields[2].GetUInt32();
            pTemp.Language       = pFields[3].GetUInt32();
            pTemp.Emote          = pFields[4].GetUInt32();

            if (iId >= 0)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `custom_texts` is not a negative value.", iId);
                continue;
            }

            if (pTemp.SoundId)
            {
                if (!sObjectMgr.GetSoundEntry(pTemp.SoundId))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `custom_texts` has soundId %u but sound does not exist.", iId, pTemp.SoundId);
            }

            if (!GetLanguageDescByID(pTemp.Language))
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `custom_texts` using Language %u but Language does not exist.", iId, pTemp.Language);

            if (pTemp.Type >= CHAT_TYPE_MAX)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Entry %i in table `custom_texts` has Type %u but this Chat Type does not exist.", iId, pTemp.Type);

            m_mTextDataMap[iId] = pTemp;
            ++uiCount;
        } while (result->NextRow());

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u additional Custom Texts data.", uiCount);
    }
    else
    {
        BarGoLink bar(1);
        bar.step();
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 additional Custom Texts data. DB table `custom_texts` is empty.");
    }
}

void ScriptMgr::LoadScriptWaypoints()
{
    // Drop Existing Waypoint list
    m_mPointMoveMap.clear();

    uint64 uiCreatureCount = 0;

    // Load Waypoints
    std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT COUNT(`entry`) FROM `script_waypoint` GROUP BY `entry`");
    if (result)
    {
        uiCreatureCount = result->GetRowCount();
    }

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loading Script Waypoints for %u creature(s)...", uiCreatureCount);

    result = WorldDatabase.PQuery("SELECT `entry`, `pointid`, `location_x`, `location_y`, `location_z`, `waittime` FROM `script_waypoint` ORDER BY `pointid`");

    if (result)
    {
        BarGoLink bar(result->GetRowCount());
        uint32 uiNodeCount = 0;

        do
        {
            bar.step();
            Field* pFields = result->Fetch();
            ScriptPointMove pTemp;

            pTemp.uiCreatureEntry   = pFields[0].GetUInt32();
            uint32 uiEntry          = pTemp.uiCreatureEntry;
            pTemp.uiPointId         = pFields[1].GetUInt32();
            pTemp.fX                = pFields[2].GetFloat();
            pTemp.fY                = pFields[3].GetFloat();
            pTemp.fZ                = pFields[4].GetFloat();
            pTemp.uiWaitTime        = pFields[5].GetUInt32();

            CreatureInfo const* pCInfo = sObjectMgr.GetCreatureTemplate(pTemp.uiCreatureEntry);

            if (!pCInfo)
            {
                if (!sObjectMgr.IsExistingCreatureId(pTemp.uiCreatureEntry))
                    sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "DB table script_waypoint has waypoint for nonexistant creature entry %u", pTemp.uiCreatureEntry);
                continue;
            }

            if (!pCInfo->script_id)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "DB table script_waypoint has waypoint for creature entry %u, but creature does not have script_name defined and then useless.", pTemp.uiCreatureEntry);

            m_mPointMoveMap[uiEntry].push_back(pTemp);
            ++uiNodeCount;
        } while (result->NextRow());

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u Script Waypoint nodes.", uiNodeCount);
    }
    else
    {
        BarGoLink bar(1);
        bar.step();
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 Script Waypoints. DB table `script_waypoint` is empty.");
    }
}

void ScriptMgr::LoadEscortData()
{
    // Drop Existing Escort list
    m_mEscortDataMap.clear();

    uint64 EscortDataCount = 0;

    std::unique_ptr<QueryResult> pResult = WorldDatabase.PQuery("SELECT `creature_id`, `quest`, `escort_faction` FROM `script_escort_data`");

    if (pResult)
    {
        BarGoLink bar(pResult->GetRowCount());
        do
        {
            bar.step();
            Field* pFields = pResult->Fetch();
            CreatureEscortData pTemp;

            pTemp.uiCreatureEntry    = pFields[0].GetUInt32();
            pTemp.uiQuestEntry       = pFields[1].GetUInt32();
            pTemp.uiEscortFaction    = pFields[2].GetUInt32();

            CreatureInfo const* pCInfo = sObjectMgr.GetCreatureTemplate(pTemp.uiCreatureEntry);

            if (!pCInfo)
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "DB table script_escort_data has data for non-existant creature entry %u", pTemp.uiCreatureEntry);
                continue;
            }

            if (!pCInfo->script_id)
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "DB table script_escort_data has data for creature entry %u, but creature does not have script_name defined and then useless.", pTemp.uiCreatureEntry);

            // Calculate uiLastWaypointEntry, and store in cache
            std::vector<ScriptPointMove> const points = GetPointMoveList(pTemp.uiCreatureEntry);
            if (points.empty())
            {
                sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "NPC %u from script_escort_data has no Waypoint data!", pTemp.uiCreatureEntry);
                continue;
            }
            pTemp.uiLastWaypointEntry = 0;
            std::vector<ScriptPointMove>::const_iterator it;
            for(it = points.begin(); it != points.end(); ++it)
            {
                if (it->uiPointId > pTemp.uiLastWaypointEntry)
                    pTemp.uiLastWaypointEntry = it->uiPointId;
            }
            m_mEscortDataMap[pTemp.uiCreatureEntry] = pTemp;
            ++EscortDataCount;
        } while (pResult->NextRow());

        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u Escort Creature Data", EscortDataCount);
    }
    else
    {
        BarGoLink bar(1);
        bar.step();
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "");
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 Escort Creature Data. DB table `script_escort_data` is empty.");
    }
}

// Boot diagnostic only: the set collected here is read by LoadGenericScripts for its two log checks and by nothing else; no script is
// started or skipped because of it. The rules are those of the Tortoise server's function of the same name; its tables and commands
// that the stock vmangos schema lacks are asked for only when the table exists.
static bool WorldTableExists(char const* table)
{
    std::unique_ptr<QueryResult> result(WorldDatabase.PQuery(
        "SELECT 1 FROM `information_schema`.`tables` WHERE `table_schema` = DATABASE() AND `table_name` = '%s'", table));
    return result != nullptr;
}

// Adds every positive value of the first `columns` columns of the query to the set.
static void CollectGenericIdsFrom(std::set<uint32>& genericIds, uint32 columns, char const* format, char const* table)
{
    std::unique_ptr<QueryResult> result(WorldDatabase.PQuery(format, table));
    if (!result)
        return;
    do
    {
        Field* fields = result->Fetch();
        for (uint32 i = 0; i < columns; ++i)
        {
            int64 const id = fields[i].GetInt64();
            if (id > 0)
                genericIds.insert(uint32(id));
        }
    } while (result->NextRow());
}

void ScriptMgr::CollectPossibleGenericIds(std::set<uint32>& genericIds)
{
    char const* script_tables[12] =
    {
        "areatrigger_scripts",          // upstream table the Tortoise server does not have
        "creature_ai_scripts",
        "creature_movement_scripts",
        "creature_spells_scripts",
        "event_scripts",
        "generic_scripts",
        "gossip_scripts",
        "item_scripts",                 // not in the stock schema
        "gameobject_scripts",
        "spell_scripts",
        "quest_end_scripts",
        "quest_start_scripts"
    };
    for (const auto& script_table : script_tables)
    {
        if (!WorldTableExists(script_table))
            continue;

        // From SCRIPT_COMMAND_START_SCRIPT and SCRIPT_COMMAND_START_SCRIPT_ON_GROUP.
        CollectGenericIdsFrom(genericIds, 4, "SELECT `datalong`, `datalong2`, `datalong3`, `datalong4` FROM `%s` WHERE `command` IN (39, 90)", script_table);
        // From SCRIPT_COMMAND_TERMINATE_SCRIPT with dataint, which cancels a generic script.
        CollectGenericIdsFrom(genericIds, 1, "SELECT `dataint` FROM `%s` WHERE `command`=31 && `dataint`>0", script_table);
        // From SCRIPT_COMMAND_TEMP_SUMMON_CREATURE.
        CollectGenericIdsFrom(genericIds, 1, "SELECT `dataint2` FROM `%s` WHERE `command`=10 && `dataint2`!=0", script_table);
        // From SCRIPT_COMMAND_GO_TIMER (105).
        CollectGenericIdsFrom(genericIds, 1, "SELECT `datalong2` FROM `%s` WHERE `command`=105 && `datalong2`!=0", script_table);
        // From SCRIPT_COMMAND_MAP_TIMER (113).
        CollectGenericIdsFrom(genericIds, 1, "SELECT `datalong` FROM `%s` WHERE `command`=113 && `datalong`!=0", script_table);
        // From SCRIPT_COMMAND_START_SCRIPT_FOR_ALL and SCRIPT_COMMAND_START_SCRIPT_ON_ZONE.
        CollectGenericIdsFrom(genericIds, 1, "SELECT `datalong` FROM `%s` WHERE `command` IN (68, 92) && `datalong`!=0", script_table);
        // From SCRIPT_COMMAND_START_SCRIPT_FOR_ALL's second script (dataint2).
        CollectGenericIdsFrom(genericIds, 1, "SELECT `dataint2` FROM `%s` WHERE `command`=68 && `dataint2`>0", script_table);
        // From SCRIPT_COMMAND_MOVE_TO with an arrival (0x8) or a travel-time (0x10) script.
        CollectGenericIdsFrom(genericIds, 1, "SELECT `dataint2` FROM `%s` WHERE `command`=3 && (`datalong4` & 24)!=0 && `dataint2`>0", script_table);
        // From SCRIPT_COMMAND_START_MAP_EVENT, SCRIPT_COMMAND_ADD_MAP_EVENT_TARGET and SCRIPT_COMMAND_EDIT_MAP_EVENT.
        CollectGenericIdsFrom(genericIds, 2, "SELECT `dataint2`, `dataint4` FROM `%s` WHERE `command` IN (61, 63, 69)", script_table);
    }

    // Tables of the Tortoise server that start a generic script (an area trigger, a map's players, an aura, an instance hook,
    // a game object's use, a game object spawn).
    struct { char const* table; char const* query; } const rows[] =
    {
        { "areatrigger_generic_script",     "SELECT `script_id` FROM `%s`" },
        { "map_player_script",              "SELECT `script_id` FROM `%s`" },
        { "aura_event_script",              "SELECT `script_id` FROM `%s`" },
        { "instance_hook_script",           "SELECT `script_id` FROM `%s`" },
        { "gameobject_use_generic_script",  "SELECT `script_id` FROM `%s` WHERE `script_id` != 0" },
        { "gameobject_spawn_state",         "SELECT `script_id` FROM `%s` WHERE `script_id` != 0" },
    };
    for (auto const& row : rows)
        if (WorldTableExists(row.table))
            CollectGenericIdsFrom(genericIds, 1, row.query, row.table);
}

void ScriptMgr::CollectPossibleEventIds(std::set<uint32>& eventIds)
{
    // Load all possible script entries from gameobjects.
    std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `data2` FROM `gameobject_template` WHERE `type`=10 && `data2` > 0"));
    Field* fields;
    if (result)
    {
        do
        {
            fields = result->Fetch();
            uint32 eventId = fields[0].GetUInt32();
            if (eventId)
                eventIds.insert(eventId);
        } while (result->NextRow());
    }
    result = WorldDatabase.Query("SELECT `data6` FROM `gameobject_template` WHERE `type`=3 && `data6` > 0");
    if (result)
    {
        do
        {
            fields = result->Fetch();
            uint32 eventId = fields[0].GetUInt32();
            if (eventId)
                eventIds.insert(eventId);
        } while (result->NextRow());
    }
    result = WorldDatabase.Query("SELECT `data2` FROM `gameobject_template` WHERE `type`=13 && `data2` > 0");
    if (result)
    {
        do
        {
            fields = result->Fetch();
            uint32 eventId = fields[0].GetUInt32();
            if (eventId)
                eventIds.insert(eventId);
        } while (result->NextRow());
    }
    result = WorldDatabase.Query("SELECT `data4`, `data5`, `data6`, `data7`, `data8`, `data9`, `data10`, `data11` FROM `gameobject_template` WHERE `type`=29");
    if (result)
    {
        do
        {
            fields = result->Fetch();
            uint32 data4 = fields[0].GetUInt32();
            if (data4)
                eventIds.insert(data4);
            uint32 data5 = fields[1].GetUInt32();
            if (data5)
                eventIds.insert(data5);
            uint32 data6 = fields[2].GetUInt32();
            if (data6)
                eventIds.insert(data6);
            uint32 data7 = fields[3].GetUInt32();
            if (data7)
                eventIds.insert(data7);
            uint32 data8 = fields[4].GetUInt32();
            if (data8)
                eventIds.insert(data8);
            uint32 data9 = fields[5].GetUInt32();
            if (data9)
                eventIds.insert(data9);
            uint32 data10 = fields[6].GetUInt32();
            if (data10)
                eventIds.insert(data10);
            uint32 data11 = fields[7].GetUInt32();
            if (data11)
                eventIds.insert(data11);
        } while (result->NextRow());
    }

    // Load all possible script entries from spells.
    for (uint32 i = 1; i < 4; ++i)
    {
        result = WorldDatabase.PQuery("SELECT `effectMiscValue%u` FROM `spell_template` WHERE `effect%u`=61", i, i);

        if (result)
        {
            do
            {
                fields = result->Fetch();
                uint32 eventId = fields[0].GetUInt32();
                if (eventId)
                    eventIds.insert(eventId);
            } while (result->NextRow());
        }
    }

    // Load all possible script entries from spells.
    for (uint32 i = 1; i < sSpellMgr.GetMaxSpellId(); ++i)
    {
        SpellEntry const* spell = sSpellMgr.GetSpellEntry(i);
        if (spell)
        {
            for (uint8 j = 0; j < MAX_EFFECT_INDEX; ++j)
            {
                if (spell->Effect[j] == SPELL_EFFECT_SEND_EVENT)
                {
                    if (spell->EffectMiscValue[j])
                        eventIds.insert(spell->EffectMiscValue[j]);
                }
            }
        }
    }
}

void DoScriptText(int32 textId, WorldObject* pSource, Unit* pTarget, int32 chatTypeOverride)
{
    DoScriptText(textId, pSource, pTarget, chatTypeOverride, 0.0f);
}

void DoScriptText(int32 textId, WorldObject* pSource, Unit* pTarget, int32 chatTypeOverride, float rangeOverride)
{
    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText entry %i, invalid Source pointer.", textId);
        return;
    }

    uint8 chatType;
    uint32 emoteId;
    uint32 languageId;
    uint32 soundId;

    if (textId >= 0)
    {
        if (BroadcastText const* bct = sObjectMgr.GetBroadcastTextLocale(textId))
        {
            chatType = bct->chatType;
            emoteId = bct->emoteId1;
            languageId = bct->languageId;
            soundId = bct->soundId;
        }
        else
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText with source entry %u (TypeId=%u, guid=%u) attempts to process broadcast text id %i, but text id does not exist.", pSource->GetEntry(), pSource->GetTypeId(), pSource->GetGUIDLow(), textId);
            return;
        }
    }
    else
    {
        if (StringTextData const* pData = sScriptMgr.GetTextData(textId))
        {
            chatType = pData->Type;
            emoteId = pData->Emote;
            languageId = pData->Language;
            soundId = pData->SoundId;
        }
        else
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText with source entry %u (TypeId=%u, guid=%u) could not find text entry %i.", pSource->GetEntry(), pSource->GetTypeId(), pSource->GetGUIDLow(), textId);
            return;
        }
    }

    if (chatTypeOverride >= 0)
        chatType = chatTypeOverride;

    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "DoScriptText: textId=%i, soundId=%u, chatType=%u, languageId=%u, emoteId=%u",
        textId, soundId, chatType, languageId, emoteId);

    if (soundId)
    {
        if (sObjectMgr.GetSoundEntry(soundId))
        {
            if (chatType == CHAT_TYPE_ZONE_YELL || chatType == CHAT_TYPE_ZONE_EMOTE)
            {
                if (Map* pZone = pSource->GetMap())
                    pZone->PlayDirectSoundToMap(soundId, pZone->IsContinent() ? pSource->GetZoneId() : 0);
            }
            else
                pSource->PlayDirectSound(soundId);
        }
        else
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText entry %i tried to process invalid sound id %u.", textId, soundId);
    }

    if (emoteId)
    {
        if (pSource->GetTypeId() == TYPEID_UNIT || pSource->GetTypeId() == TYPEID_PLAYER)
            ((Unit*)pSource)->HandleEmoteCommand(emoteId);
        else
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText entry %i tried to process emote for invalid TypeId (%u).", textId, pSource->GetTypeId());
    }

    switch (chatType)
    {
        case CHAT_TYPE_SAY:
            pSource->MonsterSay(textId, languageId, pTarget);
            break;
        case CHAT_TYPE_YELL:
            pSource->MonsterYell(textId, languageId, pTarget);
            break;
        case CHAT_TYPE_TEXT_EMOTE:
            pSource->MonsterTextEmote(textId, pTarget, false, rangeOverride);
            break;
        case CHAT_TYPE_BOSS_EMOTE:
            pSource->MonsterTextEmote(textId, pTarget, true, rangeOverride);
            break;
        case CHAT_TYPE_WHISPER:
            if (pTarget && pTarget->GetTypeId() == TYPEID_PLAYER)
                pSource->MonsterWhisper(textId, pTarget);
            else
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText entry %i cannot whisper without target unit (TYPEID_PLAYER).", textId);

            break;
        case CHAT_TYPE_BOSS_WHISPER:
        {
            if (pTarget && pTarget->GetTypeId() == TYPEID_PLAYER)
                pSource->MonsterWhisper(textId, pTarget, true);
            else
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoScriptText entry %i cannot whisper without target unit (TYPEID_PLAYER).", textId);

            break;
        }
        case CHAT_TYPE_ZONE_YELL:
            pSource->MonsterYellToZone(textId, languageId, pTarget);
            break;
        case CHAT_TYPE_ZONE_EMOTE:
            pSource->MonsterScriptToZone(textId, CHAT_MSG_MONSTER_EMOTE, languageId, pTarget);
            break;
    }
}

void DoOrSimulateScriptTextForMap(int32 textId, uint32 creatureId, Map* pMap, Creature* pSource /*= nullptr*/, Unit* pTarget /*= nullptr*/)
{
    if (!pMap)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoOrSimulateScriptTextForMap call for text %i without a valid map!", textId);
        return;
    }

    if (!creatureId && !pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoOrSimulateScriptTextForMap call for text %i without a valid source!", textId);
        return;
    }

    uint8 chatType;
    uint32 emoteId;
    uint32 languageId;
    uint32 soundId;

    if (textId >= 0)
    {
        if (BroadcastText const* bct = sObjectMgr.GetBroadcastTextLocale(textId))
        {
            chatType = bct->chatType;
            emoteId = bct->emoteId1;
            languageId = bct->languageId;
            soundId = bct->soundId;
        }
        else
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoOrSimulateScriptTextForMap with source entry %u for map %u could not find broadcast text id %i.", creatureId, pMap->GetId(), textId);
            return;
        }
    }
    else
    {
        if (MangosStringLocale const* pData = sObjectMgr.GetMangosStringLocale(textId))
        {
            chatType = pData->Type;
            emoteId = pData->Emote;
            languageId = pData->LanguageId;
            soundId = pData->SoundId;
        }
        else
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoOrSimulateScriptTextForMap with source entry %u for map %u could not find script text entry %i.", creatureId, pMap->GetId(), textId);
            return;
        }
    }

    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "SD2: DoOrSimulateScriptTextForMap: textId=%i, soundId=%u, chatType=%u, languageId=%u, emoteId=%u",
          textId, soundId, chatType, languageId, emoteId);

    uint8 chatMsg;
    switch (chatType)
    {
        case CHAT_TYPE_SAY:
            chatMsg = CHAT_MSG_MONSTER_SAY;
            break;
        case CHAT_TYPE_YELL:
        case CHAT_TYPE_ZONE_YELL:
            chatMsg = CHAT_MSG_MONSTER_YELL;
            break;
        case CHAT_TYPE_TEXT_EMOTE:
        case CHAT_TYPE_ZONE_EMOTE:
            chatMsg = CHAT_MSG_MONSTER_EMOTE;
            break;
        case CHAT_TYPE_BOSS_EMOTE:
            chatMsg = CHAT_MSG_RAID_BOSS_EMOTE;
            break;
        case CHAT_TYPE_WHISPER:
            chatMsg = CHAT_MSG_MONSTER_WHISPER;
            break;
        case CHAT_TYPE_BOSS_WHISPER:
        {
            chatMsg = CHAT_MSG_RAID_BOSS_WHISPER;
            break;
        }
        default:
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "DoSimulateScriptTextForMap entry %i has not supported chat type %u.", textId, chatType);
            return;
        }
    }

    if (soundId)
        pMap->PlayDirectSoundToMap(soundId);
    if (emoteId && pSource)
        pSource->HandleEmote(emoteId);

    pMap->SendMonsterTextToMap(textId, Language(languageId), ChatMsg(chatMsg), creatureId, pSource, pTarget);
}

void Script::RegisterSelf(bool bReportError)
{
    if (uint32 id = sScriptMgr.GetScriptId(Name.c_str()))
    {
        if (g_moduleScope)
            g_moduleScope->legacy.push_back({ id, this, m_scripts[id] });
        m_scripts[id] = this;
        ++num_sc_scripts;
    }
    else
    {
        // Don't report unused generic scripts
        if (bReportError)
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script registering but script_name %s is not assigned in database. Script will not be used.", Name.c_str());

        delete this;
    }
}

// Returns a target based on the type specified.
WorldObject* GetTargetByType(WorldObject* pSource, WorldObject* pTarget, Map* pMap, uint8 targetType, uint32 param1, uint32 param2, SpellEntry const* pSpellEntry)
{
    switch (targetType)
    {
        case TARGET_T_PROVIDED_TARGET:
            return pTarget;
        case TARGET_T_HOSTILE:
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->GetVictim();
            break;
        case TARGET_T_HOSTILE_SECOND_AGGRO:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 1, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM);
            break;
        case TARGET_T_HOSTILE_LAST_AGGRO:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_BOTTOMAGGRO, 0, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM);
            break;
        case TARGET_T_HOSTILE_RANDOM:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM);
            break;
        case TARGET_T_HOSTILE_RANDOM_NOT_TOP:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 1, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM);
            break;
        case TARGET_T_HOSTILE_NEAREST:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_NEAREST, 0, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM);
            break;
        case TARGET_T_HOSTILE_FARTHEST:
            if (Creature* pCreatureSource = ToCreature(pSource))
                return pCreatureSource->SelectAttackingTarget(ATTACKING_TARGET_FARTHEST, 0, pSpellEntry, param1 ? param1 : SELECT_FLAG_NO_TOTEM, float(param2));
            break;
        case TARGET_T_OWNER_OR_SELF:
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->GetCharmerOrOwnerOrSelf();
            break;
        case TARGET_T_OWNER:
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->GetOwner();
            break;
        case TARGET_T_NEAREST_CREATURE_WITH_ENTRY:
        {
            WorldObject* pSearcher;
            if (!((pSearcher = pSource) || (pSearcher = pTarget)))
                return nullptr;
            return pSearcher->FindNearestCreature(param1, param2, true);
        }
        case TARGET_T_RANDOM_CREATURE_WITH_ENTRY:
        {
            WorldObject* pSearcher;
            if (!((pSearcher = pSource) || (pSearcher = pTarget)))
                return nullptr;
            return pSearcher->FindRandomCreature(param1, param2, true, pSearcher->ToCreature());
        }
        case TARGET_T_CREATURE_WITH_GUID:
        {
            if (!pMap)
                return nullptr;
            if (CreatureData const* pCreatureData = sObjectMgr.GetCreatureData(param1))
                return pMap->GetCreature(ObjectGuid(HIGHGUID_UNIT, pCreatureData->creature_id[0], param1));
            break;
        }
        case TARGET_T_CREATURE_FROM_INSTANCE_DATA:
        {
            if (!pMap)
                return nullptr;
            if (InstanceData* pInstanceData = pMap->GetInstanceData())
                return pInstanceData->GetCreature(pInstanceData->GetData64(param1));
            break;
        }
        case TARGET_T_NEAREST_GAMEOBJECT_WITH_ENTRY:
        {
            WorldObject* pSearcher;
            if (!((pSearcher = pSource) || (pSearcher = pTarget)))
                return nullptr;
            return pSearcher->FindNearestGameObject(param1, param2);
        }
        case TARGET_T_RANDOM_GAMEOBJECT_WITH_ENTRY:
        {
            WorldObject* pSearcher;
            if (!((pSearcher = pSource) || (pSearcher = pTarget)))
                return nullptr;
            return pSearcher->FindRandomGameObject(param1, param2);
        }
        case TARGET_T_GAMEOBJECT_WITH_GUID:
        {
            if (!pMap)
                return nullptr;
            if (GameObjectData const* pGameObjectData = sObjectMgr.GetGOData(param1))
                return pMap->GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, pGameObjectData->id, param1));
            break;
        }
        case TARGET_T_GAMEOBJECT_FROM_INSTANCE_DATA:
        {
            if (!pMap)
                return nullptr;
            if (InstanceData* pInstanceData = pMap->GetInstanceData())
                return pInstanceData->GetGameObject(pInstanceData->GetData64(param1));
            break;
        }
        case TARGET_T_FRIENDLY:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->SelectRandomFriendlyTarget(param2 ? ToUnit(pTarget) : nullptr, param1 ? param1 : 30.0f, true);
            break;
        case TARGET_T_FRIENDLY_INJURED:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindLowestHpFriendlyUnit(param1 ? param1 : 30.0f, param2 ? param2 : 50, true);
            break;
        case TARGET_T_FRIENDLY_INJURED_EXCEPT:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindLowestHpFriendlyUnit(param1 ? param1 : 30.0f, param2 ? param2 : 50, true, ToUnit(pTarget));
            break;
        case TARGET_T_FRIENDLY_MISSING_BUFF:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindFriendlyUnitMissingBuff(param1 ? param1 : 30.0f, param2);
            break;
        case TARGET_T_FRIENDLY_MISSING_BUFF_EXCEPT:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindFriendlyUnitMissingBuff(param1 ? param1 : 30.0f, param2, ToUnit(pTarget));
            break;
        case TARGET_T_FRIENDLY_CC:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindFriendlyUnitCC(param1 ? param1 : 30.0f);
            break;
        case TARGET_T_MAP_EVENT_SOURCE:
            if (Map* pMap = pSource ? pSource->GetMap() : (pTarget ? pTarget->GetMap() : nullptr))
                if (ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(param1))
                    return pEvent->GetSourceObject();
            break;
        case TARGET_T_MAP_EVENT_TARGET:
            if (Map* pMap = pSource ? pSource->GetMap() : (pTarget ? pTarget->GetMap() : nullptr))
                if (ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(param1))
                    return pEvent->GetTargetObject();
            break;
        case TARGET_T_MAP_EVENT_EXTRA_TARGET:
            if (Map* pMap = pSource ? pSource->GetMap() : (pTarget ? pTarget->GetMap() : nullptr))
                if (ScriptedEvent const* pEvent = pMap->GetScriptedMapEvent(param1))
                    for (const auto& target : pEvent->m_vTargets)
                        if (WorldObject* pObject = pMap->GetWorldObject(target.target))
                            if (pObject && (pObject->GetEntry() == param2))
                                return pObject;
            break;
        case TARGET_T_NEAREST_PLAYER:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (pSource)
                return pSource->FindNearestPlayer(param1);
            break;
        case TARGET_T_NEAREST_HOSTILE_PLAYER:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindNearestHostilePlayer(param1);
            break;
        case TARGET_T_NEAREST_FRIENDLY_PLAYER:
            if (!param1 && pSpellEntry)
                param1 = sSpellRangeStore.LookupEntry(pSpellEntry->rangeIndex)->maxRange;
            if (Unit* pUnitSource = ToUnit(pSource))
                return pUnitSource->FindNearestFriendlyPlayer(param1);
            break;
    }
    if (targetType >= MCM_TARGET_TYPE_BASE)
        return McmResolveTargetType(targetType, pSource, pTarget, pMap, param1, param2, pSpellEntry);
    return nullptr;
}
