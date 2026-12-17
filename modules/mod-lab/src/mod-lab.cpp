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

#include <cstdio>
#include <ctime>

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

    // .trace mark <text>: the server trace of the lab core is not ported yet; the mark is one console log line the run reads
    static bool TraceMark(ChatHandler* ch, char* args)
    {
        if (!args || !*args)
            return false;
        Player* gm = ch->GetSession() ? ch->GetSession()->GetPlayer() : nullptr;
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "TRACE MARK map %u: %s", gm ? gm->GetMapId() : 0u, args);
        ch->PSendSysMessage("trace mark: %s", args);
        return true;
    }

    static bool TraceStatus(ChatHandler* ch, char*)
    {
        ch->SendSysMessage("trace is off (mod-lab writes marks to the console only)");
        return true;
    }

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
                Row("mark", SEC_DEVELOPER, false, &LabCommandAccess::TraceMark, "Syntax: .trace mark $text\nWrites a mark line into the console log."),
                Row("status", SEC_DEVELOPER, true, &LabCommandAccess::TraceStatus, "Syntax: .trace status"),
                End()
            };
            static ChatCommand labTable[] =
            {
                Row("roll", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab roll force|list|clear", rollTable),
                Row("pick", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab pick force $entry $player [$uses]", pickTable),
                End()
            };
            return { Row("debug", SEC_ADMINISTRATOR, true, nullptr, "", debugTable), Row("lab", SEC_ADMINISTRATOR, true, nullptr, "Lab-only test aids.", labTable), Row("trace", SEC_DEVELOPER, true, nullptr, "Syntax: .trace mark|status", traceTable) };
        }
    };

    class ModLabWorldScript : public WorldScript
    {
    public:
        ModLabWorldScript() : WorldScript("mod-lab_world", { WORLDHOOK_ON_STARTUP }) {}

        void OnStartup() override
        {
            LabRoll::Install();
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-lab] module loaded: .lab, .debug clock|timescale.");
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
    new ModLabCommands();
    new ModLabWorldScript();
}
