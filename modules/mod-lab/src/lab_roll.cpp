/*
 * lab roll: the force tables. See lab_roll.h.
 */

#include "Common.h"
#include "Unit.h"
#include "Player.h"
#include "Log.h"
#include "lab_roll.h"
#include "lab_trace.h"
#include "Creature.h"
#include "Mcm/McmLab.h"

#include <algorithm>
#include <map>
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
            uint64 key;                             // the one instance it holds in (McmLabInstanceKey), 0 = every map
        };

        struct PickRow
        {
            uint32 entry, uses;                     // fires while uses is above zero
            std::string name;
            uint64 key;
        };

        std::vector<RollRow> g_roll;                // lab only: a handful of rows, written by the GM command
        std::vector<PickRow> g_pick;
        std::mutex g_lock;                          // both lists: the command writes them, map threads consume rows
    }

    bool ForceRoll(uint32 entry, uint32 lo, uint32 hi, uint32 value, uint32 uses, uint64 key)
    {
        if (lo > hi)
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        for (RollRow& r : g_roll)
            if (r.entry == entry && r.lo == lo && r.hi == hi && r.key == key)
            {
                r.value = value;
                r.uses = uses;
                return true;
            }
        g_roll.push_back(RollRow{ entry, lo, hi, value, uses, key });
        return true;
    }

    bool ForcePick(uint32 entry, std::string const& playerName, uint32 uses, uint64 key)
    {
        if (playerName.empty())
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        for (PickRow& r : g_pick)
            if (r.entry == entry && r.name == playerName && r.key == key)
            {
                r.uses = uses;
                return true;
            }
        g_pick.push_back(PickRow{ entry, uses, playerName, key });
        return true;
    }

    // Only the rows of the one scope: key 0 = the rows that hold in every map, a key = the rows of that instance. Another instance's rows stay.
    void Clear(uint32 entry, uint64 key)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_roll.erase(std::remove_if(g_roll.begin(), g_roll.end(),
            [entry, key](RollRow const& r) { return r.key == key && (!entry || r.entry == entry); }), g_roll.end());
        g_pick.erase(std::remove_if(g_pick.begin(), g_pick.end(),
            [entry, key](PickRow const& p) { return p.key == key && (!entry || p.entry == entry); }), g_pick.end());
    }

    void DropInstance(uint64 key)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_roll.erase(std::remove_if(g_roll.begin(), g_roll.end(), [key](RollRow const& r) { return r.key == key; }), g_roll.end());
        g_pick.erase(std::remove_if(g_pick.begin(), g_pick.end(), [key](PickRow const& p) { return p.key == key; }), g_pick.end());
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
            std::snprintf(buf, sizeof(buf), r.key ? " [roll %u %u-%u -> %u x%u here %u]" : " [roll %u %u-%u -> %u x%u]", r.entry, r.lo, r.hi, r.value, r.uses, uint32(r.key & 0xffffffffu));
            out += buf;
        }
        for (PickRow const& p : g_pick)
        {
            std::snprintf(buf, sizeof(buf), p.key ? " [pick %u %s x%u here %u]" : " [pick %u %s x%u]", p.entry, p.name.c_str(), p.uses, uint32(p.key & 0xffffffffu));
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
        // the instance's own rows first, then the ones that hold everywhere (as the scale: instance beats global)
        uint64 const key = McmLabRollKey();
        // a creature that has rows but draws another range says so (a few lines per creature): the range of a row must be the draw's
        bool anyRowOfEntry = false;
        for (RollRow const& r : g_roll)
            if (r.entry == McmLabRollEntry() && r.uses)
                anyRowOfEntry = true;
        if (anyRowOfEntry)
        {
            static std::map<uint32, uint32> s_missLogged;
            if (s_missLogged[McmLabRollEntry()] < 6)
            {
                ++s_missLogged[McmLabRollEntry()];
                sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABROLL draw %u-%u of creature %u (instance key %u): rows of this creature are matched against it", lo, hi, McmLabRollEntry(), uint32(key & 0xffffffffu));
            }
        }
        for (int pass = key ? 0 : 1; pass < 2; ++pass)
            for (size_t i = 0; i < g_roll.size(); ++i)
            {
                RollRow& r = g_roll[i];
                if (r.entry != McmLabRollEntry() || r.lo != lo || r.hi != hi || !r.uses || r.key != (pass ? 0 : key))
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

    static Unit* TryForcePickImpl(std::vector<Unit*> const& suitable, Creature const* picker)
    {
        uint64 const key = picker ? McmLabInstanceKey(picker->GetMap()) : McmLabRollKey();
        if (!McmLabRollEntry())
            return nullptr;
        std::lock_guard<std::mutex> guard(g_lock);
        if (g_pick.empty())
            return nullptr;
        for (int pass = key ? 0 : 1; pass < 2; ++pass)
            for (size_t i = 0; i < g_pick.size(); ++i)
            {
                PickRow& r = g_pick[i];
                if (r.entry != McmLabRollEntry() || !r.uses || r.key != (pass ? 0 : key))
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

    static void InstanceGone(uint64 key)
    {
        DropInstance(key);
        LabTrace::CastFailDropInstance(key);
    }

    void Install()
    {
        McmLabSetRangeHook(&TryForceRange);
        McmLabSetPickHook2(&TryForcePickImpl);
        McmLabSetInstanceGoneHook(&InstanceGone);
    }
}
