// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MCM_SEAMS_H
#define MCM_SEAMS_H
// Neutral side of the observer seams (patch 14): a core without an observer defines both as nothing.
#define MCM_SEAM_STEP_FAILED() do { } while (0)
#define MCM_SEAM_EVADE(unit, what) do { } while (0)
#endif
