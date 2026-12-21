// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MOD_TEMPLE_OF_AHNQIRAJ_TEST_SCALE_H
#define MOD_TEMPLE_OF_AHNQIRAJ_TEST_SCALE_H

#include "LabScaleKnob.h"

namespace mod_temple_of_ahnqiraj
{

// Lab test knobs (DECISIONS A39, as the mod-naxxramas ones in naxxramas.h): the module conf may shorten a long
// wait so a card can play a whole fight. A boss reads its knob when it is pulled; a missing, zero or negative
// scale is the retail 1.0, and at 1.0 every timer is the literal one (byte-identical to the module without the
// knob, with no extra random draw).
inline float AqTestScale(char const* name) { return LabScaleKnob::Read(name); }

inline uint32 AqTestScaled(uint32 ms, float scale) { return LabScaleKnob::Scaled(ms, scale); }

} // namespace mod_temple_of_ahnqiraj

#endif
