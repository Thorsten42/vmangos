#ifndef MANGOS_MCMLAB_H
#define MANGOS_MCMLAB_H

#include "Common.h"

#include <cmath>
#include <ctime>
#include <utility>
#include <vector>

class Unit;
class Map;
class Creature;

/*
 * The lab seams: three values a test module may move and one hook, all with release defaults, so a world that loads no
 * lab module behaves as it always did (scale 1, offset 0, no forced rolls). The lab commands live in mod-lab.
 */

// The timer scale: event AI timers and script step delays run ms / scale. 1.0 returns the input unchanged.
float McmLabScale();
bool McmLabSetScale(float factor);          // false unless 0.01 .. 1000
uint32 McmLabScaled(uint32 ms);             // by the global scale only; a module on an instance's map uses McmLabScaledIn

// Knobs scoped to one map instance (opt-in: nothing here changes a world that sets none). The key is (map id, instance id)
// packed by McmLabInstanceKey; key 0 means "no instance" = the global value above. An instance's own value beats the
// global one; clearing it falls back to the global one. The knob of an instance goes when the instance is removed.
uint64 McmLabInstanceKey(Map const* map);   // 0 for a null map
float McmLabScaleFor(Map const* map);       // the instance's scale, else the global one
bool McmLabSetScaleFor(uint64 key, float factor);       // false unless 0.01 .. 1000 and key != 0
bool McmLabClearScaleFor(uint64 key);       // false when the instance had none
std::vector<std::pair<uint64, float>> McmLabInstanceScales();
inline uint32 McmLabScaledIn(Map const* map, uint32 ms)
{
    float const scale = McmLabScaleFor(map);
    if (ms == 0 || scale == 1.0f)
        return ms;
    double const scaled = double(ms) / double(scale);
    if (scaled >= 2147483647.0)
        return 2147483647u;
    return scaled >= 1.0 ? uint32(scaled) : 1u;
}
// The instance is gone: its scale is dropped and the registered hook lets a lab module drop its own rows of that key.
typedef void (*McmLabInstanceGoneHook)(uint64 key);
void McmLabSetInstanceGoneHook(McmLabInstanceGoneHook fn);
void McmLabInstanceGone(Map const* map);

// The decision clock: the local time of now + offset (whole minutes, |offset| <= 400 days; 0 by default).
int32 McmLabClockOffset();
bool McmLabSetClockOffset(int32 seconds);   // false unless whole minutes within the range
std::tm McmLabLocalTime(time_t now = time(nullptr));

// Forced random draws. The creature entry whose AI update or script run is on this thread (Scope), the range hook of
// urand/irand, and the pick hook of Creature::SelectAttackingTarget. Null hooks force nothing.
class McmLabRollScope
{
public:
    explicit McmLabRollScope(uint32 creatureEntry);
    McmLabRollScope(uint32 creatureEntry, Map const* map);          // the scope also names the instance (McmLabRollKey)
    ~McmLabRollScope();
    McmLabRollScope(McmLabRollScope const&) = delete;
    McmLabRollScope& operator=(McmLabRollScope const&) = delete;
private:
    uint32 m_prev;                          // (the instance key of the enclosing scope is kept on a per-thread stack, so the class keeps its size for a module built earlier)
};
uint32 McmLabRollEntry();                   // 0 outside any scope
uint64 McmLabRollKey();                     // the instance key of the scope, 0 when it names none

typedef bool (*McmLabRangeHook)(uint32 lo, uint32 hi, uint32& out);
typedef Unit* (*McmLabPickHook)(std::vector<Unit*> const& suitable);
void McmLabSetRangeHook(McmLabRangeHook fn);
// The pick hook that also gets the creature that picks (its map names the instance). When set it is asked first.
typedef Unit* (*McmLabPickHook2)(std::vector<Unit*> const& suitable, Creature const* picker);
void McmLabSetPickHook2(McmLabPickHook2 fn);
void McmLabSetPickHook(McmLabPickHook fn);
Unit* McmLabTryForcePick(std::vector<Unit*> const& suitable);
Unit* McmLabTryForcePick(std::vector<Unit*> const& suitable, Creature const* picker);

// Called by the core when the lab module is unloaded while running, so its hooks no longer point into it. No module calls it; it is
// in the export list (gen_exports lists it with the other McmLab symbols and the list is append-only).
void McmLabResetHooks();

#endif
