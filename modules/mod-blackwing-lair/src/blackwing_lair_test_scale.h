// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MOD_BLACKWING_LAIR_TEST_SCALE_H
#define MOD_BLACKWING_LAIR_TEST_SCALE_H

#include "LabScaleKnob.h"

namespace mod_blackwing_lair
{

// Lab test knobs (as the mod-temple-of-ahnqiraj ones in ahnqiraj_test_scale.h): the module conf may
// shorten a long wait so a lab check can play a whole fight. A boss reads its knob when the fight starts; a missing,
// zero or negative scale is the retail 1.0, and at 1.0 every timer is the literal one (byte-identical to the module
// without the knob, with no extra random draw).
inline float BwlTestScale(char const* name) { return LabScaleKnob::Read(name); }

inline uint32 BwlTestScaled(uint32 ms, float scale) { return LabScaleKnob::Scaled(ms, scale); }

// Victor Nefarius's drakonid count (retail 42; Nefarian is called at count - 2). A missing or invalid knob (under 3) is `def`.
inline uint32 BwlTestKillCount(char const* name, uint32 def) { return LabScaleKnob::Count(name, def, 3); }

} // namespace mod_blackwing_lair

#endif
