#ifndef MANGOS_LABSELECTORHOOK_H
#define MANGOS_LABSELECTORHOOK_H

#include "Common.h"
#include "McmCoreApi.h"

class Unit;
class Creature;

// `.lab selector cpp`: the C++ Thekal selector of mod-zulgurub (its own ChargeUnitSelector run through Creature::ProcessThreatList on the
// given creature's threat list). The module fills this pointer when it loads; it stays null on a world without that module.
extern MCM_CORE_API Unit* (*g_labCppSelector)(Creature*);
#endif
