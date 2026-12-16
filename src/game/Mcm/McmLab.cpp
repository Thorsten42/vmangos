#include "McmLab.h"
#include "LabRollHook.h"

#include <atomic>

namespace
{
    std::atomic<float> g_scale{ 1.0f };
    std::atomic<int32> g_offset{ 0 };
    thread_local uint32 t_entry = 0;
    std::atomic<McmLabPickHook> g_pickHook{ nullptr };
    int32 constexpr MaxOffset = 400 * 24 * 3600;
}

float McmLabScale()
{
    return g_scale.load(std::memory_order_relaxed);
}

bool McmLabSetScale(float factor)
{
    if (!std::isfinite(factor) || factor < 0.01f || factor > 1000.0f)
        return false;
    g_scale.store(factor, std::memory_order_relaxed);
    return true;
}

int32 McmLabClockOffset()
{
    return g_offset.load(std::memory_order_relaxed);
}

bool McmLabSetClockOffset(int32 seconds)
{
    if (seconds % 60 != 0 || seconds < -MaxOffset || seconds > MaxOffset)
        return false;
    g_offset.store(seconds, std::memory_order_relaxed);
    return true;
}

std::tm McmLabLocalTime(time_t now)
{
    time_t const shifted = now + time_t(g_offset.load(std::memory_order_relaxed));
    std::tm out = {};
#ifdef _WIN32
    localtime_s(&out, &shifted);
#else
    localtime_r(&shifted, &out);
#endif
    return out;
}

McmLabRollScope::McmLabRollScope(uint32 creatureEntry) : m_prev(t_entry)
{
    t_entry = creatureEntry;
}

McmLabRollScope::~McmLabRollScope()
{
    t_entry = m_prev;
}

uint32 McmLabRollEntry()
{
    return t_entry;
}

void McmLabSetRangeHook(McmLabRangeHook fn)
{
    LabRollSetForceRangeHook(fn);
}

void McmLabSetPickHook(McmLabPickHook fn)
{
    g_pickHook.store(fn);
}

Unit* McmLabTryForcePick(std::vector<Unit*> const& suitable)
{
    McmLabPickHook const fn = g_pickHook.load();
    return fn ? fn(suitable) : nullptr;
}
