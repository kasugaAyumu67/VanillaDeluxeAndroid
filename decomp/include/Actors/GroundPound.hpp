#pragma once

#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"

// Whether a mega player's ground pound shakes this view now, also for those that don't stand on the ground.
inline bool isMegaGroundPounded(u8 viewID)
{
    u32 trigger = Stage::globalCollisionTrigger;
    return (trigger & (COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0) && Stage::megaGroundPoundViews[0] & 1 << viewID)
        || (trigger & (COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1) && Stage::megaGroundPoundViews[1] & 1 << viewID);
}
