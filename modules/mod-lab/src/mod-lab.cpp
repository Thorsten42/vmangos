// mod-lab: the lab's chat commands for a test world. A release world does not load this module.
// The core carries only the seams (game/Mcm/McmLab.h: timer scale, decision clock offset, roll hooks); the commands and the
// force tables live here.

#include "Common.h"
#include "Unit.h"
#include "Player.h"
#include "Log.h"
#include "WorldSession.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "Mcm/McmLab.h"
#include "lab_roll.h"
#include "World.h"
#include "Config/Config.h"
#include "Log.h"
#include "lab_trace.h"
#include "Map.h"
#include "InstanceData.h"
#include "AI/ScriptedInstance.h"
#include "Mcm/McmHooks.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "MoveSplineInit.h"
#include "MoveSpline.h"
#include "MotionMaster.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <map>

namespace
{
    std::string DecisionClockLine()
    {
        std::tm const tmv = McmLabLocalTime();
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
        char line[96];
        snprintf(line, sizeof(line), "Decision clock: %s (offset %d s)", buf, McmLabClockOffset());
        return line;
    }

    // the event decisions re-run on the next world tick
    void WakeEventDecisions()
    {
        sWorld.SetWorldUpdateTimer(WUPDATE_EVENTS, uint32(sWorld.GetWorldUpdateTimerInterval(WUPDATE_EVENTS)) + 1);
    }
}

// a friend of ChatHandler (Chat.h): the handlers use its protected members
struct LabCommandAccess
{
    static bool DebugClockShow(ChatHandler* ch, char*)
    {
        time_t const real = time(nullptr);
        std::tm realTm = {};
#ifdef _WIN32
        localtime_s(&realTm, &real);
#else
        localtime_r(&real, &realTm);
#endif
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &realTm);
        ch->PSendSysMessage("Real clock: %s", buf);
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    static bool DebugClockOffset(ChatHandler* ch, char* args)
    {
        int32 seconds = 0;
        if (!ch->ExtractInt32(&args, seconds))
        {
            ch->SendSysMessage("Usage: .debug clock offset <seconds> (whole minutes, -34560000..34560000)");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (!McmLabSetClockOffset(seconds))
        {
            ch->SendSysMessage("Decision clock offset must be whole minutes within -34560000..34560000 s (400 days).");
            ch->SetSentErrorMessage(true);
            return false;
        }
        WakeEventDecisions();
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Decision clock offset %d s", seconds);
        ch->PSendSysMessage("Decision clock offset set to %d s.", seconds);
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    static bool DebugClockClear(ChatHandler* ch, char*)
    {
        McmLabSetClockOffset(0);
        WakeEventDecisions();
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Decision clock offset %d s", 0);
        ch->SendSysMessage("Decision clock offset cleared.");
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    static bool DebugTimescaleSet(ChatHandler* ch, char* args)
    {
        float factor = 0.0f;
        if (!ch->ExtractFloat(&args, factor) || !McmLabSetScale(factor))
        {
            ch->SendSysMessage("Usage: .debug timescale set <factor> (0.01..1000; 10 runs a lab timer ten times faster)");
            ch->SetSentErrorMessage(true);
            return false;
        }
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Lab timer scale %.2f", factor);
        ch->PSendSysMessage("Lab timer scale set to %.2f.", factor);
        ch->PSendSysMessage("Lab timer scale: %.2f", McmLabScale());
        return true;
    }

    static bool DebugTimescaleClear(ChatHandler* ch, char*)
    {
        McmLabSetScale(1.0f);
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Lab timer scale %.2f", 1.0f);
        ch->SendSysMessage("Lab timer scale cleared.");
        ch->PSendSysMessage("Lab timer scale: %.2f", McmLabScale());
        return true;
    }

    static bool DebugTimescaleShow(ChatHandler* ch, char*)
    {
        ch->PSendSysMessage("Lab timer scale: %.2f", McmLabScale());
        return true;
    }

    static bool LabRollForce(ChatHandler* ch, char* args)
    {
        uint32 entry = 0, lo = 0, hi = 0, value = 0, uses = 1;
        if (!ch->ExtractUInt32(&args, entry) || !ch->ExtractUInt32(&args, lo) || !ch->ExtractUInt32(&args, hi) || !ch->ExtractUInt32(&args, value)
            || (*args && !ch->ExtractUInt32(&args, uses)))
        {
            ch->SendSysMessage("Usage: .lab roll force <entry> <lo> <hi> <value> [uses]");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (lo > hi)
        {
            ch->SendSysMessage("lab roll force: lo is above hi");
            ch->SetSentErrorMessage(true);
            return false;
        }
        LabRoll::ForceRoll(entry, lo, hi, value, uses);
        ch->PSendSysMessage("lab roll force %u %u-%u -> %u x%u", entry, lo, hi, value, uses);
        return true;
    }

    static bool LabPickForce(ChatHandler* ch, char* args)
    {
        uint32 entry = 0, uses = 1;
        char* name = nullptr;
        if (!ch->ExtractUInt32(&args, entry) || !(name = ch->ExtractLiteralArg(&args)) || (*args && !ch->ExtractUInt32(&args, uses)))
        {
            ch->SendSysMessage("Usage: .lab pick force <entry> <player> [uses]");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (!LabRoll::ForcePick(entry, name, uses))
        {
            ch->SendSysMessage("lab pick force: a player name is needed");
            ch->SetSentErrorMessage(true);
            return false;
        }
        ch->PSendSysMessage("lab pick force %u %s x%u", entry, name, uses);
        return true;
    }

    // the trace's and the lab's handlers below the struct: they take the ChatHandler by reference
    template<bool (*Fn)(ChatHandler&, char*)>
    static bool Thunk(ChatHandler* handler, char* args) { return Fn(*handler, args); }

    static bool HandleTraceMarkCommand(ChatHandler& ch, char* args);
    static bool HandleTraceOnCommand(ChatHandler& ch, char* args);
    static bool HandleTraceOffCommand(ChatHandler& ch, char* args);
    static bool HandleTraceStatusCommand(ChatHandler& ch, char* args);
    static bool HandleTraceStateCommand(ChatHandler& ch, char* args);
    static bool HandleTraceSceneCommand(ChatHandler& ch, char* args);
    static bool HandleTraceClearCommand(ChatHandler& ch, char* args);
    static bool HandleTraceAtCommand(ChatHandler& ch, char* args);
    static bool HandleLabCastFailCommand(ChatHandler& ch, char* args);
    static bool HandleLabWalkCommand(ChatHandler& ch, char* args);
    static bool HandleLabLootCommand(ChatHandler& ch, char* args);
    static bool HandleLabInstanceDoneCommand(ChatHandler& ch, char* args);

    static bool LabRollList(ChatHandler* ch, char*)
    {
        ch->PSendSysMessage("%s", LabRoll::List().c_str());
        return true;
    }

    static bool LabRollClear(ChatHandler* ch, char* args)
    {
        uint32 entry = 0;
        if (*args && !ch->ExtractUInt32(&args, entry))
            return false;
        LabRoll::Clear(entry);
        ch->PSendSysMessage("lab roll cleared%s", entry ? "" : " (all)");
        return true;
    }
};

// .trace mark <text> -- a line in the trace of the map the GM stands in, written between two map updates
bool LabCommandAccess::HandleTraceMarkCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;

    if (!ServerTrace::On())
    {
        ch.SendSysMessage("trace is off");
        return true;
    }

    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!gm || !gm->GetMap())
        return false;

    Map* map = gm->GetMap();
    Unit* selection = ch.GetSelectedUnit();

    std::string const text = args;
    std::string fileName;                                   // the file name, or the reason on MARK_FAILED
    switch (LabTrace::Mark(map, gm, selection, text, fileName))
    {
        case LabTrace::MARK_OFF:
            ch.SendSysMessage("trace is off");
            return true;
        case LabTrace::MARK_NOT_TRACED:
            ch.PSendSysMessage("trace mark: map %u is not traced", map->GetId());
            return true;
        case LabTrace::MARK_FAILED:
            ch.PSendSysMessage("trace mark failed: %s", fileName.c_str());
            ch.SetSentErrorMessage(true);
            return false;
        default:
            break;
    }

    // The reply echoes the text, but `|` is the client's chat escape and would break the "trace mark <text> |" match of a test:
    // in the reply only, it becomes `/`. The file keeps the text as it was escaped for the file.
    std::string replyText = text;
    std::replace(replyText.begin(), replyText.end(), '|', '/');
    ch.PSendSysMessage("trace mark %s | map %u instance %u file %s", replyText.c_str(), map->GetId(), map->GetInstanceId(), fileName.c_str());
    sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "[trace] mark %s | map %u instance %u file %s", text.c_str(), map->GetId(), map->GetInstanceId(), fileName.c_str());
    return true;
}

bool LabCommandAccess::HandleTraceOnCommand(ChatHandler& ch, char* /*args*/)
{
    std::string err;
    if (!LabTrace::SetOn(true, &err))
    {
        ch.SendSysMessage(err.c_str());
        ch.SetSentErrorMessage(true);
        return false;
    }

    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

bool LabCommandAccess::HandleTraceOffCommand(ChatHandler& ch, char* /*args*/)
{
    std::string err;
    LabTrace::SetOn(false, &err);
    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

bool LabCommandAccess::HandleTraceStatusCommand(ChatHandler& ch, char* /*args*/)
{
    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

// .trace state [<entry>|g<guid>] ... -- the state a test checks before it judges, as one JSON in numbered chat pieces
bool LabCommandAccess::HandleTraceStateCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::StateReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace scene <entry>|g<guid> [clear=trash|none] [fresh=1] [r=<yd>] [dist=<yd>] [party=0]
bool LabCommandAccess::HandleTraceSceneCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::SceneStart(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace clear [r=<yd>] [<x> <y> [<z>]]
bool LabCommandAccess::HandleTraceClearCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::ClearReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace at creature|creature_entry|gameobject|gameobject_entry <n> [dist=<yd>]
bool LabCommandAccess::HandleTraceAtCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::AtReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .lab castfail $entry $spell $word [$n] | clear | list -- a forced refusal of a creature's cast attempts, the abort paths without moving the party
bool LabCommandAccess::HandleLabCastFailCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;
    if (ch.ExtractLiteralArg(&args, "clear"))
    {
        LabTrace::CastFailClear();
        ch.SendSysMessage("lab castfail: cleared");
        return true;
    }
    if (ch.ExtractLiteralArg(&args, "list"))
    {
        ch.SendSysMessage(LabTrace::CastFailList().c_str());
        return true;
    }
    uint32 entry = 0, spell = 0, tries = 1;
    if (!ch.ExtractUInt32(&args, entry) || !ch.ExtractUInt32(&args, spell))
        return false;
    char* word = ch.ExtractLiteralArg(&args);
    if (!word)
        return false;
    if (*args && !ch.ExtractUInt32(&args, tries))
        return false;
    std::string err;
    if (!LabTrace::CastFailSet(entry, spell, word, tries, err))
    {
        ch.PSendSysMessage("lab castfail: %s", err.c_str());
        ch.SetSentErrorMessage(true);
        return false;
    }
    ch.PSendSysMessage("lab castfail %u %u %s x%u", entry, spell, word, tries);
    return true;
}

namespace
{
    // .lab walk: one entry per walker (guid -> generation, map); a leg event whose generation is not the current one does nothing
    struct LabWalkState { uint32 gen; uint32 map; G3D::Vector3 cur; uint32 reissues; };
    std::map<uint64, LabWalkState> g_labWalk;
    uint32 g_labWalkSeq = 0;

    void LabWalkLaunch(Unit* p, G3D::Vector3 const& to)
    {
        Movement::MoveSplineInit init(*p, "LabWalk");
        init.MoveTo(to.x, to.y, to.z);
        init.SetWalk(true);
        init.Launch();
    }

    // a bot's own AI (stay: StopMoving, then a run back to the stay spot) cancels the spline: every 250 ms the walk is put back on its current
    // leg target when the spline is gone, finished short of it, or heads elsewhere. The reissues are counted and traced, so a card can tell a true walk
    constexpr uint32 LAB_WALK_TICK_MS = 250;
    void LabWalkTick(Unit* p, uint32 gen)
    {
        auto it = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        if (it == g_labWalk.end() || it->second.gen != gen)
            return;
        if (!p->IsInWorld() || !p->IsAlive() || p->GetMapId() != it->second.map)
        {
            g_labWalk.erase(it);
            return;
        }
        G3D::Vector3 const& cur = it->second.cur;
        float const left = (G3D::Vector3(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ()) - cur).magnitude();
        if (left > 1.0f)
        {
            bool const onLeg = p->IsMoving() && !p->movespline->Finalized() && (p->movespline->FinalDestination() - cur).magnitude() < 0.5f;
            if (!onLeg)
            {
                LabWalkLaunch(p, cur);
                ++it->second.reissues;
            }
        }
        p->m_Events.AddLambdaEventAtOffset([p, gen]() { LabWalkTick(p, gen); }, LAB_WALK_TICK_MS);
    }

    // one turn of the to-and-fro, then the next one after backMs; the walk ends when the walker died, left the world or changed map
    void LabWalkLeg(Unit* p, uint32 gen, G3D::Vector3 const& a, G3D::Vector3 const& b, bool toB, uint32 backMs)
    {
        auto it = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        if (it == g_labWalk.end() || it->second.gen != gen)
            return;
        if (!p->IsInWorld() || !p->IsAlive() || p->GetMapId() != it->second.map)
        {
            g_labWalk.erase(it);
            return;
        }
        // sampled before the leg's own launch: was the walker still moving when the leg came
        LabTrace::LabWalk(p, "leg", p->IsMoving(), it->second.reissues);
        it->second.cur = toB ? b : a;
        LabWalkLaunch(p, it->second.cur);
        p->m_Events.AddLambdaEventAtOffset([p, gen, a, b, toB, backMs]() { LabWalkLeg(p, gen, a, b, !toB, backMs); }, backMs);
    }
}


// .lab walk $x $y $z [$back_s] | stop -- the selected player walks a real spline to the point (IsMoving() true), and back every $back_s seconds until stop
bool LabCommandAccess::HandleLabWalkCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;
    Player* p = ch.GetSelectedPlayer();
    if (!p || p == (ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr))
    {
        ch.SendSysMessage("lab walk: select another player (a bot), not your own character");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (ch.ExtractLiteralArg(&args, "stop"))
    {
        auto st = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        uint32 const reissues = st != g_labWalk.end() ? st->second.reissues : 0;
        if (st != g_labWalk.end())
            g_labWalk.erase(st);
        LabTrace::LabWalk(p, "stop", p->IsMoving(), reissues);
        p->StopMoving(true);
        ch.SendSysMessage("lab walk stopped");
        return true;
    }
    float x = 0, y = 0, z = 0, backS = 0;
    if (!ch.ExtractFloat(&args, x) || !ch.ExtractFloat(&args, y) || !ch.ExtractFloat(&args, z))
        return false;
    if (*args && (!ch.ExtractFloat(&args, backS) || backS < 0.0f))
        return false;
    if (!p->IsInWorld() || !p->IsAlive())
    {
        ch.SendSysMessage("lab walk: the player is not alive in the world");
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 const backMs = uint32(backS * 1000.0f);
    G3D::Vector3 const start(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ());
    G3D::Vector3 const target(x, y, z);
    uint32 const gen = ++g_labWalkSeq;
    g_labWalk[p->GetObjectGuid().GetRawValue()] = LabWalkState{ gen, p->GetMapId(), target, 0 };
    LabWalkLaunch(p, target);
    LabTrace::LabWalk(p, "start", p->IsMoving(), 0);
    p->m_Events.AddLambdaEventAtOffset([p, gen]() { LabWalkTick(p, gen); }, LAB_WALK_TICK_MS);
    if (backMs)
        p->m_Events.AddLambdaEventAtOffset([p, gen, start, target, backMs]() { LabWalkLeg(p, gen, start, target, false, backMs); }, backMs);
    if (backMs)
        ch.PSendSysMessage("lab walk %s to %g %g %g (back every %g s)", p->GetName(), x, y, z, backS);
    else
        ch.PSendSysMessage("lab walk %s to %g %g %g (no return)", p->GetName(), x, y, z);
    if (p->IsBot())
        ch.SendSysMessage("lab walk: a bot's own movement is not paused; keep it on .bot stay");
    return true;
}

// .lab instance done <slot>: marks an encounter of the map's instance data DONE through its own SetData, so every DONE branch
// runs, then lets the instance data run what the real fight leaves behind. Whether a slot is offered is the instance data's say,
// asked through MCM_HOOK_LAB_ENCOUNTER.
bool LabCommandAccess::HandleLabInstanceDoneCommand(ChatHandler& ch, char* args)
{
    Player* const player = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!player)
        return false;
    InstanceData* const data = player->GetMap() ? player->GetMap()->GetInstanceData() : nullptr;
    if (!data)
    {
        ch.SendSysMessage("This map has no instance data.");
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 type;
    if (!ch.ExtractUInt32(&args, type))
        return false;

    McmHookLabEncounter hook;
    hook.size = sizeof(hook);
    hook.id = MCM_HOOK_LAB_ENCOUNTER;
    hook.map = player->GetMap();
    hook.gm = player;
    hook.type = type;
    hook.phase = 0;
    hook.offered = 0;
    ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { script->OnMcmHook(hook.id, &hook); });
    if (!hook.offered)
    {
        // the map says which side refuses: a rows world has no event 5 row for (map, type), a module's data refuses by its own list
        ch.PSendSysMessage("This instance does not offer .lab instance done for type %u (map %u, instance data %s).", type, player->GetMapId(), typeid(*data).name());
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 const oldState = data->GetData(type);
    data->SetData(type, DONE);
    hook.phase = 1;
    ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { script->OnMcmHook(hook.id, &hook); });
    ch.PSendSysMessage("Instance encounter %u: state %u -> %u (DONE).", type, oldState, data->GetData(type));
    return true;
}

bool LabCommandAccess::HandleLabLootCommand(ChatHandler& ch, char* /*args*/)
{
    Creature* c = ch.GetSelectedCreature();
    if (!c)
    {
        ch.SendSysMessage("lab loot: select a creature first");
        ch.SetSentErrorMessage(true);
        return false;
    }
    bool const can = c->AI() ? c->AI()->CanBeLooted() : true;
    ch.PSendSysMessage("lab loot %u canbelooted=%u dynflags=0x%X recipient=%u", c->GetEntry(), can ? 1u : 0u,
        c->GetUInt32Value(UNIT_DYNAMIC_FLAGS), c->HasLootRecipient() ? 1u : 0u);
    return true;
}


namespace
{
    // the tables are static: a ChatCommand keeps the pointers
    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help, ChatCommand* kids = nullptr)
    {
        ChatCommand c(name, sec, console, nullptr, help, kids);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class ModLabCommands : public CommandScript
    {
    public:
        ModLabCommands() : CommandScript("mod-lab_commands") {}

        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand clockTable[] =
            {
                Row("offset", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockOffset, "Syntax: .debug clock offset <seconds>\nShifts the decision clock by whole minutes."),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockClear, "Syntax: .debug clock clear"),
                Row("show", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockShow, "Syntax: .debug clock show"),
                End()
            };
            static ChatCommand scaleTable[] =
            {
                Row("set", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleSet, "Syntax: .debug timescale set <factor>\nEvent AI timers and script delays run <factor> times faster (0.01..1000)."),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleClear, "Syntax: .debug timescale clear"),
                Row("show", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleShow, "Syntax: .debug timescale show"),
                End()
            };
            static ChatCommand debugTable[] =
            {
                Row("clock", SEC_ADMINISTRATOR, true, nullptr, "", clockTable),
                Row("timescale", SEC_ADMINISTRATOR, true, nullptr, "", scaleTable),
                End()
            };
            static ChatCommand rollTable[] =
            {
                Row("force", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollForce, "Syntax: .lab roll force $entry $lo $hi $value [$uses]\nThe next $uses draws of exactly ($lo, $hi) made inside the entry's AI update or script run return $value."),
                Row("list", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollList, "Syntax: .lab roll list"),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollClear, "Syntax: .lab roll clear [$entry]"),
                End()
            };
            static ChatCommand pickTable[] =
            {
                Row("force", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabPickForce, "Syntax: .lab pick force $entry $player [$uses]\nThe next $uses random attack-target picks of the entry return that player."),
                End()
            };
            static ChatCommand traceTable[] =
            {
                Row("mark", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceMarkCommand>, "Syntax: .trace mark $text\nWrites a mark line into the trace of the map you stand in and names the trace file."),
                Row("on", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceOnCommand>, "Syntax: .trace on\nSwitches the server trace on."),
                Row("off", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceOffCommand>, "Syntax: .trace off\nSwitches the server trace off and closes the trace files; .reload config never does."),
                Row("status", SEC_DEVELOPER, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceStatusCommand>, "Syntax: .trace status\nShows whether the server trace is on, its directory and the maps traced."),
                Row("state", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceStateCommand>, "Syntax: .trace state [$entry|g$guid] ...\nPrints the build, the d6 rev, the modules, the map and the named creatures (entry, AI class, script) as one JSON."),
                Row("scene", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceSceneCommand>, "Syntax: .trace scene $entry|g$guid [clear=trash|none] [fresh=1] [r=$yd] [dist=$yd] [party=0]\nBrings the GM (and his group) to the target's dungeon spot, a new instance with fresh=1, and despawns the trash around it."),
                Row("clear", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceClearCommand>, "Syntax: .trace clear [r=$yd] [$x $y [$z]]\nDespawns the hostile trash within r yards (default 60) of the point or of you; bosses, their groups and links stay."),
                Row("at", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceAtCommand>, "Syntax: .trace at creature|creature_entry|gameobject|gameobject_entry $n [dist=$yd]\nTeleports you next to the live object, else to its DB spawn."),
                End()
            };
            static ChatCommand labInstanceTable[] =
            {
                Row("done", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabInstanceDoneCommand>, "Syntax: .lab instance done $slot\nMarks the instance data slot DONE through the script's own SetData (doors, the next bosses' spawn conditions), then runs what the real fight leaves behind. Refused where the instance data does not offer the slot."),
                End()
            };
            static ChatCommand labTable[] =
            {
                Row("instance", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab instance done $slot", labInstanceTable),
                Row("roll", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab roll force|list|clear", rollTable),
                Row("pick", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab pick force $entry $player [$uses]", pickTable),
                Row("castfail", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabCastFailCommand>, "Syntax: .lab castfail $entry $spell $word [$n]\n.lab castfail clear | list\nThe next $n (default 1, 0 = until cleared) cast attempts of the creature entry with the spell are refused with $word (out_of_range, too_close, no_los, no_power, state, in_progress, aura_present) without a Spell being built; the trace says so."),
                Row("loot", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabLootCommand>, "Syntax: .lab loot\nRead-only: for the selected creature prints canbelooted (its AI CanBeLooted(), 1 when it has no AI), dynflags (UNIT_DYNAMIC_FLAGS, hex) and recipient (a loot recipient is set)."),
                Row("walk", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabWalkCommand>, "Syntax: .lab walk $x $y $z [$back_s]\n.lab walk stop\nThe selected player (a bot, not your own character) walks a real spline to the point (it counts as moving), and when $back_s is given turns every $back_s seconds between the point and where it started, until stop, death, logout or a map change."),
                End()
            };
            return { Row("debug", SEC_ADMINISTRATOR, true, nullptr, "", debugTable), Row("lab", SEC_ADMINISTRATOR, true, nullptr, "Lab-only test aids.", labTable), Row("trace", SEC_DEVELOPER, true, nullptr, "Syntax: .trace on|off|status|state|scene|clear|at|mark $text\nThe server trace: one TSV file per dungeon instance.", traceTable) };
        }
    };

    class ModLabWorldScript : public WorldScript
    {
    public:
        ModLabWorldScript() : WorldScript("mod-lab_world", { WORLDHOOK_ON_STARTUP }) {}

        void OnStartup() override
        {
            LabRoll::Install();
            if (ServerTrace::TestOn())
                LabTrace::LoadD6();        // the world database is up by now
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-lab] module loaded: .lab, .trace, .debug clock|timescale.");
        }
    };
}

void Addmod_labScripts()
{
    if (!sConfig.GetBoolDefault("mod-lab.Enable", true))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-lab] disabled by mod-lab.Enable: no commands registered.");
        return;
    }
    LabTrace::Install();                            // the trace sink and the test gate follow ServerTrace.*
    new ModLabCommands();
    new ModLabWorldScript();
}
