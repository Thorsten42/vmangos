// SPDX-License-Identifier: GPL-2.0-or-later
#include "McmTwScripts.h"
#include "McmTwCore.h"
#include "McmTwScriptInfo.h"
// MCM: the profile switch of the script engine. MCM_ROWS_LAYER is set by CMake (option MCM_ROWS_LAYER, PUBLIC on target game).
// The switch removes function bodies and table entries only; no class layout depends on it (abi_layout.h).
#ifndef MANGOS_MCM_PROFILE_H
#define MANGOS_MCM_PROFILE_H
#include "Spells/Spell.h"
#include "McmTwConstants.h"

#ifndef MCM_ROWS_LAYER
#error "MCM_ROWS_LAYER must be set by the build (0 = CPP profile, 1 = ROWS and FULL profiles)"
#endif

#if MCM_ROWS_LAYER
#define MCM_TIER_R(handler) &Map::handler
#else
// Tier R handler of a build without the rows layer: logs once and ends the script.
#define MCM_TIER_R(handler) &Map::ScriptCommand_Unsupported
#endif

#endif
