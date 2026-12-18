#ifndef MOD_TEMPLE_OF_AHNQIRAJ_TEST_SCALE_H
#define MOD_TEMPLE_OF_AHNQIRAJ_TEST_SCALE_H

#include "Common.h"
#include "Config/Config.h"

namespace mod_temple_of_ahnqiraj
{

// Lab test knobs (as the mod-naxxramas ones in naxxramas.h): the module conf may shorten a long wait so a card can
// play a whole fight. A boss reads its knob when it is pulled; a missing, zero or negative scale is the retail 1.0,
// and at 1.0 every timer is the literal one (byte-identical to the module without the knob, with no extra random draw).
// The knob reader is kept here because this core carries no shared LabScaleKnob.h.
inline float AqTestScale(char const* name)
{
    float const scale = sConfig.GetFloatDefault(name, 1.0f);
    return scale > 0.0f ? scale : 1.0f;
}

// ms * scale, capped at 2^31 - 1 ms so a huge scale cannot wrap uint32; never 0
inline uint32 AqTestScaled(uint32 ms, float scale)
{
    if (scale == 1.0f)
        return ms;
    double const scaled = double(ms) * scale;
    if (scaled >= 2147483647.0)
        return 2147483647u;
    return scaled >= 1.0 ? uint32(scaled) : 1;
}

} // namespace mod_temple_of_ahnqiraj

#endif
