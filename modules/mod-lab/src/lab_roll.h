// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
#pragma once

/*
 * lab roll: the forced number draws and forced attack-target picks of the lab (`.lab roll`, `.lab pick`). The force tables
 * live here; the core's seam (game/Mcm/McmLab.h: the scope, the pick hook and the urand/irand hook) calls them.
 */

#include "Common.h"

#include <string>

namespace LabRoll
{
    // .lab roll force: the next `uses` draws of exactly (lo, hi) made in `entry`'s scope return `value`
    // (clamped into the range when it fires). false when lo is above hi.
    bool ForceRoll(uint32 entry, uint32 lo, uint32 hi, uint32 value, uint32 uses, uint64 key = 0);   // key: McmLabInstanceKey, 0 = every map
    // .lab pick force: the next `uses` random attack-target picks made in `entry`'s scope return the suitable
    // player with this name (case-insensitive).
    bool ForcePick(uint32 entry, std::string const& playerName, uint32 uses, uint64 key = 0);
    // .lab roll clear: a row keyed by `entry` (entry 0 = every row of both tables)
    void Clear(uint32 entry, uint64 key = 0);   // the rows of one scope: key 0 = those that hold everywhere, a key = that instance's
    void DropInstance(uint64 key);      // the instance is gone: its rows go with it
    // .lab roll list
    std::string List();

    void Install();     // the module's load: fills the core's two hooks
}
