// mod-tortoise-db-scripts: the rows layer of the script engine as a module of an upstream core. Registers the TW script commands over the core's
// override registry (ids below SCRIPT_COMMAND_MAX replace the core handler, the others are claimed), the rows layer loaders, and prints
// the list of TW-only features this core cannot carry.
#include "McmTwDefine.h"
#include <set>
#include <string>
#include "McmScriptCommon.h"
#include "McmProfile.h"
#include "Mcm/McmExtensions.h"
#include "ScriptObjects.h"
#include "Log.h"
#include "AI/CreatureAI.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "ObjectMgr.h"
#include "World.h"
#include "Mcm/McmStore.h"
#include "Mcm/McmHooks.h"
#include "McmTwGenericInstance.h"
#include "Spells/SpellAuras.h"

// TwScriptInfo is the row the TW loader fills: the core's ScriptInfo must be no smaller, and the handlers read it in place.
static_assert(sizeof(TwScriptInfo) <= sizeof(ScriptInfo), "TwScriptInfo does not fit the core's ScriptInfo");

namespace McmTw { void ReportScriptBoot(); void PointArrived(Creature* creature, uint32 pointId); }
namespace
{
    template<bool (Map::*F)(TwScriptInfo const&, WorldObject*, WorldObject*)>
    bool Tramp(Map* map, ScriptInfo const& script, WorldObject* source, WorldObject* target)
    {
        return (map->*F)(reinterpret_cast<TwScriptInfo const&>(script), source, target);
    }
    #define TW_CMD(id, name) McmOverrideScriptCommand(id, &Tramp<&Map::ScriptCommand_##name>)

    char const* const kUnsupported[] = {
        "CancelGenericScript",
        "ScriptsProcessNow",
        "AddSpellCooldown",
        "RemoveAllSpellCooldown",
        "ClearHealthLink",
        "SetThreatPool",
        "SetRememberedUnit",
        "SetHealthLink",
        "GetItemScriptItem",
        "SetXYSpeed",
        "SetSwingCast",
        "SetSightAggroNoHeight",
        "SetScriptRegenState",
        "SetSavedVariableMemoryOnly",
        "SetNoSightAggro",
        "SetMeleeSpell",
        "SetMeleePicker",
        "SetEventSpacing",
        "SetCasterChaseHysteresis",
        "SetCallsForHelp",
        "RecordLootLedger",
        "IsPlayerInQueue",
        "GetThreatPool",
        "FindLedgerItem",
        "ClearMeleePicker",
        "ClearItemScriptItem",
        "AddSavedVariable",
        "ThreatPoolJoin",
        "ThreatPoolLeave",
    };

    // `mcm_drop_legacy_script`: upstream C++ creature classes whose script_name the TW DB keeps for a behaviour that TW coded
    // differently. The core registers the upstream class by that name and it wins over the rows, so a creature template naming
    // one of them is given no script and EventAI instead: the creature_ai_events rows of the package then drive it.
    void DropLegacyScripts()
    {
        std::set<std::string> names;
        std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'mcm_drop_legacy_script'"));
        if (table)
        {
            std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `script_name` FROM `mcm_drop_legacy_script`"));
            if (result)
                do
                    names.insert(result->Fetch()[0].GetCppString());
                while (result->NextRow());
        }
        if (names.empty())
            return;

        uint32 dropped = 0;
        for (auto const& entry : sObjectMgr.GetCreatureInfoMap())
        {
            CreatureInfo* info = entry.second.get();
            if (!info->script_id || !names.count(sScriptMgr.GetScriptName(info->script_id)))
                continue;
            info->script_id = 0;
            info->ai_name = "EventAI";
            ++dropped;
        }
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> mcm_drop_legacy_script: %u creature templates freed from %u upstream script names, now EventAI", dropped, (unsigned)names.size());
    }

    // MCM condition SCRIPT_REGISTERED (type 1300): value1 = a creature entry; true when that template's script_name is served by a loaded
    // module (a CreatureScript registered under its script id). With the C++ module absent the name is unregistered (or freed by
    // DropLegacyScripts) and the condition is false, so rows gated on its reverse fire only then: one database, C++ present runs C++, absent runs rows.
    constexpr int32 MCM_COND_SCRIPT_REGISTERED = MCM_CONDITION_BASE + 300;

    bool ScriptRegisteredMeets(ConditionEntry const& cond, WorldObject const*, Map const*, WorldObject const*)
    {
        CreatureInfo const* info = sObjectMgr.GetCreatureTemplate(uint32(cond.McmValue(1)));
        return info && info->script_id && ScriptRegistry<CreatureScript>::GetScriptById(info->script_id);
    }

    bool ScriptRegisteredValid(ConditionEntry const& cond)
    {
        return sObjectMgr.GetCreatureTemplate(uint32(cond.McmValue(1))) != nullptr;
    }

    // MCM condition RACE_CLASS (type 1014): TW's copy of type 14. The core's validator accepts only the race bits of the vanilla playable
    // races, TW's playable races also have the goblin (256) and blood elf (512) bits; the match is the core's own (value1 race mask, value2 class mask).
    constexpr int32 MCM_COND_RACE_CLASS = MCM_CONDITION_BASE + 14;
    constexpr uint32 kTwRaceMaskExtra = 0x100 | 0x200;

    bool RaceClassMeets(ConditionEntry const& cond, WorldObject const* target, Map const*, WorldObject const*)
    {
        Player const* player = target ? target->ToPlayer() : nullptr;
        if (!player)
            return false;
        uint32 const races = uint32(cond.McmValue(1)), classes = uint32(cond.McmValue(2));
        return (!races || (player->GetRaceMask() & races)) && (!classes || (player->GetClassMask() & classes));
    }

    bool RaceClassValid(ConditionEntry const& cond)
    {
        uint32 const races = uint32(cond.McmValue(1)), classes = uint32(cond.McmValue(2));
        if (!races && !classes)
            return false;
        if (races && !(races & (RACEMASK_ALL_PLAYABLE | kTwRaceMaskExtra)))
            return false;
        return !classes || (classes & CLASSMASK_ALL_PLAYABLE);
    }

    void LoadTwTables()
    {
        McmSetSpellListTurtleTiming(true);      // the Turtle spell-list batch timing belongs to this module, not to the core
        DropLegacyScripts();
        sMcmTw.LoadScriptPolygons();
        sMcmTw.LoadInstanceDataSlots();
        sMcmTw.LoadAreaTriggerGenericScripts();
        sMcmTw.LoadMapPlayerScripts();
        sMcmTw.LoadAuraEventScripts();
        sMcmTw.LoadInstanceHookScripts();
        McmTw::ReportScriptBoot();
    }

    class TwWorldScript : public WorldScript
    {
    public:
        TwWorldScript() : WorldScript("mod_tortoise_db_scripts_world", { WORLDHOOK_ON_STARTUP }) {}
        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            // the lab's .lab instance done: only the rows instance data of the map the game master stands on answers
            if (id != MCM_HOOK_LAB_ENCOUNTER || !args || args->size < sizeof(McmHookLabEncounter))
                return false;
            McmHookLabEncounter* const hook = const_cast<McmHookLabEncounter*>(static_cast<McmHookLabEncounter const*>(args));
            Map* const map = static_cast<Map*>(hook->map);
            McmGenericInstanceData* const data = map ? dynamic_cast<McmGenericInstanceData*>(map->GetInstanceData()) : nullptr;
            if (!data)
                return false;
            McmLabEncounterArgs labArgs{ sizeof(McmLabEncounterArgs), hook->type, static_cast<Player*>(hook->gm), false };
            if (!data->OnMcmHook(hook->phase ? MCM_HOOK_LAB_ENCOUNTER_DONE : MCM_HOOK_LAB_ENCOUNTER_OFFERED, &labArgs))
                return false;
            hook->offered = labArgs.offered ? 1 : 0;
            return true;
        }
        void OnStartup() override
        {
            std::string list;
            for (char const* n : kUnsupported) { if (!list.empty()) list += ", "; list += n; }
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-tortoise-db-scripts] rows layer on a core without the TW members: %u features are inert (%s)", (unsigned)(sizeof(kUnsupported) / sizeof(kUnsupported[0])), list.c_str());
        }
    };
}

namespace McmTw { void RegisterTranslators(); }

// The extension registrations (script commands, row translators, flags, loaders) go before the world tables are read: the core opens the
// module early and calls this entry; the script objects follow in Addmod_tortoise_db_scriptsScripts. A core that does not know the early entry reaches it
// from Addmod_tortoise_db_scriptsScripts.
static void TwAreaTriggerHook(Player* player, uint32 triggerId)
{
    sMcmTw.StartAreaTriggerGenericScripts(player, triggerId);
}

namespace
{
    // the countdowns of a map's tick rows, one set per map (the maps update on several threads)
    struct TwTickTimers { std::vector<uint32> timers; };

    void TwMapPlayer(Player* player, Map* map, uint32 event)
    {
        sMcmTw.StartMapPlayerScripts(player, map, event ? McmTwScripts::MAP_PLAYER_LEAVE : McmTwScripts::MAP_PLAYER_ENTER);
    }
    void TwMapUpdate(Map* map, uint32 diff)
    {
        sMcmTw.UpdateMapPlayerTicks(map, McmMapData<TwTickTimers>(map, "mod-tortoise-db-scripts.ticks").timers, diff);
    }
    void TwAuraEvent(Aura* aura, uint32 event)
    {
        sMcmTw.StartAuraEventScripts(aura, McmTwScripts::AuraEvent(event));
    }
    bool TwHasAuraEvent(uint32 spellId, uint32 effIndex, uint32 event)
    {
        return sMcmTw.HasAuraEventScript(spellId, effIndex, McmTwScripts::AuraEvent(event));
    }
    void TwAuraDispel(SpellAuraHolder* holder)
    {
        sMcmTw.StartAuraDispelScripts(holder);
    }
    void TwAuraDispelAfter(uint32 spellId, Unit* target, uint64 casterRaw)
    {
        sMcmTw.StartAuraDispelAfterScripts(spellId, target, ObjectGuid(casterRaw));
    }
    // GAP: only a map with instance_data_slot rows gets the store; a map with instance_hook_script rows alone does not (no per-map test of those yet)
    InstanceData* TwInstanceData(Map* map)
    {
        return sMcmTw.GetInstanceDataSlots(map->GetId()) ? new McmGenericInstanceData(map) : nullptr;
    }
}

static void RegisterExtensions()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    McmTw::RegisterTranslators();
    McmRegisterAreaTriggerHook(&TwAreaTriggerHook);
    McmWorldHooks world = {};
    world.mapPlayer = &TwMapPlayer;
    world.mapUpdate = &TwMapUpdate;
    world.auraEvent = &TwAuraEvent;
    world.hasAuraEvent = &TwHasAuraEvent;
    world.auraDispel = &TwAuraDispel;
    world.auraDispelAfter = &TwAuraDispelAfter;
    world.instanceData = &TwInstanceData;
    world.pointArrived = &McmTw::PointArrived;
    McmRegisterWorldHooks(world);
    // content phase 17 = Turtle 1.18.1, empty (no rows of its own: the row filters read it as the last core phase); 11..16 (1.15.0 .. 1.18.0) stay unnamed
    McmRegisterPatchName(17, "Patch 1.18.1: Nightmares of Ursol");
    TW_CMD(0, Talk);
    TW_CMD(1, Emote);
    TW_CMD(2, FieldSet);
    TW_CMD(3, MoveTo);
    TW_CMD(4, ModifyFlags);
    TW_CMD(5, InterruptCasts);
    TW_CMD(6, TeleportTo);
    TW_CMD(7, QuestExplored);
    TW_CMD(8, KillCredit);
    TW_CMD(9, RespawnGameObject);
    TW_CMD(10, SummonCreature);
    TW_CMD(11, OpenDoor);
    TW_CMD(12, CloseDoor);
    TW_CMD(13, ActivateGameObject);
    TW_CMD(14, RemoveAura);
    TW_CMD(15, CastSpell);
    TW_CMD(16, PlaySound);
    TW_CMD(17, CreateItem);
    TW_CMD(18, DespawnCreature);
    TW_CMD(19, SetEquipment);
    TW_CMD(20, SetMovementType);
    TW_CMD(21, SetActiveObject);
    TW_CMD(22, SetFaction);
    TW_CMD(23, Morph);
    TW_CMD(24, Mount);
    TW_CMD(25, SetRun);
    TW_CMD(26, AttackStart);
    TW_CMD(27, UpdateEntry);
    TW_CMD(28, SetStandState);
    TW_CMD(29, ModifyThreat);
    TW_CMD(30, SendTaxiPath);
    TW_CMD(31, TerminateScript);
    TW_CMD(32, TerminateCondition);
    TW_CMD(33, Evade);
    TW_CMD(34, SetHomePosition);
    TW_CMD(35, TurnTo);
    TW_CMD(36, MeetingStone);
    TW_CMD(37, SetData);
    TW_CMD(38, SetData64);
    TW_CMD(39, StartScript);
    TW_CMD(40, RemoveItem);
    TW_CMD(41, RemoveGameObject);
    TW_CMD(42, SetMeleeAttack);
    TW_CMD(43, SetCombatMovement);
    TW_CMD(44, SetPhase);
    TW_CMD(45, SetPhaseRandom);
    TW_CMD(46, SetPhaseRange);
    TW_CMD(47, Flee);
    TW_CMD(48, DealDamage);
    TW_CMD(49, ZoneCombatPulse);
    TW_CMD(50, CallForHelp);
    TW_CMD(51, SetSheath);
    TW_CMD(52, Invincibility);
    TW_CMD(53, GameEvent);
    TW_CMD(54, ServerVariable);
    TW_CMD(55, CreatureSpells);
    TW_CMD(56, RemoveGuardians);
    TW_CMD(57, AddSpellCooldown);
    TW_CMD(58, RemoveSpellCooldown);
    TW_CMD(59, SetReactState);
    TW_CMD(60, StartWaypoints);
    TW_CMD(61, StartMapEvent);
    TW_CMD(62, EndMapEvent);
    TW_CMD(63, AddMapEventTarget);
    TW_CMD(64, RemoveMapEventTarget);
    TW_CMD(65, SetMapEventData);
    TW_CMD(66, SendMapEvent);
    TW_CMD(67, SetDefaultMovement);
    TW_CMD(68, StartScriptForAll);
    TW_CMD(69, EditMapEvent);
    TW_CMD(70, FailQuest);
    TW_CMD(71, RespawnCreature);
    TW_CMD(72, AssistUnit);
    TW_CMD(73, CombatStop);
    TW_CMD(74, AddAura);
    TW_CMD(75, AddThreat);
    TW_CMD(76, SummonObject);
    TW_CMD(77, SetFly);
    TW_CMD(78, JoinCreatureGroup);
    TW_CMD(79, LeaveCreatureGroup);
    TW_CMD(80, SetGoState);
    TW_CMD(81, DespawnGameObject);
    TW_CMD(82, LoadGameObject);
    TW_CMD(83, QuestCredit);
    TW_CMD(84, SetGossipMenu);
    TW_CMD(85, SendScriptEvent);
    TW_CMD(86, SetPvP);
    TW_CMD(87, ResetDoorOrButton);
    TW_CMD(88, SetCommandState);
    TW_CMD(89, PlayCustomAnim);
    TW_CMD(90, StartScriptOnGroup);
    TW_CMD(91, LoadCreatureSpawn);
    TW_CMD(92, StartScriptOnZone);
    TW_CMD(93, TakeMoney);
    TW_CMD(94, SetHealth);
    TW_CMD(95, UnitState);
    TW_CMD(96, SetWeather);
    TW_CMD(97, ModifyReputation);
    TW_CMD(98, ThreatStore);
    TW_CMD(99, ThreatCopy);
    TW_CMD(100, SetRespawnDelay);
    TW_CMD(101, SpellImmunity);
    TW_CMD(102, SetEventSpacing);
    TW_CMD(103, SetVisibility);
    TW_CMD(104, SetHealthMark);
    TW_CMD(105, GoTimer);
    TW_CMD(106, CombatHold);
    TW_CMD(107, RememberUnit);
    TW_CMD(108, SetSpeedRate);
    TW_CMD(109, SetBaseDamage);
    TW_CMD(110, SetLootBlock);
    TW_CMD(111, SendWorldState);
    TW_CMD(112, SetDetection);
    TW_CMD(113, MapTimer);
    TW_CMD(114, SetObjectData);
    TW_CMD(115, SetEventTimer);
    TW_CMD(120, SetTargetGuid);
    TW_CMD(121, MeleeSpell);
    TW_CMD(122, MeleePicker);
    TW_CMD(123, DynObject);
    TW_CMD(124, HealthLink);
    TW_CMD(125, SetScale);
    TW_CMD(126, ClearTracking);
    TW_CMD(130, BindToInstance);
    TW_CMD(133, SetCombatGeometry);
    TW_CMD(134, PickFreeBit);
    TW_CMD(140, Launch);
    TW_CMD(141, SetAuraStacks);
    TW_CMD(142, SetSummonLimit);
    TW_CMD(151, SwingCast);
    TW_CMD(152, ResurrectPlayer);
    TW_CMD(153, ThreatPool);
    TW_CMD(155, SetRooted);
    TW_CMD(156, DeleteThreatList);
    TW_CMD(157, ExtendLeash);
    TW_CMD(158, SetCombatTimer);
    TW_CMD(159, SetCreatureState);
    TW_CMD(160, AttackStateUpdate);
    TW_CMD(184, ResetSkill);
    TW_CMD(185, ResetQuest);
    TW_CMD(186, SendGossipMenu);
    TW_CMD(187, CloseGossip);
    TW_CMD(188, UnitList);
    TW_CMD(189, SetAttackTimer);
    McmRegisterCondition(MCM_COND_RACE_CLASS, CONDITION_REQ_TARGET_PLAYER, &RaceClassMeets, &RaceClassValid);
    McmRegisterCondition(MCM_COND_SCRIPT_REGISTERED, CONDITION_REQ_NONE, &ScriptRegisteredMeets, &ScriptRegisteredValid);
    McmRegisterScriptLoader(&LoadTwTables);
}

#if defined(_WIN32)
#  define TW_EXPORT extern "C" __declspec(dllexport)
#else
#  define TW_EXPORT extern "C" __attribute__((visibility("default")))
#endif
TW_EXPORT void McmRegisterExtensions()
{
    RegisterExtensions();
}

void Addmod_tortoise_db_scriptsScripts()
{
    RegisterExtensions();
    new TwWorldScript();
}
