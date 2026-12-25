// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"

const u32 Player::spinJumpSFXs[2] = { 199, 384 };
const fx32 Player::quicksandVelocitiesX[2] = { FX32(0.25), FX32(-0.25) };
const u32 Player::throwSFXs[2][2] = { { 206, 207 }, { 391, 392 } };

const Player::JumpCurveLimitTable Player::jumpCurveLimitTables[2] = {
    { FX32(-4), FX32(-2), FX32(-2.5), FX32(-6), FX32(-8) },
    { FX32(-1), FX32(-0.5), FX32(-0.75), FX32(-1.5), FX32(-2) }
};

const Player::JumpCurveAccelTable Player::jumpCurveAccelTables[2] = {
    { FX32(-0.3438), FX32(-0.0625), FX32(-0.25), FX32(-0.25), FX32(-0.043), -112, FX32(-0.0938), FX32(-0.125), FX32(-0.0625), FX32(-0.5), FX32(-0.125), -592, FX32(-0.3438), FX32(-0.25), FX32(-0.3438), FX32(-0.3438), FX32(-0.1875) },
    { FX32(-0.0938), FX32(-0.043), FX32(-0.0625), FX32(-0.0625), FX32(-0.043), -112, FX32(-0.0938), FX32(-0.125), FX32(-0.0625), FX32(-0.5), FX32(-0.125), -592, FX32(-0.3438), FX32(-0.25), FX32(-0.3438), FX32(-0.3438), FX32(-0.1875) }
};

// How fast the player falls. What pulls it down changes with the velocity: a jump goes higher while its key is held.

s32 Player::smoothRotationY(s16 target, s16 divisor)
{
    return Math::lerp(rotation.y, target, divisor, 0x2000, 0x400);
}

void Player::updateGravityAcceleration()
{
    if (subActionFlag & SUB_ACTION_GROUND_POUNDING)
        return;
    if (subActionFlag & SUB_ACTION_SLIDE_JUMP)
        accelV = 0;
    else if (collisionFlag & TOUCHES_WATER)
        updateSwimGravity();
    else if (collisionFlag & TOUCHES_GROUND)
        accelV = jumpCurveAccel->jumpGravity;
    else
        updateJumpGravity();
}

void Player::updateSwimGravity()
{
    if (velocity.y < 0) {
        if (velocity.y < targetVelV)
            accelV = jumpCurveAccel->swimDescend;
        else
            accelV = jumpCurveAccel->swimPeak;
    } else {
        accelV = jumpCurveAccel->swimAscend;
    }
}

void Player::updateJumpGravity()
{
    if (jumpDuration != 0)
        accelV = 0;
    else if (mainState == &Player::swimState)
        accelV = jumpCurveAccelTables[0].jumpGravity;
    else if (mainState == &Player::spinJumpState)
        updateSpinJumpGravity();
    else if (physicsFlag & PHYSICS_BUMPED)
        updateShortJumpGravity();
    else if (actionFlag & ACTION_BOUNCY_BRICKS_JUMP)
        updateBouncyBricksJumpGravity();
    else if (physicsFlag & PHYSICS_WATER_TALL_JUMP)
        updateTallJumpGravity();
    else if (!(physicsFlag & PHYSICS_TALL_JUMP) && getJumpKeyHeld())
        updateTallJumpGravity();
    else
        updateShortJumpGravity();
}

void Player::updateJumpFallGravity()
{
    if (velocity.y < 0 && velocity.y > FX32(-2))
        accelV = jumpCurveAccel->fallPeak;
    else
        accelV = jumpCurveAccel->jumpGravity;
}

void Player::updateShortJumpGravity()
{
    if (velocity.y <= FX32(1.5))
        physicsFlag &= ~PHYSICS_TALL_JUMP;
    if (subActionFlag & SUB_ACTION_MEGA_JUMP) {
        if (velocity.y < 0 && velocity.y > FX32(-2))
            accelV = jumpCurveAccel->megaFallPeak;
        else
            accelV = jumpCurveAccel->megaJumpGravity;
    } else {
        updateJumpFallGravity();
    }
}

void Player::updateTallJumpGravity()
{
    if (subActionFlag & SUB_ACTION_MEGA_JUMP) {
        if (velocity.y > FX32(2.5))
            accelV = jumpCurveAccel->megaJumpAscend;
        else if (velocity.y > FX32(1.5))
            accelV = jumpCurveAccel->megaJumpPeak;
        else
            accelV = jumpCurveAccel->megaJumpGravity;
    } else {
        if (velocity.y > FX32(2.5))
            accelV = jumpCurveAccel->jumpAscend;
        else if (velocity.y > FX32(1.5))
            accelV = jumpCurveAccel->jumpPeak;
        else
            updateJumpFallGravity();
    }
}

void Player::updateBouncyBricksJumpGravity()
{
    if (velocity.y > FX32(1.5))
        accelV = jumpCurveAccel->jumpAscend;
    else
        updateJumpFallGravity();
}

void Player::updateSpinJumpGravity()
{
    if (velocity.y > 0)
        accelV = jumpCurveAccel->spinJumpAscend;
    else if (subActionFlag & SUB_ACTION_DRILL_SPIN)
        accelV = FX32(-0.25);
    else
        accelV = jumpCurveAccel->spinJumpDescend;
}

void Player::updateVerticalVelocityLimit()
{
    if (subActionFlag & SUB_ACTION_SNOW_STUCK)
        return;
    if (constrainedMovement == CONSTRAINED_CARRIED) {
        targetVelV = 0;
        return;
    }
    if (Game::getPlayerDead(linkedPlayerID)) {
        targetVelV = FX32(-4);
        return;
    }
    if (mainState == &Player::groundPoundState) {
        if (collisionFlag & TOUCHES_WATER)
            targetVelV = FX32(-3);
        else
            targetVelV = FX32(-6);
        return;
    }
    if (collisionFlag & TOUCHES_WATER) {
        if (Game::flags & Game::FLAG_FLOATING)
            targetVelV = FX32(1);
        else if (physicsFlag & PHYSICS_WATER_IN || isHoldingActor())
            targetVelV = FX32(1);
        else if (getJumpKeysHeld())
            targetVelV = FX32(-0.5);
        else
            targetVelV = FX32(-1.5);
        return;
    }
    if (mainState == &Player::spinJumpState) {
        if (subActionFlag & SUB_ACTION_DRILL_SPIN)
            targetVelV = FX32(-4);
        else
            targetVelV = FX32(-0.75);
        return;
    }

    const JumpCurveLimitTable* limits = jumpCurveLimit;
    if (mainState == &Player::swimState)
        limits = jumpCurveLimitTables;
    if (actionFlag & ACTION_WALL_SLIDE)
        targetVelV = limits->wallSlide;
    else if (subActionFlag & SUB_ACTION_MEGA_JUMP)
        targetVelV = limits->megaJump;
    else if (isMini() && mainState != &Player::swimState)
        targetVelV = FX32(-2.5);
    else
        targetVelV = limits->standard;
}
