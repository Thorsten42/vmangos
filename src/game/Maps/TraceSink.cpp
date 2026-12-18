/*
 * The trace sink seam: the pointer a module installs, the two flags it drives, and the map tag. See ServerTrace.h (ServerTrace::ITraceSink).
 */

#include "ServerTrace.h"
#include "ServerTraceTest.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "LabSelectorHook.h"

#include <mutex>
#include <unordered_map>


MCM_CORE_API Unit* (*g_labCppSelector)(Creature*) = nullptr;     // .lab selector cpp (LabSelectorHook.h)

namespace ServerTrace
{
    MCM_CORE_API std::atomic<ITraceSink*> g_sink{ nullptr };
    MCM_CORE_API std::atomic<bool> g_on{ false };
    MCM_CORE_API std::atomic<uint32> g_gen{ 0 };
    MCM_CORE_API std::atomic<bool> g_test{ false };

    thread_local bool t_stepFailed = false;

    void SetSink(ITraceSink* sink)
    {
        g_sink.store(sink, std::memory_order_release);
    }

    namespace
    {
        struct TopEntry { ObjectGuid top; uint32 gen; };
        std::mutex g_topLock;
        std::unordered_map<void const*, TopEntry> g_tops;
    }

    bool ThreatTopChanged(void const* key, ObjectGuid const& top, ObjectGuid& old)
    {
        std::lock_guard<std::mutex> g(g_topLock);
        uint32 const gen = Generation();
        TopEntry& e = g_tops[key];
        if (e.gen != gen)
        {
            // a top written before a `.trace off` -> `.trace on` is stale: the new file never heard of it
            e.gen = gen;
            e.top = ObjectGuid();
        }
        if (e.top == top)
            return false;
        old = e.top;
        e.top = top;
        return true;
    }

    void ThreatTopForget(void const* key)
    {
        std::lock_guard<std::mutex> g(g_topLock);
        g_tops.erase(key);
    }

    void MapTag::Set(Map const* m)
    {
        // Log keeps at most 31 chars; "[map 4294967295 inst 4294967295] " would be cut, real ids are far shorter
        char tag[64];
        snprintf(tag, sizeof(tag), "[map %u inst %u] ", m->GetId(), m->GetInstanceId());
        snprintf(saved, sizeof(saved), "%s", Log::ThreadTag());
        Log::SetThreadTag(tag);
        set = true;
    }

    void MapTag::SetOfPlayer(Player const* p)
    {
        if (!p->IsInWorld())
            return;
        if (Map const* m = p->FindMap())
            Set(m);
    }

    void MapTag::Restore()
    {
        Log::SetThreadTag(saved);
        set = false;
    }
}
