#include "ScriptMgr.h"
#include "McmExtensions.h"
#include "McmHookCall.h"
#include "Conditions.h"
#include "DBCStores.h"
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
        else
            McmNoteModuleOverride();                        // the module registering now cannot be unloaded
        return g_sealed;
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
    if (Sealed("hook subscription"))
        return;
    if (id < MCM_HOOK_WANT_LIMIT)
        g_mcmHookWanted[id] = true;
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
    if (Sealed("script row translator"))
        return;
    if (g_scriptTranslate)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: script row translator refused: one is already registered.");
    else
        g_scriptTranslate = fn;
}

void McmRegisterConditionRowTranslator(McmConditionRowTranslateFn fn)
{
    if (Sealed("condition row translator"))
        return;
    if (g_conditionTranslate)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: condition row translator refused: one is already registered.");
    else
        g_conditionTranslate = fn;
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
    if (Sealed("target type"))
        return;
    TargetEntry& e = g_targets[id - MCM_TARGET_TYPE_BASE];
    if (e.resolve)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: the id is already registered.", (unsigned)id);
    else
        e = TargetEntry{ resolve, check, nullptr };
}

void McmRegisterTargetTypeStep(uint8 id, McmTargetResolveStepFn resolve, McmTargetCheckFn check)
{
    if (id < MCM_TARGET_TYPE_BASE || !resolve)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: ids below %u belong to the core.", (unsigned)id, (unsigned)MCM_TARGET_TYPE_BASE);
        return;
    }
    if (Sealed("target type"))
        return;
    TargetEntry& e = g_targets[id - MCM_TARGET_TYPE_BASE];
    if (e.resolve || e.resolveStep)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: target type %u refused: the id is already registered.", (unsigned)id);
    else
        e = TargetEntry{ nullptr, check, resolve };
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
    if (!Sealed("script flags"))
        g_flagMask |= mask;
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

namespace
{
    std::vector<McmAreaTriggerFn>& AreaTriggerHooks() { static std::vector<McmAreaTriggerFn> v; return v; }
}

void McmRegisterAreaTriggerHook(McmAreaTriggerFn fn)
{
    if (!fn || Sealed("area trigger hook"))
        return;
    AreaTriggerHooks().push_back(fn);
}

namespace
{
    McmChannelLookupByIdFn g_channelById = nullptr;
    McmChannelLookupByNameFn g_channelByName = nullptr;
}

void McmRegisterChannelLookup(McmChannelLookupByIdFn byId, McmChannelLookupByNameFn byName)
{
    if (g_channelById || g_channelByName || Sealed("channel lookup"))
        return;
    g_channelById = byId;
    g_channelByName = byName;
}

ChatChannelsEntry const* McmChannelLookupById(uint32 channelId) { return g_channelById ? g_channelById(channelId) : nullptr; }
ChatChannelsEntry const* McmChannelLookupByName(std::string const& name) { return g_channelByName ? g_channelByName(name) : nullptr; }

namespace
{
    McmVisibilityDistanceFn g_visibilityDistance = nullptr;
    McmVisibleItemEntryFn g_visibleItemEntry = nullptr;
    McmVisibilityFilterFn g_visibilityFilter = nullptr;
    McmSpellTargetFilterFn g_spellTargetFilter = nullptr;
    McmSpellDamageFn g_spellDamage = nullptr;
    McmSkillRaceClassLookupFn g_skillRaceClassLookup = nullptr;
}

void McmRegisterSpellTargetFilter(McmSpellTargetFilterFn fn)
{
    if (!fn || g_spellTargetFilter || Sealed("spell target filter"))
        return;
    g_spellTargetFilter = fn;
}

void McmRegisterSpellDamage(McmSpellDamageFn fn)
{
    if (!fn || g_spellDamage || Sealed("spell damage"))
        return;
    g_spellDamage = fn;
}

bool McmSpellTargetAllowed(Spell const* spell, Unit const* target, uint32 effIndex)
{
    return !g_spellTargetFilter || g_spellTargetFilter(spell, target, effIndex);
}

float McmSpellDamage(Spell const* spell, Unit const* target, uint32 effIndex, float damage)
{
    return g_spellDamage ? g_spellDamage(spell, target, effIndex, damage) : damage;
}

void McmRegisterVisibilityFilter(McmVisibilityFilterFn fn)
{
    if (!fn || g_visibilityFilter || Sealed("visibility filter"))
        return;
    g_visibilityFilter = fn;
}

bool McmVisibleTo(WorldObject const* object, Player const* viewer)
{
    return !g_visibilityFilter || g_visibilityFilter(object, viewer);
}

void McmRegisterVisibleItemEntry(McmVisibleItemEntryFn fn)
{
    if (!fn || g_visibleItemEntry || Sealed("visible item entry"))
        return;
    g_visibleItemEntry = fn;
}

uint32 McmVisibleItemEntry(Item const* item, uint32 entry)
{
    return g_visibleItemEntry ? g_visibleItemEntry(item, entry) : entry;
}

void McmRegisterVisibilityDistance(McmVisibilityDistanceFn fn)
{
    if (!fn || g_visibilityDistance || Sealed("visibility distance"))
        return;
    g_visibilityDistance = fn;
}

float McmVisibilityDistance(WorldObject const* object, float mapDistance)
{
    return g_visibilityDistance ? g_visibilityDistance(object, mapDistance) : mapDistance;
}

void McmRegisterSkillRaceClassLookup(McmSkillRaceClassLookupFn fn)
{
    if (!fn || g_skillRaceClassLookup || Sealed("skill race class lookup"))
        return;
    g_skillRaceClassLookup = fn;
}

SkillRaceClassInfoEntry const* McmSkillRaceClassLookup(uint32 skill, uint8 race, uint8 classId)
{
    return g_skillRaceClassLookup ? g_skillRaceClassLookup(skill, race, classId) : nullptr;
}

bool McmAddWorldSafeLocAlias(uint32 aliasId, uint32 targetId)
{
    if (Sealed("WorldSafeLocs alias"))
        return false;
    return sWorldSafeLocsStore.AddAlias(aliasId, targetId);
}

namespace
{
    // (core id, map the caller expects) -> dbc id; written at start-up only, read-only once the registries are sealed
    std::map<std::pair<uint32, uint32>, uint32>& WorldSafeLocMapAliases() { static std::map<std::pair<uint32, uint32>, uint32> m; return m; }
}

bool McmAddWorldSafeLocMapAlias(uint32 id, uint32 mapId, uint32 targetId)
{
    if (Sealed("WorldSafeLocs map alias"))
        return false;
    WorldSafeLocsEntry const* target = sWorldSafeLocsStore.LookupEntry(targetId);
    if (!target || target->map_id != mapId)
        return false;
    return WorldSafeLocMapAliases().emplace(std::make_pair(id, mapId), targetId).second;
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
    for (McmAreaTriggerFn fn : AreaTriggerHooks())
        fn(player, triggerId);
}

namespace
{
    McmWorldHooks g_worldHooks;
    bool g_worldHooksSet = false;
}
void McmRegisterWorldHooks(McmWorldHooks const& hooks)
{
    if (g_worldHooksSet || Sealed("world hooks"))
        return;
    g_worldHooks = hooks;
    g_worldHooksSet = true;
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
    if (Sealed("content phase name"))
        return;
    if (!PatchNames().emplace(id, name).second)
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: content phase %u refused: the id is already named.", id);
}

char const* McmGetPatchName(uint32 id)
{
    auto const it = PatchNames().find(id);
    return it == PatchNames().end() ? nullptr : it->second.c_str();
}
