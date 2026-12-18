/*
 * the test mechanics that share the server trace's switch.
 *
 * One namespace (ServerTrace), one bool (ServerTrace.Enable). The test gate g_test follows the conf value only: `.trace on|off`
 * move ServerTrace's g_on, never this one. Every hook outside this module is written as `if (ServerTrace::TestOn()) ServerTrace::X(...);`,
 * so with the bool off (or no lab module) a hook costs one relaxed load. The mechanics themselves are mod-lab's (lab_trace.h).
 */

#pragma once

#include "ServerTrace.h"

#include <string>
#include <vector>

class Map;
class Player;

namespace ServerTrace
{
    // = the conf bool, set by the sink (mod-lab). A runtime `.trace on` does not open it.
    extern MCM_CORE_API std::atomic<bool> g_test;
    inline bool TestOn() { return g_test.load(std::memory_order_relaxed); }

    // the lab's, through the sink (no sink: nothing)
    inline void NoteModules(char const* built, char const* dynamic, std::vector<std::string> const& loaded) { if (ITraceSink* s = Sink()) s->NoteModules(built, dynamic, loaded); }
    inline void NoteD6(uint32 id, std::string const& rev, int32 files, std::string const& applied) { if (ITraceSink* s = Sink()) s->NoteD6(id, rev, files, applied); }
    inline void NoteKill(Creature const* victim) { if (ITraceSink* s = Sink()) s->NoteKill(victim); }
    inline void NoteNewInstance(uint32 mapId, uint32 instanceId) { if (ITraceSink* s = Sink()) s->NoteNewInstance(mapId, instanceId); }
    inline void TestTick(uint32 diff) { if (ITraceSink* s = Sink()) s->TestTick(diff); }

    // ---- the map/instance tag of run-time console errors ----
    // RAII: while it lives, Log::outError / outErrorDb(fmt) on this thread print "[map M inst I] " in front of their text. Nests
    // (an Add inside a session update): the destructor puts back what the thread had. With the gate off the constructor is one
    // relaxed load and a branch, and the thread's tag is never touched.
    struct MapTag
    {
        explicit MapTag(Map const* m) { if (TestOn() && m) Set(m); }
        // the map the player is in (FindMap), only when he IsInWorld(); no map, no tag
        explicit MapTag(Player const* p) { if (TestOn() && p) SetOfPlayer(p); }
        ~MapTag() { if (set) Restore(); }
        MapTag(MapTag const&) = delete;
        MapTag& operator=(MapTag const&) = delete;

        char saved[32];
        bool set = false;

    private:
        void Set(Map const* m);
        void SetOfPlayer(Player const* p);
        void Restore();
    };
}
