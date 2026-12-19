// Standalone unit test for per-module extension tracking and unregister/reload in src/game/Mcm/McmExtensions.cpp.
// Compile and run (from repo root, inside a VS x64 developer prompt):
//   cl /nologo /EHsc /std:c++17 /I src/game/Mcm tools/mcm/handlers_unload_test.cpp /Fe:handlers_unload_test.exe && handlers_unload_test.exe
#define MANGOSSERVER_COMMON_H
#define _SCRIPTMGR_H
#define MANGOS_MCM_HOOK_CALL_H
#define MANGOS_CONDITIONS_H
#define MANGOS_DBCSTORES_H
#define MANGOSSERVER_LOG_H
#define __SCRIPT_COMMANDS_H

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

typedef std::uint8_t uint8;
typedef std::uint16_t uint16;
typedef std::uint32_t uint32;
typedef std::uint64_t uint64;
typedef std::int32_t int32;

struct ScriptInfo
{
    uint32 command = 0;
};

#define SCRIPT_COMMAND_MAX 200
#define SCRIPT_COMMAND_DISABLED 9999

class ConditionEntry
{
public:
    int32 m_type = 0;
    int32 McmType() const { return m_type; }
};

struct WorldSafeLocsEntry
{
    uint32 ID = 0;
    uint32 map_id = 0;
};

class MockLog
{
public:
    template <class... Args>
    void Out(int, int, char const*, Args const&...) {}
};
#define LOG_BASIC 0
#define LOG_LVL_ERROR 0
static MockLog sLog;

class MockWorldSafeLocsStore
{
public:
    std::map<uint32, WorldSafeLocsEntry> entries;
    std::map<uint32, uint32> aliases;

    WorldSafeLocsEntry const* LookupEntry(uint32 id) const
    {
        auto it = entries.find(id);
        if (it != entries.end())
            return &it->second;
        auto al = aliases.find(id);
        if (al != aliases.end())
        {
            auto target = entries.find(al->second);
            return target != entries.end() ? &target->second : nullptr;
        }
        return nullptr;
    }

    bool AddAlias(uint32 aliasId, uint32 targetId)
    {
        if (!LookupEntry(targetId) || LookupEntry(aliasId))
            return false;
        aliases[aliasId] = targetId;
        return true;
    }
};
static MockWorldSafeLocsStore sWorldSafeLocsStore;

#include "McmHooks.h"
#include "McmExtensions.h"

extern bool g_mcmHookWanted[MCM_HOOK_WANT_LIMIT];
inline bool McmHookWanted(uint32 id) { return id < MCM_HOOK_WANT_LIMIT && g_mcmHookWanted[id]; }

#include "../../src/game/Mcm/McmExtensions.cpp"

struct ChatChannelsEntry { uint32 id; };
struct SkillRaceClassInfoEntry { uint32 skill; };

namespace
{
    int g_failures = 0;

    void Check(bool cond, char const* label)
    {
        if (!cond)
        {
            std::printf("FAIL: %s\n", label);
            ++g_failures;
        }
        else
            std::printf("PASS: %s\n", label);
    }

    ChatChannelsEntry g_chanA{ 101 }, g_chanB{ 102 };
    SkillRaceClassInfoEntry g_srcA{ 7 }, g_srcB{ 8 };
    int g_triggerA = 0, g_triggerB = 0;
    int g_cmdCalls = 0;

    ChatChannelsEntry const* ChanByIdA(uint32) { return &g_chanA; }
    ChatChannelsEntry const* ChanByIdB(uint32) { return &g_chanB; }
    ChatChannelsEntry const* ChanByNameA(std::string const&) { return &g_chanA; }
    ChatChannelsEntry const* ChanByNameB(std::string const&) { return &g_chanB; }

    uint32 ItemA(Item const*, uint32 e) { return e + 1000; }
    uint32 ItemB(Item const*, uint32 e) { return e + 2000; }
    float VisDistA(WorldObject const*, float d) { return d + 10.0f; }
    float VisDistB(WorldObject const*, float d) { return d + 20.0f; }
    bool VisFilterA(WorldObject const*, Player const*) { return false; }
    float SpellDmgA(Spell const*, Unit const*, uint32, float d) { return d * 2.0f; }
    bool SpellTgtA(Spell const*, Unit const*, uint32) { return false; }
    SkillRaceClassInfoEntry const* SrcLookupA(uint32, uint8, uint8) { return &g_srcA; }
    SkillRaceClassInfoEntry const* SrcLookupB(uint32, uint8, uint8) { return &g_srcB; }

    void AreaTrigA(Player*, uint32) { ++g_triggerA; }
    void AreaTrigB(Player*, uint32) { ++g_triggerB; }

    bool RunCmd1001(Map*, ScriptInfo const&, WorldObject*, WorldObject*) { ++g_cmdCalls; return true; }
    bool CheckCmd1001(ScriptInfo const&, char const*) { return true; }
    bool RunOverride0(Map*, ScriptInfo const&, WorldObject*, WorldObject*) { return true; }
    bool MeetsCond(ConditionEntry const&, WorldObject const*, Map const*, WorldObject const*) { return true; }
    void TransScript(char const*, ScriptInfo&) {}
    void TransCond(uint32, ConditionEntry&) {}
    WorldObject* ResolveTgt(WorldObject*, WorldObject*, Map*, uint32, uint32, SpellEntry const*) { return nullptr; }
    void LoaderFn() {}
}

int main()
{
    sWorldSafeLocsStore.entries[1] = WorldSafeLocsEntry{ 1, 0 };

    // 1. Shared McmWantHook across two modules + permanent subscriber
    {
        mcm_swap::ExtensionScopeGuard s1("mod-xp-rules");
        McmWantHook(MCM_HOOK_PLAYER_QUEST_XP);
        McmWantHook(MCM_HOOK_CREATURE_KILL_XP);
    }
    {
        mcm_swap::ExtensionScopeGuard s2("mod-challenge-modes");
        McmWantHook(MCM_HOOK_PLAYER_QUEST_XP);
    }
    McmWantHook(MCM_HOOK_HONOR_ADD); // permanent (outside module scope before seal)

    // 2. Single slots (startup)
    {
        mcm_swap::ExtensionScopeGuard s("mod-chat-channels");
        McmRegisterChannelLookup(&ChanByIdA, &ChanByNameA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-competing-channels");
        McmRegisterChannelLookup(&ChanByIdB, &ChanByNameB); // first-wins: refused
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-transmog");
        McmRegisterVisibleItemEntry(&ItemA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-dynamic-visibility");
        McmRegisterVisibilityDistance(&VisDistA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-phase-quest");
        McmRegisterVisibilityFilter(&VisFilterA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-spell-tw-tables");
        McmRegisterSpellDamage(&SpellDmgA);
        McmRegisterSpellTargetFilter(&SpellTgtA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-skill-race-class-mod");
        McmRegisterSkillRaceClassLookup(&SrcLookupA);
    }

    // 3. Area triggers across two scopes
    {
        mcm_swap::ExtensionScopeGuard s("mod-trig-a");
        McmRegisterAreaTriggerHook(&AreaTrigA);
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-trig-b");
        McmRegisterAreaTriggerHook(&AreaTrigB);
    }

    // 4. Script command (mod-real style OnStartup before seal)
    {
        mcm_swap::ExtensionScopeGuard s("mod-real");
        McmRegisterScriptCommand(1001, &RunCmd1001, &CheckCmd1001);
    }

    // 5. Startup-only kinds (extensions module + WorldSafeLocs + legacy override)
    {
        mcm_swap::ExtensionScopeGuard s("mod-ext");
        McmOverrideScriptCommand(0, &RunOverride0);
        McmRegisterCondition(MCM_CONDITION_BASE + 4, 0, &MeetsCond);
        McmRegisterScriptRowTranslator(&TransScript);
        McmRegisterConditionRowTranslator(&TransCond);
        McmRegisterTargetType(MCM_TARGET_TYPE_BASE, &ResolveTgt);
        McmRegisterScriptFlags(0x20);
        McmRegisterScriptLoader(&LoaderFn);
        McmWorldHooks wh{};
        McmRegisterWorldHooks(wh);
        McmRegisterPatchName(17, "Patch 1.18.1");
    }
    {
        mcm_swap::ExtensionScopeGuard s("mod-world-safe-locs");
        Check(McmAddWorldSafeLocAlias(610, 1), "startup WorldSafeLocs alias succeeds");
    }
    mcm_swap::NoteLegacyModuleOverride("mod-legacy");

    McmSealRegistries();

    // Outside module scope after seal must fail
    McmWantHook(MCM_HOOK_UNIT_KILLED);
    Check(!McmHookWanted(MCM_HOOK_UNIT_KILLED), "late McmWantHook outside scope refused");
    {
        mcm_swap::ExtensionScopeGuard s("mod-real");
        McmRegisterScriptCommand(1002, &RunCmd1001, &CheckCmd1001);
    }
    Check(!McmScriptCommandKnown(1002), "late McmRegisterScriptCommand in runtime scope stays refused");

    // Verify shared hooks unload sequence: xp-rules -> quest_xp stays true; challenge-modes -> clears
    std::string refusal;
    Check(McmHookWanted(MCM_HOOK_PLAYER_QUEST_XP) && McmHookWanted(MCM_HOOK_CREATURE_KILL_XP), "both hooks wanted initially");
    Check(mcm_swap::CanUnregisterModuleExtensions("mod-xp-rules", refusal), "xp-rules can unload");
    mcm_swap::UnregisterModuleExtensions("mod-xp-rules");
    Check(McmHookWanted(MCM_HOOK_PLAYER_QUEST_XP), "shared hook stays wanted while challenge-modes loaded");
    Check(!McmHookWanted(MCM_HOOK_CREATURE_KILL_XP), "exclusive hook cleared after xp-rules unload");
    Check(McmHookWanted(MCM_HOOK_HONOR_ADD), "permanent hook stays wanted");

    Check(mcm_swap::CanUnregisterModuleExtensions("mod-challenge-modes", refusal), "challenge-modes can unload");
    mcm_swap::UnregisterModuleExtensions("mod-challenge-modes");
    Check(!McmHookWanted(MCM_HOOK_PLAYER_QUEST_XP), "shared hook cleared once last owner unloads");

    // Runtime reload of xp-rules re-enables shared hook
    {
        mcm_swap::ExtensionScopeGuard s("mod-xp-rules");
        McmWantHook(MCM_HOOK_PLAYER_QUEST_XP);
    }
    Check(McmHookWanted(MCM_HOOK_PLAYER_QUEST_XP), "runtime reload re-enables wanted hook");

    // Verify single slots restore & reload
    Check(McmChannelLookupById(27) == &g_chanA, "first-wins channel lookup A stands");
    Check(mcm_swap::CanUnregisterModuleExtensions("mod-competing-channels", refusal), "rejected second module can unload");
    Check(mcm_swap::CanUnregisterModuleExtensions("mod-chat-channels", refusal), "chat-channels can unload");
    mcm_swap::UnregisterModuleExtensions("mod-chat-channels");
    Check(McmChannelLookupById(27) == nullptr && McmChannelLookupByName("World") == nullptr, "channel lookup restored to null on unload");
    {
        mcm_swap::ExtensionScopeGuard s("mod-chat-channels");
        McmRegisterChannelLookup(&ChanByIdB, &ChanByNameB);
    }
    Check(McmChannelLookupById(27) == &g_chanB && McmChannelLookupByName("World") == &g_chanB, "channel lookup reloads new pointer B");

    Check(McmVisibleItemEntry(nullptr, 5) == 1005, "visible item entry A active");
    mcm_swap::UnregisterModuleExtensions("mod-transmog");
    Check(McmVisibleItemEntry(nullptr, 5) == 5, "visible item entry restored to identity on unload");
    {
        mcm_swap::ExtensionScopeGuard s("mod-transmog");
        McmRegisterVisibleItemEntry(&ItemB);
    }
    Check(McmVisibleItemEntry(nullptr, 5) == 2005, "visible item entry reloads B");

    Check(McmVisibilityDistance(nullptr, 50.0f) == 60.0f, "visibility distance A active");
    mcm_swap::UnregisterModuleExtensions("mod-dynamic-visibility");
    Check(McmVisibilityDistance(nullptr, 50.0f) == 50.0f, "visibility distance restored on unload");
    {
        mcm_swap::ExtensionScopeGuard s("mod-dynamic-visibility");
        McmRegisterVisibilityDistance(&VisDistB);
    }
    Check(McmVisibilityDistance(nullptr, 50.0f) == 70.0f, "visibility distance reloads B");

    Check(!McmVisibleTo(nullptr, nullptr), "visibility filter A active");
    mcm_swap::UnregisterModuleExtensions("mod-phase-quest");
    Check(McmVisibleTo(nullptr, nullptr), "visibility filter restored to true");

    Check(McmSpellDamage(nullptr, nullptr, 0, 10.0f) == 20.0f && !McmSpellTargetAllowed(nullptr, nullptr, 0), "spell-tw-tables active");
    mcm_swap::UnregisterModuleExtensions("mod-spell-tw-tables");
    Check(McmSpellDamage(nullptr, nullptr, 0, 10.0f) == 10.0f && McmSpellTargetAllowed(nullptr, nullptr, 0), "spell-tw-tables restored");

    Check(McmSkillRaceClassLookup(1, 1, 1) == &g_srcA, "skill race class lookup A active");
    mcm_swap::UnregisterModuleExtensions("mod-skill-race-class-mod");
    Check(McmSkillRaceClassLookup(1, 1, 1) == nullptr, "skill race class lookup restored");
    {
        mcm_swap::ExtensionScopeGuard s("mod-skill-race-class-mod");
        McmRegisterSkillRaceClassLookup(&SrcLookupB);
    }
    Check(McmSkillRaceClassLookup(1, 1, 1) == &g_srcB, "skill race class lookup reloads B");

    // Area triggers
    McmRunAreaTriggerHooks(nullptr, 1);
    Check(g_triggerA == 1 && g_triggerB == 1, "both area triggers fire");
    mcm_swap::UnregisterModuleExtensions("mod-trig-a");
    McmRunAreaTriggerHooks(nullptr, 1);
    Check(g_triggerA == 1 && g_triggerB == 2, "unloaded area trigger no longer fires");

    // Script command erase + unknown id safe path
    ScriptInfo si{ 1001 };
    Check(McmScriptCommandKnown(1001) && McmScriptCommandCheck(si, "t") && McmRunScriptCommand(nullptr, si, nullptr, nullptr) && g_cmdCalls == 1, "command 1001 active");
    Check(mcm_swap::CanUnregisterModuleExtensions("mod-real", refusal), "mod-real can unload");
    mcm_swap::UnregisterModuleExtensions("mod-real");
    Check(!McmScriptCommandKnown(1001) && !McmScriptCommandCheck(si, "t") && !McmRunScriptCommand(nullptr, si, nullptr, nullptr) && g_cmdCalls == 1, "erased command 1001 takes safe not-registered path");

    // Startup-only refusals + runtime alias rejection
    Check(!mcm_swap::CanUnregisterModuleExtensions("mod-ext", refusal) && !refusal.empty(), "startup extensions module refused with reason");
    Check(!mcm_swap::CanUnregisterModuleExtensions("mod-world-safe-locs", refusal) && refusal.find("WorldSafeLocs alias") != std::string::npos, "mod-world-safe-locs unload refused naming alias");
    Check(!mcm_swap::CanUnregisterModuleExtensions("mod-legacy", refusal) && !refusal.empty(), "legacy override refused with reason");
    {
        mcm_swap::ExtensionScopeGuard s("mod-wsl-late");
        Check(!McmAddWorldSafeLocAlias(611, 1), "runtime WorldSafeLocs alias returns false");
    }
    Check(mcm_swap::HasRejectedRuntimeExtension("mod-wsl-late"), "runtime WorldSafeLocs alias flags load rollback");

    // 6. Rejected runtime load rollback (g_moduleClose + UnregisterModuleExtensions), then load again
    {
        struct MockLoadedModule
        {
            std::string name;
            bool scriptsAdded = false;
            bool retired = false;
            int version = 0;
        };
        std::vector<MockLoadedModule> hostModules;
        std::map<std::string, int> scriptRecords;
        int buildVersion = 0;
        bool failDbHook = true;
        bool callSealedAlias = false;

        auto openFn = [&](char const* mod) -> bool
        {
            for (auto& m : hostModules)
                if (m.name == mod && !m.retired)
                    return true;
            ++buildVersion;
            hostModules.push_back({ mod, true, false, buildVersion });
            McmRegisterVisibilityFilter(&VisFilterA);
            return true;
        };
        auto closeFn = [&](char const* mod) -> bool
        {
            for (auto& m : hostModules)
                if (m.name == mod && !m.retired)
                {
                    m.retired = true;
                    m.scriptsAdded = false;
                    return true;
                }
            return true;
        };
        auto loadWhileRunning = [&](char const* mod) -> bool
        {
            if (scriptRecords.count(mod))
                return false;
            scriptRecords[mod] = 1;
            mcm_swap::ExtensionScopeGuard scope(mod);
            bool const libraryOpened = openFn(mod);
            bool opened = libraryOpened;
            if (opened)
            {
                if (failDbHook)
                    opened = false;
                else if (callSealedAlias && McmAddWorldSafeLocAlias(612, 1))
                    opened = false;
                if (opened && mcm_swap::HasRejectedRuntimeExtension(mod))
                    opened = false;
            }
            if (!opened)
            {
                mcm_swap::UnregisterModuleExtensions(mod);
                scriptRecords.erase(mod);
                if (libraryOpened)
                    closeFn(mod);
                return false;
            }
            return true;
        };

        // Case A: rejected because OnLoadCustomDatabaseTable fails/throws -> retired, then second load succeeds
        Check(!loadWhileRunning("mod-retry"), "rejected runtime load (db hook) returns false");
        Check(McmVisibleTo(nullptr, nullptr), "rejected load rolled back visibility filter");
        Check(scriptRecords.count("mod-retry") == 0, "rejected load erased script record");
        Check(hostModules.size() == 1 && hostModules.back().retired && !hostModules.back().scriptsAdded, "rejected load retired host LoadedModule");

        // Case B: rejected because module called startup-only alias while sealed -> retired, then fixed build succeeds
        failDbHook = false;
        callSealedAlias = true;
        Check(!loadWhileRunning("mod-retry"), "rejected runtime load (sealed alias) returns false");
        Check(!mcm_swap::HasRejectedRuntimeExtension("mod-retry"), "rollback clears rejectedRuntime flag");
        Check(hostModules.size() == 2 && hostModules.back().retired && !hostModules.back().scriptsAdded, "second rejected load retired its LoadedModule");

        // Third load without rejection opens fresh copy & loads cleanly
        callSealedAlias = false;
        Check(loadWhileRunning("mod-retry"), "load after rejected load succeeds");
        Check(hostModules.size() == 3 && hostModules.back().version == 3 && !hostModules.back().retired, "load after rejection opened new module copy");
        Check(!McmVisibleTo(nullptr, nullptr), "load after rejection re-registered visibility filter");
        Check(mcm_swap::CanUnregisterModuleExtensions("mod-retry", refusal), "reloaded module can now unload cleanly");
        mcm_swap::UnregisterModuleExtensions("mod-retry");
        scriptRecords.erase("mod-retry");
        closeFn("mod-retry");
        Check(McmVisibleTo(nullptr, nullptr), "unload after rejected-then-loaded restores visibility filter");
    }

    // Also verify UnregisterModuleExtensions clears rejectedRuntime so a retry without runtime alias works
    mcm_swap::UnregisterModuleExtensions("mod-wsl-late");
    Check(!mcm_swap::HasRejectedRuntimeExtension("mod-wsl-late"), "rollback clears rejectedRuntime flag for retry");

    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
