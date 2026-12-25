// ov000
#include "Game/Game.hpp"
#include "Physics/CollisionMgr.hpp"

void CollisionMgr::setPlayerUpdate()
{
    lastPlayerUpdate = Game::actorTimer;
}

bool CollisionMgr::canSlide() const
{
    return isSlopeSteep() && (collisionResult & ON_TIGHTROPE) == 0 && getBottomModifierType() != TILE_NO_SLIDING
        && getBottomModifierType() != TILE_SLOW;
}

bool CollisionMgr::canSlideSteep() const
{
    return isSlopeSteep() && getGroundSteepness() == STEEPNESS_1X1 && getBottomModifierType() != TILE_NO_SLIDING
        && getBottomModifierType() != TILE_SLOW;
}
