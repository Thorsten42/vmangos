// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MANGOS_LOCALCLOCK_H
#define MANGOS_LOCALCLOCK_H
#include "Common.h"
#include <ctime>
#include "Mcm/McmLab.h"
namespace LocalClock
{
    // neutral: the plain local time (the lab's clock offset is a seam of the TW core, not of the module)
    inline std::tm Local(time_t now = time(nullptr)) { return McmLabLocalTime(now); }
}
#endif
