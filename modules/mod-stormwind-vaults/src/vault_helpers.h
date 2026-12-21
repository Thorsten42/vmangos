// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Two WorldObject helpers of the Tortoise core (WorldObject::GetPointBehindObject, WorldObject::isFacing) that the
// MCM core does not have, kept here with the same arithmetic.
#include "scriptPCH.h"
#include <cmath>

namespace mod_stormwind_vaults
{

// A point `distance` yards behind the object, snapped to the ground and pulled back to the first line-of-sight hit.
inline void GetPointBehindObject(WorldObject const* obj, WorldLocation& location, float distance)
{
    WorldLocation myLocation, behindLocation;
    obj->GetPosition(myLocation);
    obj->GetPosition(behindLocation);

    behindLocation.x -= distance * cos(myLocation.o);
    behindLocation.y -= distance * sin(myLocation.o);

    // TerrainInfo::GetWaterOrGroundLevel is not exported to modules: the map height at that point stands in for it.
    float groundZ = obj->GetMap()->GetHeight(behindLocation.x, behindLocation.y, behindLocation.z, true);
    if (groundZ > INVALID_HEIGHT)
        behindLocation.z = groundZ;

    obj->GetMap()->GetLosHitPosition(myLocation.x, myLocation.y, myLocation.z,
        behindLocation.x, behindLocation.y, behindLocation.z, -0.5f);

    location = behindLocation;
}

// Whether the object's orientation points at `location` within `tolerance` radians.
inline bool IsFacing(WorldObject const* obj, Position const& location, float tolerance = (M_PI_F / 2))
{
    const auto requiredAngle = atan2(location.y - obj->GetPositionY(), location.x - obj->GetPositionX());
    auto minAngle = requiredAngle - tolerance;
    if (minAngle < 0)
        minAngle += (M_PI_F * 2);
    auto maxAngle = requiredAngle + tolerance;
    if (maxAngle > (M_PI_F * 2))
        maxAngle -= M_PI_F;

    const float o = obj->GetOrientation();
    if (maxAngle < minAngle)
        return o <= maxAngle || o >= minAngle;
    return o <= maxAngle && o >= minAngle;
}

}
