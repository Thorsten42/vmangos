// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MCM_STRATHOLME_LABSCALE_H
#define MCM_STRATHOLME_LABSCALE_H

#include "Mcm/McmLab.h"

// The world-wide timer scale of the lab (`.debug timescale`), read from the core's lab seam; 1.0 outside a lab.
namespace LabScale
{
    inline float Factor() { return McmLabScale(); }
}

// ms / scale: a timer at scale 10 runs ten times faster; scale 1.0 or a scale that is not a positive number returns ms unchanged.
inline uint32 LabScaled(uint32 ms, float scale)
{
    if (ms == 0 || !(scale > 0.0f) || !std::isfinite(scale) || scale == 1.0f)
        return ms;
    double const scaled = double(ms) / double(scale);
    if (scaled >= 2147483647.0)
        return 2147483647u;
    return scaled >= 1.0 ? uint32(scaled) : 1u;
}

#endif
