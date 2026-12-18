#ifndef MODULES_LAB_SCALE_KNOB_H
#define MODULES_LAB_SCALE_KNOB_H

#include "Common.h"
#include "Config/Config.h"

/*
 * The module-side lab knobs (headers only, read from the module conf), one implementation for every module (always compiled, no build option): a module conf key may
 * shorten a long wait so a card can play a whole fight. A boss reads its knob when it is pulled. A missing, zero or negative
 * scale is the retail 1.0, and at 1.0 every timer is the literal one (identical to a module without the knob, no extra random
 * draw). The world-wide factor of `.debug timescale` is a different seam (src/game/LabScale.h) and stays in the core.
 */
namespace LabScaleKnob
{
    // the conf value `name` as a multiplier of the literal time; 1.0 when missing or not above zero
    inline float Read(char const* name)
    {
        float const scale = sConfig.GetFloatDefault(name, 1.0f);
        return scale > 0.0f ? scale : 1.0f;
    }

    // ms * scale, capped at 2^31 - 1 ms (~24.8 days) so a huge scale cannot wrap uint32; never 0
    inline uint32 Scaled(uint32 ms, float scale)
    {
        if (scale == 1.0f)
            return ms;
        double const scaled = double(ms) * scale;
        if (scaled >= 2147483647.0)
            return 2147483647u;
        return scaled >= 1.0 ? uint32(scaled) : 1;
    }

    // an integer knob (a kill count): `def` when missing or under `minimum`
    inline uint32 Count(char const* name, uint32 def, uint32 minimum)
    {
        int32 const count = sConfig.GetIntDefault(name, int32(def));
        return count >= int32(minimum) ? uint32(count) : def;
    }
}

#endif
