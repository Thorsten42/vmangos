/*
 * lab roll: the force tables. See lab_roll.h.
 */

#include "Common.h"
#include "Unit.h"
#include "Player.h"
#include "Log.h"
#include "lab_roll.h"
#include "Mcm/McmLab.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <mutex>

namespace LabRoll
{
    namespace
    {
        // case-insensitive ASCII compare of two creature/player names (bytes above 127 compare exactly)
        bool NameMatches(char const* a, char const* b)
        {
            for (; *a && *b; ++a, ++b)
                if (std::tolower((unsigned char)*a) != std::tolower((unsigned char)*b))
                    return false;
            return *a == *b;
        }

        struct RollRow
        {
            uint32 entry, lo, hi, value, uses;      // fires while uses is above zero
        };

        struct PickRow
        {
            uint32 entry, uses;                     // fires while uses is above zero
            std::string name;
        };

        std::vector<RollRow> g_roll;                // lab only: a handful of rows, written by the GM command
        std::vector<PickRow> g_pick;
        std::mutex g_lock;                          // both lists: the command writes them, map threads consume rows
    }

    bool ForceRoll(uint32 entry, uint32 lo, uint32 hi, uint32 value, uint32 uses)
    {
        if (lo > hi)
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        for (RollRow& r : g_roll)
            if (r.entry == entry && r.lo == lo && r.hi == hi)
            {
                r.value = value;
                r.uses = uses;
                return true;
            }
        g_roll.push_back(RollRow{ entry, lo, hi, value, uses });
        return true;
    }

    bool ForcePick(uint32 entry, std::string const& playerName, uint32 uses)
    {
        if (playerName.empty())
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        for (PickRow& r : g_pick)
            if (r.entry == entry && r.name == playerName)
            {
                r.uses = uses;
                return true;
            }
        g_pick.push_back(PickRow{ entry, uses, playerName });
        return true;
    }

    void Clear(uint32 entry)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        if (!entry)
        {
            g_roll.clear();
            g_pick.clear();
            return;
        }
        g_roll.erase(std::remove_if(g_roll.begin(), g_roll.end(),
            [entry](RollRow const& r) { return r.entry == entry; }), g_roll.end());
        g_pick.erase(std::remove_if(g_pick.begin(), g_pick.end(),
            [entry](PickRow const& p) { return p.entry == entry; }), g_pick.end());
    }

    std::string List()
    {
        std::lock_guard<std::mutex> guard(g_lock);
        if (g_roll.empty() && g_pick.empty())
            return "lab roll: none";
        std::string out = "lab roll:";
        char buf[192];
        for (RollRow const& r : g_roll)
        {
            std::snprintf(buf, sizeof(buf), " [roll %u %u-%u -> %u x%u]", r.entry, r.lo, r.hi, r.value, r.uses);
            out += buf;
        }
        for (PickRow const& p : g_pick)
        {
            std::snprintf(buf, sizeof(buf), " [pick %u %s x%u]", p.entry, p.name.c_str(), p.uses);
            out += buf;
        }
        return out;
    }

    static bool TryForceRange(uint32 lo, uint32 hi, uint32& out)
    {
        if (!McmLabRollEntry())
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        if (g_roll.empty())
            return false;
        for (size_t i = 0; i < g_roll.size(); ++i)
        {
            RollRow& r = g_roll[i];
            if (r.entry != McmLabRollEntry() || r.lo != lo || r.hi != hi || !r.uses)
                continue;
            uint32 const value = r.value < lo ? lo : (r.value > hi ? hi : r.value);
            out = value;
            sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABROLL fired roll %u %u-%u -> %u", r.entry, lo, hi, value);
            if (--r.uses == 0)
                g_roll.erase(g_roll.begin() + i);
            return true;
        }
        return false;
    }

    static Unit* TryForcePickImpl(std::vector<Unit*> const& suitable)
    {
        if (!McmLabRollEntry())
            return nullptr;
        std::lock_guard<std::mutex> guard(g_lock);
        if (g_pick.empty())
            return nullptr;
        for (size_t i = 0; i < g_pick.size(); ++i)
        {
            PickRow& r = g_pick[i];
            if (r.entry != McmLabRollEntry() || !r.uses)
                continue;
            for (Unit* u : suitable)
            {
                if (!u || !NameMatches(u->GetName(), r.name.c_str()))
                    continue;
                sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABROLL fired pick %u 0-%u -> %s", r.entry, uint32(suitable.size() - 1), u->GetName());
                if (--r.uses == 0)
                    g_pick.erase(g_pick.begin() + i);
                return u;
            }
        }
        return nullptr;
    }

    void Install()
    {
        McmLabSetRangeHook(&TryForceRange);
        McmLabSetPickHook(&TryForcePickImpl);
    }
}
