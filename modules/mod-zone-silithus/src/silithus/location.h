// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "scriptPCH.h"

namespace mod_zone_silithus
{

// Tortoise's Movement::Location (a position with an orientation) and the MotionMaster::MovePoint overload taking it, SetCallsForHelp, which the core here lacks.
struct Location
{
    float x;
    float y;
    float z;
    float orientation;
};

inline void MovePointTo(Creature* creature, uint32 id, Location const& location, uint32 options = MOVE_NONE, float speed = 0.0f, float finalOrientation = -10)
{
    creature->GetMotionMaster()->MovePoint(id, location.x, location.y, location.z, options, speed, finalOrientation);
}

// Tortoise's Creature::SetCallsForHelp: the creature calls for help while fighting (the default call-for-help distance), or never.
inline void SetCallsForHelp(Creature* creature, bool callsForHelp)
{
    creature->SetCallForHelpDist(callsForHelp ? 5.0f : 0.0f);
}

}
