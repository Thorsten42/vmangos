#pragma once

// The shared randoms (urand/irand in Util.cpp) consult this hook before they draw. src/shared cannot include src/game,
// so the lab seam (game/Mcm/McmLab) registers its force function here; a null pointer forces nothing.

#include "Common.h"

typedef bool (*LabRollForceRangeFn)(uint32 lo, uint32 hi, uint32& out);

void LabRollSetForceRangeHook(LabRollForceRangeFn fn);

// true and the forced value when a force for exactly (lo, hi) fired.
bool LabRollHookTryForceRange(uint32 lo, uint32 hi, uint32& out);
