#include "McmLab.h"
#include "LabRollHook.h"

#include "Maps/Map.h"
#include "Creature.h"

#include <atomic>
#include <mutex>
#include <unordered_map>

namespace
{
    std::atomic<float> g_scale{ 1.0f };
    std::atomic<int32> g_offset{ 0 };
    thread_local uint32 t_entry = 0;
    thread_local uint64 t_key = 0;
    constexpr uint32 KeyDepth = 16;                 // nested scopes (an AI update inside a script run inside ...) are two or three deep
    thread_local uint64 t_keyStack[KeyDepth];
    thread_local uint32 t_keyDepth = 0;
    std::atomic<McmLabPickHook> g_pickHook{ nullptr };
    std::atomic<McmLabPickHook2> g_pickHook2{ nullptr };
    std::atomic<McmLabInstanceGoneHook> g_goneHook{ nullptr };
    // instance scales: a handful of entries written by the GM command; readers take the lock only when any exists
    std::mutex g_scaleLock;
    std::unordered_map<uint64, float> g_instanceScale;
    std::atomic<uint32> g_instanceScaleCount{ 0 };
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

uint32 McmLabScaled(uint32 ms)
{
    float const scale = g_scale.load(std::memory_order_relaxed);
    if (ms == 0 || scale == 1.0f)
        return ms;
    double const scaled = double(ms) / double(scale);
    if (scaled >= 2147483647.0)
        return 2147483647u;
    return scaled >= 1.0 ? uint32(scaled) : 1u;
}

uint64 McmLabInstanceKey(Map const* map)
{
    return map ? (uint64(map->GetId()) << 32) | uint64(map->GetInstanceId()) | (uint64(1) << 63) : 0;
}

float McmLabScaleFor(Map const* map)
{
    if (g_instanceScaleCount.load(std::memory_order_relaxed))
    {
        std::lock_guard<std::mutex> guard(g_scaleLock);
        auto const it = g_instanceScale.find(McmLabInstanceKey(map));
        if (it != g_instanceScale.end())
            return it->second;
    }
    return g_scale.load(std::memory_order_relaxed);
}

bool McmLabSetScaleFor(uint64 key, float factor)
{
    if (!key || !std::isfinite(factor) || factor < 0.01f || factor > 1000.0f)
        return false;
    std::lock_guard<std::mutex> guard(g_scaleLock);
    g_instanceScale[key] = factor;
    g_instanceScaleCount.store(uint32(g_instanceScale.size()), std::memory_order_relaxed);
    return true;
}

bool McmLabClearScaleFor(uint64 key)
{
    std::lock_guard<std::mutex> guard(g_scaleLock);
    bool const had = g_instanceScale.erase(key) != 0;
    g_instanceScaleCount.store(uint32(g_instanceScale.size()), std::memory_order_relaxed);
    return had;
}

std::vector<std::pair<uint64, float>> McmLabInstanceScales()
{
    std::lock_guard<std::mutex> guard(g_scaleLock);
    return std::vector<std::pair<uint64, float>>(g_instanceScale.begin(), g_instanceScale.end());
}

void McmLabSetInstanceGoneHook(McmLabInstanceGoneHook fn)
{
    g_goneHook.store(fn);
}

void McmLabInstanceGone(Map const* map)
{
    uint64 const key = McmLabInstanceKey(map);
    if (!key)
        return;
    if (g_instanceScaleCount.load(std::memory_order_relaxed))
        McmLabClearScaleFor(key);
    if (McmLabInstanceGoneHook const fn = g_goneHook.load())
        fn(key);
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
    if (t_keyDepth < KeyDepth)
        t_keyStack[t_keyDepth] = t_key;
    ++t_keyDepth;
    t_entry = creatureEntry;
    t_key = 0;
}

McmLabRollScope::McmLabRollScope(uint32 creatureEntry, Map const* map) : m_prev(t_entry)
{
    if (t_keyDepth < KeyDepth)
        t_keyStack[t_keyDepth] = t_key;
    ++t_keyDepth;
    t_entry = creatureEntry;
    t_key = McmLabInstanceKey(map);
}

McmLabRollScope::~McmLabRollScope()
{
    t_entry = m_prev;
    if (t_keyDepth)
        --t_keyDepth;
    t_key = t_keyDepth < KeyDepth ? t_keyStack[t_keyDepth] : 0;
}

uint32 McmLabRollEntry()
{
    return t_entry;
}

uint64 McmLabRollKey()
{
    return t_key;
}

void McmLabSetRangeHook(McmLabRangeHook fn)
{
    LabRollSetForceRangeHook(fn);
}

void McmLabSetPickHook2(McmLabPickHook2 fn)
{
    g_pickHook2.store(fn);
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

Unit* McmLabTryForcePick(std::vector<Unit*> const& suitable, Creature const* picker)
{
    if (McmLabPickHook2 const fn = g_pickHook2.load())
        if (Unit* const forced = fn(suitable, picker))
            return forced;
    return McmLabTryForcePick(suitable);
}

void McmLabResetHooks()
{
    LabRollSetForceRangeHook(nullptr);
    g_pickHook.store(nullptr);
    g_pickHook2.store(nullptr);
    g_goneHook.store(nullptr);
}
