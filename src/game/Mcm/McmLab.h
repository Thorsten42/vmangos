#ifndef MANGOS_MCMLAB_H
#define MANGOS_MCMLAB_H

#include "Common.h"

#include <cmath>
#include <ctime>
#include <vector>

class Unit;

/*
 * The lab seams: three values a test module may move and one hook, all with release defaults, so a world that loads no
 * lab module behaves as it always did (scale 1, offset 0, no forced rolls). The lab commands live in mod-lab.
 */

// The timer scale: event AI timers and script step delays run ms / scale. 1.0 returns the input unchanged.
float McmLabScale();
bool McmLabSetScale(float factor);          // false unless 0.01 .. 1000
inline uint32 McmLabScaled(uint32 ms)
{
    float const scale = McmLabScale();
    if (ms == 0 || scale == 1.0f)
        return ms;
    double const scaled = double(ms) / double(scale);
    if (scaled >= 2147483647.0)
        return 2147483647u;
    return scaled >= 1.0 ? uint32(scaled) : 1u;
}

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
    ~McmLabRollScope();
    McmLabRollScope(McmLabRollScope const&) = delete;
    McmLabRollScope& operator=(McmLabRollScope const&) = delete;
private:
    uint32 m_prev;
};
uint32 McmLabRollEntry();                   // 0 outside any scope

typedef bool (*McmLabRangeHook)(uint32 lo, uint32 hi, uint32& out);
typedef Unit* (*McmLabPickHook)(std::vector<Unit*> const& suitable);
void McmLabSetRangeHook(McmLabRangeHook fn);
void McmLabSetPickHook(McmLabPickHook fn);
Unit* McmLabTryForcePick(std::vector<Unit*> const& suitable);

#endif
