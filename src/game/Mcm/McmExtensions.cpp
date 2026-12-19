#include "ScriptMgr.h"
#include "McmExtensions.h"
#include "McmSwap.h"
#include "McmHookCall.h"
#include "Conditions.h"
#include "DBCStores.h"
#include "Log.h"
#include "Maps/ScriptCommands.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    struct CommandEntry
    {
        McmScriptCommandFn run = nullptr;
        McmScriptCommandCheckFn check = nullptr;
        std::string owner;
    };
    struct ConditionEntryReg { uint8 target; McmConditionMeetsFn meets; McmConditionValidFn valid; };

    std::map<uint32, CommandEntry>& Commands() { static std::map<uint32, CommandEntry> m; return m; }
    std::map<int32, ConditionEntryReg>& Conditions() { static std::map<int32, ConditionEntryReg> m; return m; }
    std::vector<McmScriptLoaderFn>& Loaders() { static std::vector<McmScriptLoaderFn> v; return v; }
    McmScriptCommandFn g_override[SCRIPT_COMMAND_MAX] = {};
    bool g_sealed = false;
    std::string g_extScope;

    struct RuntimeSlotBase
    {
        virtual ~RuntimeSlotBase() = default;
        virtual bool CanUnregister(std::string const& modKey, std::string& reason) const = 0;
        virtual void Unregister(std::string const& modKey) = 0;
    };

    struct ModuleExtRecord
    {
        std::set<uint32> wantedHooks;
        std::vector<RuntimeSlotBase*> slots;
        std::set<uint32> commandIds;
        bool hasAreaTriggers = false;
        std::vector<std::string> startupOnly;
        bool rejectedRuntime = false;
    };

    std::map<std::string, ModuleExtRecord>& ModuleExts() { static std::map<std::string, ModuleExtRecord> m; return m; }

    bool CheckNotSealed(char const* what, bool rejectRuntimeModule = false)
    {
        if (!g_sealed)
            return true;
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: %s registered after start-up refused: the registries are sealed once the world has started.", what);
        if (rejectRuntimeModule && !g_extScope.empty())
            ModuleExts()[g_extScope].rejectedRuntime = true;
        return false;
    }

    void NoteStartupOnly(char const* what)
    {
        if (g_extScope.empty() || !what || !*what)
            return;
        auto& list = ModuleExts()[g_extScope].startupOnly;
        if (std::find(list.begin(), list.end(), what) == list.end())
            list.emplace_back(what);
    }

    template<class T>
    struct RuntimeSlot : RuntimeSlotBase
    {
        char const* label;
        T active{};
        T previous{};
        std::string owner;
        bool registered = false;

        explicit RuntimeSlot(char const* l) : label(l) {}

        bool Register(T value)
        {
            if (g_sealed && g_extScope.empty())
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: %s registered after start-up refused: the registries are sealed once the world has started.", label);
                return false;
            }
            std::string const newOwner = g_extScope.empty() ? std::string("<core>") : g_extScope;
            if (registered && owner != newOwner)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: %s refused: already registered by %s.", label, owner.c_str());
                return false;
            }
            if (!registered)
                previous = active;
            active = value;
            owner = newOwner;
            registered = true;
            if (!g_extScope.empty())
            {
                auto& slots = ModuleExts()[g_extScope].slots;
                if (std::find(slots.begin(), slots.end(), this) == slots.end())
                    slots.push_back(this);
            }
            return true;
        }

        bool CanUnregister(std::string const& modKey, std::string& reason) const override
        {
            if (!registered || owner == modKey)
                return true;
            reason = std::string("cannot be unloaded: its ") + label + " slot was overwritten by " + owner;
            return false;
        }

        void Unregister(std::string const& modKey) override
        {
            if (registered && owner == modKey)
            {
                active = previous;
                previous = T{};
                owner.clear();
                registered = false;
            }
        }
    };

    std::set<std::string> g_hookOwners[MCM_HOOK_WANT_LIMIT];
    bool g_hookPermanent[MCM_HOOK_WANT_LIMIT] = {};
}

namespace mcm_swap
{
    void SetExtensionModuleScope(char const* moduleKey)
    {
        g_extScope = moduleKey ? moduleKey : "";
    }

    bool HasRejectedRuntimeExtension(char const* moduleKey)
    {
        if (!moduleKey || !*moduleKey)
            return false;
        auto const itr = ModuleExts().find(moduleKey);
        return itr != ModuleExts().end() && itr->second.rejectedRuntime;
    }

    bool CanUnregisterModuleExtensions(char const* moduleKey, std::string& refusal)
    {
        if (!moduleKey || !*moduleKey)
            return true;
        auto const itr = ModuleExts().find(moduleKey);
        if (itr == ModuleExts().end())
            return true;
        if (!itr->second.startupOnly.empty())
        {
            std::string list;
            for (std::string const& what : itr->second.startupOnly)
            {
                if (!list.empty())
                    list += ", ";
                list += what;
            }
            refusal = "cannot be unloaded: it registered startup-only extensions (" + list + "), which only a restart takes out";
            return false;
        }
        for (RuntimeSlotBase const* slot : itr->second.slots)
            if (!slot->CanUnregister(itr->first, refusal))
                return false;
        for (uint32 id : itr->second.commandIds)
        {
            auto const cmd = Commands().find(id);
            if (cmd != Commands().end() && cmd->second.owner != itr->first)
            {
                refusal = "cannot be unloaded: its script command " + std::to_string(id) + " was overwritten by " +
                          (cmd->second.owner.empty() ? std::string("<core>") : cmd->second.owner);
                return false;
            }
        }
        return true;
    }

    void NoteLegacyModuleOverride(char const* moduleKey)
    {
        if (!moduleKey || !*moduleKey)
            return;
        auto& list = ModuleExts()[moduleKey].startupOnly;
        char const* const what = "legacy hook/override";
        if (std::find(list.begin(), list.end(), what) == list.end())
            list.emplace_back(what);
    }
}

void McmSealRegistries()
{
    g_sealed = true;
}

// ---- guarded hooks (Mcm/McmHooks.h, Mcm/McmHookCall.h) ---------------------------------------------------------------------
bool g_mcmHookWanted[MCM_HOOK_WANT_LIMIT] = {};

void McmWantHook(uint32 id)
{
    if (g_sealed && g_extScope.empty())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: hook subscription registered after start-up refused: the registries are sealed once the world has started.");
        return;
    }
    if (id < MCM_HOOK_WANT_LIMIT)
    {
        if (!g_extScope.empty())
        {
            g_hookOwners[id].insert(g_extScope);
            ModuleExts()[g_extScope].wantedHooks.insert(id);
        }
        else
            g_hookPermanent[id] = true;
        g_mcmHookWanted[id] = true;
    }
}

void McmRegisterScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check)
{
    if (id < MCM_SCRIPT_COMMAND_BASE || !run)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: ids below %u belong to the core.", id, (unsigned)MCM_SCRIPT_COMMAND_BASE);
        return;
    }
    if (id == SCRIPT_COMMAND_DISABLED)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: the id is reserved (the core marks a disabled script row with it).", id);
        return;
    }
    if (!CheckNotSealed("script command"))
        return;
    std::string const owner = g_extScope.empty() ? std::string("<core>") : g_extScope;
    if (!Commands().emplace(id, CommandEntry{ run, check, owner }).second)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: the id is already registered (ids are claimed first come, by one module).", id);
        return;
    }
    if (!g_extScope.empty())
        ModuleExts()[g_extScope].commandIds.insert(id);
}

void McmOverrideScriptCommand(uint32 id, McmScriptCommandFn run, McmScriptCommandCheckFn check)
{
    if (id >= MCM_SCRIPT_COMMAND_BASE || !run)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command override %u refused: ids from %u are registered with McmRegisterScriptCommand.", id, (unsigned)MCM_SCRIPT_COMMAND_BASE);
        return;
    }
    if (!CheckNotSealed("script command override", true))
        return;
    if (id < SCRIPT_COMMAND_MAX)
    {
        if (g_override[id])
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command override %u refused: the id is already overridden.", id);
        else
        {
            g_override[id] = run;
            NoteStartupOnly("script command override");
        }
        return;
    }
    std::string const owner = g_extScope.empty() ? std::string("<core>") : g_extScope;
    if (!Commands().emplace(id, CommandEntry{ run, check, owner }).second)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script command %u refused: the id is already registered.", id);
        return;
    }
    NoteStartupOnly("script command override");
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

namespace
{
    McmScriptRowTranslateFn g_scriptTranslate = nullptr;
    McmConditionRowTranslateFn g_conditionTranslate = nullptr;
    struct TargetEntry { McmTargetResolveFn resolve; McmTargetCheckFn check; McmTargetResolveStepFn resolveStep; };
    thread_local ScriptInfo const* g_targetStep = nullptr;
    TargetEntry g_targets[256 - MCM_TARGET_TYPE_BASE] = {};
    uint32 g_flagMask = 0;
}

namespace { McmScriptLoaderFn g_earlyLoader = nullptr; }
void McmSetEarlyModuleLoader(McmScriptLoaderFn loader) { g_earlyLoader = loader; }
void McmRunEarlyModuleLoader() { if (g_earlyLoader) g_earlyLoader(); }

void McmRegisterScriptRowTranslator(McmScriptRowTranslateFn fn)
{
    if (!CheckNotSealed("script row translator", true))
        return;
    if (g_scriptTranslate)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script row translator refused: one is already registered.");
    else if (fn)
    {
        g_scriptTranslate = fn;
        NoteStartupOnly("script row translator");
    }
}

void McmRegisterConditionRowTranslator(McmConditionRowTranslateFn fn)
{
    if (!CheckNotSealed("condition row translator", true))
        return;
    if (g_conditionTranslate)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition row translator refused: one is already registered.");
    else if (fn)
    {
        g_conditionTranslate = fn;
        NoteStartupOnly("condition row translator");
    }
}

void McmTranslateScriptRow(char const* table, ScriptInfo& row)
{
    if (g_scriptTranslate)
        g_scriptTranslate(table, row);
}

void McmTranslateConditionRow(uint32 entry, ConditionEntry& cond)
{
    if (g_conditionTranslate)
        g_conditionTranslate(entry, cond);
}

void McmRegisterTargetType(uint8 id, McmTargetResolveFn resolve, McmTargetCheckFn check)
{
    if (id < MCM_TARGET_TYPE_BASE || !resolve)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: ids below %u belong to the core.", (unsigned)id, (unsigned)MCM_TARGET_TYPE_BASE);
        return;
    }
    if (!CheckNotSealed("target type", true))
        return;
    TargetEntry& e = g_targets[id - MCM_TARGET_TYPE_BASE];
    if (e.resolve || e.resolveStep)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: the id is already registered.", (unsigned)id);
    else
    {
        e = TargetEntry{ resolve, check, nullptr };
        NoteStartupOnly("target type");
    }
}

void McmRegisterTargetTypeStep(uint8 id, McmTargetResolveStepFn resolve, McmTargetCheckFn check)
{
    if (id < MCM_TARGET_TYPE_BASE || !resolve)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: ids below %u belong to the core.", (unsigned)id, (unsigned)MCM_TARGET_TYPE_BASE);
        return;
    }
    if (!CheckNotSealed("target type", true))
        return;
    TargetEntry& e = g_targets[id - MCM_TARGET_TYPE_BASE];
    if (e.resolve || e.resolveStep)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: the id is already registered.", (unsigned)id);
    else
    {
        e = TargetEntry{ nullptr, check, resolve };
        NoteStartupOnly("target type");
    }
}

void McmSetTargetStep(ScriptInfo const* step) { g_targetStep = step; }

bool McmTargetTypeKnown(uint8 id)
{
    return id >= MCM_TARGET_TYPE_BASE && (g_targets[id - MCM_TARGET_TYPE_BASE].resolve || g_targets[id - MCM_TARGET_TYPE_BASE].resolveStep);
}

bool McmTargetTypeCheck(uint8 id, uint32 param1, uint32 param2, char const* table, uint32 tableEntry)
{
    if (!McmTargetTypeKnown(id))
        return false;
    McmTargetCheckFn check = g_targets[id - MCM_TARGET_TYPE_BASE].check;
    return !check || check(param1, param2, table, tableEntry);
}

WorldObject* McmResolveTargetType(uint8 id, WorldObject* source, WorldObject* target, Map* map, uint32 param1, uint32 param2, SpellEntry const* spell)
{
    if (!McmTargetTypeKnown(id))
        return nullptr;
    TargetEntry const& e = g_targets[id - MCM_TARGET_TYPE_BASE];
    return e.resolveStep ? e.resolveStep(source, target, map, param1, param2, spell, g_targetStep) : e.resolve(source, target, map, param1, param2, spell);
}

void McmRegisterScriptFlags(uint32 mask)
{
    if (!CheckNotSealed("script flags", true) || !mask)
        return;
    g_flagMask |= mask;
    NoteStartupOnly("script flags");
}

uint32 McmScriptFlagMask()
{
    return g_flagMask;
}

void McmRegisterCondition(int32 type, uint8 targetRequirement, McmConditionMeetsFn meets, McmConditionValidFn valid)
{
    if (type < MCM_CONDITION_BASE || !meets)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition type %i refused: types below %i belong to the core.", type, (int)MCM_CONDITION_BASE);
        return;
    }
    if (!CheckNotSealed("condition", true))
        return;
    if (!Conditions().emplace(type, ConditionEntryReg{ targetRequirement, meets, valid }).second)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition type %i refused: the id is already registered.", type);
        return;
    }
    NoteStartupOnly("condition");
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
    if (!loader || !CheckNotSealed("script loader", true))
        return;
    for (McmScriptLoaderFn known : Loaders())
        if (known == loader)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script loader registered twice, the second is refused.");
            return;
        }
    Loaders().push_back(loader);
    NoteStartupOnly("script loader");
}

void McmRunScriptLoaders()
{
    for (McmScriptLoaderFn loader : Loaders())
        loader();
}

namespace
{
    struct AreaTriggerHookEntry { std::string owner; McmAreaTriggerFn fn; };
    std::vector<AreaTriggerHookEntry>& AreaTriggerHooks() { static std::vector<AreaTriggerHookEntry> v; return v; }
}

void McmRegisterAreaTriggerHook(McmAreaTriggerFn fn)
{
    if (!fn)
        return;
    if (g_sealed && g_extScope.empty())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: area trigger hook registered after start-up refused: the registries are sealed once the world has started.");
        return;
    }
    for (AreaTriggerHookEntry const& entry : AreaTriggerHooks())
        if (entry.owner == g_extScope && entry.fn == fn)
            return;
    AreaTriggerHooks().push_back({ g_extScope, fn });
    if (!g_extScope.empty())
        ModuleExts()[g_extScope].hasAreaTriggers = true;
}

namespace
{
    // namespace-scope objects: the hot lookups below read them without a function-local static's init guard
    struct ChannelLookupFns
    {
        McmChannelLookupByIdFn byId = nullptr;
        McmChannelLookupByNameFn byName = nullptr;
    };
    RuntimeSlot<ChannelLookupFns> g_ChannelSlot("channel lookup");
    RuntimeSlot<ChannelLookupFns>& ChannelSlot() { return g_ChannelSlot; }
    RuntimeSlot<McmVisibilityDistanceFn> g_VisibilityDistanceSlot("visibility distance");
    RuntimeSlot<McmVisibilityDistanceFn>& VisibilityDistanceSlot() { return g_VisibilityDistanceSlot; }
    RuntimeSlot<McmVisibleItemEntryFn> g_VisibleItemEntrySlot("visible item entry");
    RuntimeSlot<McmVisibleItemEntryFn>& VisibleItemEntrySlot() { return g_VisibleItemEntrySlot; }
    RuntimeSlot<McmVisibilityFilterFn> g_VisibilityFilterSlot("visibility filter");
    RuntimeSlot<McmVisibilityFilterFn>& VisibilityFilterSlot() { return g_VisibilityFilterSlot; }
    RuntimeSlot<McmSpellTargetFilterFn> g_SpellTargetFilterSlot("spell target filter");
    RuntimeSlot<McmSpellTargetFilterFn>& SpellTargetFilterSlot() { return g_SpellTargetFilterSlot; }
    RuntimeSlot<McmSpellDamageFn> g_SpellDamageSlot("spell damage");
    RuntimeSlot<McmSpellDamageFn>& SpellDamageSlot() { return g_SpellDamageSlot; }
    RuntimeSlot<McmSkillRaceClassLookupFn> g_SkillRaceClassSlot("skill race class lookup");
    RuntimeSlot<McmSkillRaceClassLookupFn>& SkillRaceClassSlot() { return g_SkillRaceClassSlot; }
}

void McmRegisterChannelLookup(McmChannelLookupByIdFn byId, McmChannelLookupByNameFn byName)
{
    if (!byId && !byName)
        return;
    ChannelSlot().Register(ChannelLookupFns{ byId, byName });
}

ChatChannelsEntry const* McmChannelLookupById(uint32 channelId) { return ChannelSlot().active.byId ? ChannelSlot().active.byId(channelId) : nullptr; }
ChatChannelsEntry const* McmChannelLookupByName(std::string const& name) { return ChannelSlot().active.byName ? ChannelSlot().active.byName(name) : nullptr; }

void McmRegisterSpellTargetFilter(McmSpellTargetFilterFn fn)
{
    if (fn)
        SpellTargetFilterSlot().Register(fn);
}

void McmRegisterSpellDamage(McmSpellDamageFn fn)
{
    if (fn)
        SpellDamageSlot().Register(fn);
}

bool McmSpellTargetAllowed(Spell const* spell, Unit const* target, uint32 effIndex)
{
    return !SpellTargetFilterSlot().active || SpellTargetFilterSlot().active(spell, target, effIndex);
}

float McmSpellDamage(Spell const* spell, Unit const* target, uint32 effIndex, float damage)
{
    return SpellDamageSlot().active ? SpellDamageSlot().active(spell, target, effIndex, damage) : damage;
}

void McmRegisterVisibilityFilter(McmVisibilityFilterFn fn)
{
    if (fn)
        VisibilityFilterSlot().Register(fn);
}

bool McmVisibleTo(WorldObject const* object, Player const* viewer)
{
    return !VisibilityFilterSlot().active || VisibilityFilterSlot().active(object, viewer);
}

void McmRegisterVisibleItemEntry(McmVisibleItemEntryFn fn)
{
    if (fn)
        VisibleItemEntrySlot().Register(fn);
}

uint32 McmVisibleItemEntry(Item const* item, uint32 entry)
{
    return VisibleItemEntrySlot().active ? VisibleItemEntrySlot().active(item, entry) : entry;
}

void McmRegisterVisibilityDistance(McmVisibilityDistanceFn fn)
{
    if (fn)
        VisibilityDistanceSlot().Register(fn);
}

float McmVisibilityDistance(WorldObject const* object, float mapDistance)
{
    return VisibilityDistanceSlot().active ? VisibilityDistanceSlot().active(object, mapDistance) : mapDistance;
}

void McmRegisterSkillRaceClassLookup(McmSkillRaceClassLookupFn fn)
{
    if (fn)
        SkillRaceClassSlot().Register(fn);
}

SkillRaceClassInfoEntry const* McmSkillRaceClassLookup(uint32 skill, uint8 race, uint8 classId)
{
    return SkillRaceClassSlot().active ? SkillRaceClassSlot().active(skill, race, classId) : nullptr;
}

bool McmAddWorldSafeLocAlias(uint32 aliasId, uint32 targetId)
{
    if (!CheckNotSealed("WorldSafeLocs alias", true))
        return false;
    if (!sWorldSafeLocsStore.AddAlias(aliasId, targetId))
        return false;
    NoteStartupOnly("WorldSafeLocs alias");
    return true;
}

namespace
{
    // (core id, map the caller expects) -> dbc id; written at start-up only, read-only once the registries are sealed
    std::map<std::pair<uint32, uint32>, uint32>& WorldSafeLocMapAliases() { static std::map<std::pair<uint32, uint32>, uint32> m; return m; }
}

bool McmAddWorldSafeLocMapAlias(uint32 id, uint32 mapId, uint32 targetId)
{
    if (!CheckNotSealed("WorldSafeLocs map alias", true))
        return false;
    WorldSafeLocsEntry const* target = sWorldSafeLocsStore.LookupEntry(targetId);
    if (!target || target->map_id != mapId)
        return false;
    if (!WorldSafeLocMapAliases().emplace(std::make_pair(id, mapId), targetId).second)
        return false;
    NoteStartupOnly("WorldSafeLocs map alias");
    return true;
}

WorldSafeLocsEntry const* McmWorldSafeLocOnMap(uint32 id, uint32 mapId)
{
    auto const& aliases = WorldSafeLocMapAliases();
    if (!aliases.empty())
    {
        auto itr = aliases.find(std::make_pair(id, mapId));
        if (itr != aliases.end())
            return sWorldSafeLocsStore.LookupEntry(itr->second);
    }
    return sWorldSafeLocsStore.LookupEntry(id);
}

void McmRunAreaTriggerHooks(Player* player, uint32 triggerId)
{
    for (AreaTriggerHookEntry const& entry : AreaTriggerHooks())
        entry.fn(player, triggerId);
}

namespace
{
    McmWorldHooks g_worldHooks;
    bool g_worldHooksSet = false;
}
void McmRegisterWorldHooks(McmWorldHooks const& hooks)
{
    if (!CheckNotSealed("world hooks", true))
        return;
    if (g_worldHooksSet)
        return;
    g_worldHooks = hooks;
    g_worldHooksSet = true;
    NoteStartupOnly("world hooks");
}
McmWorldHooks const* McmGetWorldHooks()
{
    return g_worldHooksSet ? &g_worldHooks : nullptr;
}

namespace
{
    std::map<uint32, std::string>& PatchNames() { static std::map<uint32, std::string> m; return m; }
}

void McmRegisterPatchName(uint32 id, char const* name)
{
    if (id <= 10 || id > 255 || !name || !*name)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: content phase %u refused: ids 11 to 255 with a name only (0 to 10 belong to the core).", id);
        return;
    }
    if (!CheckNotSealed("content phase name", true))
        return;
    if (!PatchNames().emplace(id, name).second)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: content phase %u refused: the id is already named.", id);
        return;
    }
    NoteStartupOnly("content phase name");
}

char const* McmGetPatchName(uint32 id)
{
    auto const it = PatchNames().find(id);
    return it == PatchNames().end() ? nullptr : it->second.c_str();
}

namespace mcm_swap
{
    void UnregisterModuleExtensions(char const* moduleKey)
    {
        if (!moduleKey || !*moduleKey)
            return;
        auto const itr = ModuleExts().find(moduleKey);
        if (itr == ModuleExts().end())
            return;
        std::string const key = itr->first;
        for (uint32 id : itr->second.wantedHooks)
        {
            g_hookOwners[id].erase(key);
            g_mcmHookWanted[id] = g_hookPermanent[id] || !g_hookOwners[id].empty();
        }
        for (RuntimeSlotBase* slot : itr->second.slots)
            slot->Unregister(key);
        for (uint32 id : itr->second.commandIds)
        {
            auto const cmd = Commands().find(id);
            if (cmd != Commands().end() && cmd->second.owner == key)
                Commands().erase(cmd);
        }
        if (itr->second.hasAreaTriggers)
        {
            auto& triggers = AreaTriggerHooks();
            triggers.erase(std::remove_if(triggers.begin(), triggers.end(),
                [&](AreaTriggerHookEntry const& entry) { return entry.owner == key; }), triggers.end());
        }
        ModuleExts().erase(itr);
    }
}
