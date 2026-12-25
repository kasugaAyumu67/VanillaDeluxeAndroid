// ov010
#include "Player/Player.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// How fast the player goes along the ground or through the air: the speed it wants to have (targetVelH) and how much
// closer velH comes to that in a frame (accelH).

#define MEGA_PIPE_VELOCITY FX32(3)          // while Mega Mario breaks pipes and blocks
#define MEGA_BLOCK_VELOCITY FX32(2.75)

#define SWIM_VELOCITY FX32(1.125)
#define SHELL_SWIM_VELOCITY FX32(1.6875)
#define SHELL_WATER_WALK_VELOCITY FX32(0.84375)

#define SLOW_VELOCITY FX32(0.5)             // below it getting faster has its own rules

const fx32 Player::uphillStopAccelerations[CollisionMgr::STEEPNESS_COUNT] = { 0x80, 0x80, 0xC0, 0x1E0, 0x2C0 };
const fx32 Player::uphillAccelerations[CollisionMgr::STEEPNESS_COUNT] = { 0x180, 0x180, 0x180, 0x1E0, 0x2C0 };
const fx32 Player::downhillStopAccelerations[CollisionMgr::STEEPNESS_COUNT] = { 0x80, 0x80, 0xC0, 0x1E0, 0x2C0 };
const fx32 Player::downhillAccelerations[CollisionMgr::STEEPNESS_COUNT] = { 0x180, 0x180, 0x180, 0x1E0, 0x2C0 };

void Player::unusedRunUpdateMovement()
{
    if (actionFlag & ACTION_UNUSED_FAST_RUN) {
        targetVelH = FX_Mul(constants->dashMaxVelocity, FX32(1.5));
        velH = FX_Mul(velH, FX32(1.5));
        if (targetVelH < 0) {
            if (velH < targetVelH)
                velH = targetVelH;
        } else if (velH > targetVelH) {
            velH = targetVelH;
        }
    } else if (isMega()) {
        targetVelH = constants->dashThreshold;
    } else if (getRunKeyHeld()) {
        targetVelH = constants->dashMaxVelocity;
    } else {
        targetVelH = constants->dashThreshold;
    }
}

void Player::updateHorizontalMovement()
{
    if (actionFlag & (ACTION_WALL_JUMP | ACTION_IN_SHELL) || subActionFlag & SUB_ACTION_LOCK_HORIZONTAL)
        return;
    if (collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND)) {
        updateQuicksandHorizontalVelocity();
        return;
    }
    if (collisionFlag & TOUCHES_WATER) {
        updateHorizontalVelocityLimit();
        return;
    }
    if (actionFlag & ACTION_CROUCH_MOVEMENT)
        crouchMovement();
    else
        updateMovementState();
    if (!(collisionFlag & TOUCHES_GROUND) && MATH_ABS(velH) > constants->dashMaxVelocity) {
        if (velH < 0)
            velH = -constants->dashMaxVelocity;
        else
            velH = constants->dashMaxVelocity;
    }
}

// In water.
void Player::updateHorizontalVelocityLimit()
{
    if (!(lastCollisionFlag & TOUCHES_WATER))
        waterBrakeTimer = 4;
    if (currentPowerup == POWERUP_SHELL) {
        if (collisionFlag & TOUCHES_GROUND) {
            limitHorizontalVelocity(SHELL_WATER_WALK_VELOCITY);
            if (mainState != &Player::crouchState && getHorizontalKeysHeld())
                targetVelH = unitDirection[direction] * SHELL_WATER_WALK_VELOCITY;
            else
                targetVelH = 0;
        } else {
            limitHorizontalVelocity(SHELL_SWIM_VELOCITY);
            if (getHorizontalKeysHeld())
                targetVelH = unitDirection[direction] * SHELL_SWIM_VELOCITY;
            else
                targetVelH = 0;
        }
    } else {
        if (collisionFlag & TOUCHES_GROUND) {
            limitHorizontalVelocity(constants->walkMaxVelocityWater);
            if (mainState != &Player::crouchState && getHorizontalKeysHeld())
                targetVelH = unitDirection[direction] * constants->walkMaxVelocityWater;
            else
                targetVelH = 0;
        } else {
            limitHorizontalVelocity(SWIM_VELOCITY);
            if (getHorizontalKeysHeld())
                targetVelH = unitDirection[direction] * SWIM_VELOCITY;
            else
                targetVelH = 0;
        }
    }
}

void Player::limitHorizontalVelocity(fx32 target)
{
    if (!waterBrakeTimer)
        return;
    if (velH < 0) {
        if (velH < -target) {
            velH += FX32(0.5);
            if (velH > -target)
                velH = -target;
        }
    } else if (velH > 0) {
        if (velH > target) {
            velH -= FX32(0.5);
            if (velH < target)
                velH = target;
        }
    }
}

void Player::updateQuicksandHorizontalVelocity()
{
    u32 keys = getHorizontalKeysHeld();
    if (!(collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND)))
        return;
    if (keys) {
        targetVelH = quicksandVelocitiesX[horizontalKeysDirection[keys]];
        limitToTarget();
    } else {
        velH = 0;
        targetVelH = 0;
    }
}

void Player::groundPoundMovement()
{
    targetVelH = 0;
}

void Player::crouchMovement()
{
    if (collisionFlag & TOUCHES_GROUND || !getHorizontalKeysHeld())
        targetVelH = 0;
    else if (isMega())
        targetVelH = constants->walkMaxVelocity * unitDirection[direction];
    else if (getRunKeyHeld())
        targetVelH = constants->dashMaxVelocity * unitDirection[direction];
    else
        targetVelH = constants->walkMaxVelocity * unitDirection[direction];
}

void Player::ledgeMovement()
{
    u32 keys = getHorizontalKeysHeld();
    if (keys) {
        u8 side = horizontalKeysDirection[keys];
        fx32 speed;
        if (isMega())
            speed = unitDirection[side] * FX32(1.25);
        else if (getRunKeyHeld())
            speed = unitDirection[side] * FX32(1.25);
        else
            speed = unitDirection[side] * FX32(1);
        targetVelH = FX_Mul(speed, collisionMgr.getSlopeWalkSpeed(side));
    } else {
        targetVelH = 0;
    }
}

void Player::normalMovement()
{
    if (subActionFlag & SUB_ACTION_LOCK_HORIZONTAL || jumpLockHorizontalTimer)
        return;

    u32 keys = getHorizontalKeysHeld();
    if (keys) {
        u8 side = horizontalKeysDirection[keys];
        s32 unit = unitDirection[side];
        if (isMega()) {
            targetVelH = FX_Mul(getWalkMaxVelocity() * unit, collisionMgr.getSlopeWalkSpeed(side));
        } else if (!(collisionFlag & TOUCHES_GROUND)) {
            if (actionFlag & ACTION_SPINNING) {
                targetVelH = unit * FX32(1.5);
            } else {
                fx32 walk;
                fx32 dash;
                if (higherJumpFlag == 1) {
                    walk = constants->walkMaxVelocityHigherJump;
                    dash = constants->dashMaxVelocityHigherJump;
                } else if (jumpFromLedge == 1) {
                    walk = FX32(1);
                    dash = FX32(1.25);
                } else {
                    walk = constants->walkMaxVelocity;
                    dash = constants->dashMaxVelocity;
                }
                // What is faster than walking stays as it is without the run key.
                if (unit < 0) {
                    if (velH <= -dash || getRunKeyHeld())
                        targetVelH = -dash;
                    else if (velH < -walk)
                        targetVelH = velH;
                    else
                        targetVelH = -walk;
                } else {
                    if (velH >= dash || getRunKeyHeld())
                        targetVelH = dash;
                    else if (velH > walk)
                        targetVelH = velH;
                    else
                        targetVelH = walk;
                }
            }
        } else {
            if (constrainedMovement == CONSTRAINED_PUSHING) {
                if (subActionFlag & SUB_ACTION_PUSHING_PLAYER) {
                    if (getRunKeyHeld() && !(subActionFlag & SUB_ACTION_PLAYER_PUSHES_BACK))
                        setRunTarget(unit * FX32(1.5625), side);
                    else
                        setWalkTarget(getWalkMaxVelocity() * unit, side);
                } else {
                    setWalkTarget(unit * FX32(0.75), side);
                }
            } else if (!(collisionFlag & TOUCHES_TIGHTROPE) && getRunKeyHeld()) {
                fx32 speed;
                if (higherJumpFlag == 1)
                    speed = constants->dashMaxVelocityHigherJump * unit;
                else if (isStarman())
                    speed = constants->dashMaxVelocityStarman * unit;
                else
                    speed = constants->dashMaxVelocity * unit;
                setRunTarget(speed, side);
            } else {
                setWalkTarget(getWalkMaxVelocity() * unit, side);
                if (collisionFlag & TOUCHES_TIGHTROPE)
                    limitToTarget();
            }
            if (environmentFlag & ENVIRONMENT_SLOW_GROUND) {
                if (isMini())
                    targetVelH >>= 1;
                else
                    targetVelH >>= 2;
                limitToTarget();
            }
        }
    } else {
        if (MATH_ABS(velH) < FX32(0.5) && collisionMgr.changeFlags & CollisionMgr::SLOPE_TURNED) {
            velH = 0;
            targetVelH = 0;
        } else if (collisionMgr.canSlideSteep()) {
            targetVelH = collisionMgr.isGroundUphillAbs() ? FX32(-0.25) : FX32(0.25);
        } else {
            targetVelH = 0;
        }
    }

    if (isMega()) {
        if (collisionFlag & TOUCHES_BROKEN_PIPE)
            limitBothVelocities(MEGA_PIPE_VELOCITY);
        else if (collisionFlag & TOUCHES_BROKEN_BLOCK)
            limitBothVelocities(MEGA_BLOCK_VELOCITY);
    }
}

void Player::unusedRunUpdateAcceleration()
{
    accelH = accelerations.unk48;
}

void Player::updateHorizontalAcceleration()
{
    getHorizontalKeysHeld();
    fx32 speed = MATH_ABS(velH);
    if (collisionFlag & TOUCHES_WATER) {
        if (currentPowerup == POWERUP_SHELL) {
            if (targetVelH != 0) {
                if (isTurning())
                    accelH = 0x100;
                else if (speed > MATH_ABS(targetVelH))
                    accelH = 0x100;
                else
                    accelH = 0xE0;
            } else if (mainState == &Player::crouchState && collisionFlag & TOUCHES_GROUND) {
                accelH = 0xE0;
            } else {
                accelH = 0x40;
            }
        } else {
            if (targetVelH != 0) {
                if (isTurning())
                    accelH = accelerations.swimTurn;
                else if (speed > MATH_ABS(targetVelH))
                    accelH = accelerations.swimTurn;
                else
                    accelH = accelerations.swim;
            } else if (mainState == &Player::crouchState && collisionFlag & TOUCHES_GROUND) {
                accelH = accelerations.swim;
            } else {
                accelH = accelerations.swimStop;
            }
        }
    } else if (collisionFlag & TOUCHES_GROUND) {
        if (mainState == &Player::bumpedState)
            accelH = accelerations.shocked;
        else if (constrainedMovement == CONSTRAINED_SHOCKED)
            accelH = accelerations.shocked;
        else
            updateGroundAcceleration();
    } else {
        updateAirAcceleration();
    }
}

void Player::updateAirAcceleration()
{
    if (subActionFlag & SUB_ACTION_LOCK_HORIZONTAL || jumpLockHorizontalTimer) {
        accelH = 0;
        return;
    }
    u32 keys = getHorizontalKeysHeld();
    fx32 forward = velH * horizontalKeysUnitDirection[keys];
    if (constrainedMovement == CONSTRAINED_SHOCKED) {
        accelH = 0;
        return;
    }
    if (keys) {
        fx32 speed = MATH_ABS(velH);
        if (forward < 0)
            accelH = accelerations.airTurn;
        else if (speed < SLOW_VELOCITY)
            accelH = 0x120;
        else if (speed < constants->walkMaxVelocity)
            accelH = getRunKeyHeld() ? accelerations.walkRunKey : accelerations.walk;
        else if (speed < constants->dashThreshold)
            accelH = accelerations.dash;
        else
            accelH = accelerations.dashFast;
    } else {
        accelH = 0;
    }
}

// On ice.
void Player::updateSlipperyAcceleration()
{
    if (!(collisionFlag & TOUCHES_SLIPPERY_GROUND))
        return;
    fx32 speed = MATH_ABS(velH);
    if (targetVelH != 0) {
        if (velH != 0 && isTurning()) {
            if (speed < constants->walkMaxVelocity)
                accelH = FX_Mul(accelH, FX32(0.125));
            else
                accelH = FX_Mul(accelH, FX32(0.375));
        } else if (!(subActionFlag & SUB_ACTION_SLIDING)) {
            if (speed < SLOW_VELOCITY)
                accelH = FX_Mul(accelH, FX32(0.25));
        }
    } else if (mainState == &Player::turnState) {
        if (animID == ANIM_TURN)
            accelH = FX_Mul(accelH, FX32(0.375));
        else
            accelH = FX_Mul(accelH, FX32(0.1875));
    } else if (speed < SLOW_VELOCITY) {
        accelH = 0x10;
    } else {
        accelH = FX_Mul(accelH, FX32(0.375));
    }
}

void Player::updateGroundAcceleration()
{
    if (collisionFlag & TOUCHES_TIGHTROPE) {
        accelH = accelerations.tightrope;
    } else if (!collisionMgr.isSlopeSteep() && MATH_ABS(velH) > constants->dashMaxVelocity) {
        if (subActionFlag & SUB_ACTION_SLIDING)
            updateSlopeAcceleration(false);
        else
            accelH = accelerations.turn << 2;
    } else if (subActionFlag & SUB_ACTION_SLIDING) {
        updateSlopeAcceleration(false);
    } else if (mainState == &Player::turnState) {
        updateSkidAcceleration();
    } else {
        updateSlopeAcceleration(true);
    }

    if (constrainedMovement == CONSTRAINED_PUSHING) {
        if (targetVelH > 0) {
            if (velH < targetVelH)
                accelH >>= 2;
        } else if (targetVelH < 0) {
            if (velH > targetVelH)
                accelH >>= 2;
        }
    }
    if (mainState != &Player::turnState)
        updateSlipperyAcceleration();
}

void Player::updateSkidAcceleration()
{
    u8 side;
    if (velH < 0)
        side = LEFT;
    else if (velH > 0)
        side = RIGHT;
    else
        side = direction;

    if (animID == ANIM_TURN) {
        if (collisionMgr.isGroundSteep() && collisionMgr.isGroundUphill(side)) {
            if (collisionFlag & TOUCHES_SLIPPERY_GROUND)
                accelH = 0x160;
            else
                accelH = 0x180;
            return;
        }
        accelH = accelerations.skid;
    } else if (animID == ANIM_TURN_END) {
        accelH = 0x400;
    } else {
        updateFlatAcceleration();
    }
    updateSlipperyAcceleration();
}

// walking: not a slide, whose friction is always the same.
void Player::updateSlopeAcceleration(bool walking)
{
    if (collisionMgr.isGroundSteep()) {
        if (collisionMgr.isGroundUphill(direction)) {
            if (getHorizontalKeysHeld())
                accelH = uphillAccelerations[collisionMgr.getGroundSteepness()];
            else
                accelH = uphillStopAccelerations[collisionMgr.getGroundSteepness()];
            if (actionFlag & ACTION_IN_SHELL)
                accelH <<= 1;
        } else {
            if (subActionFlag & SUB_ACTION_SLIDING && collisionFlag & TOUCHES_SMOOTH_GROUND)
                accelH = 0;
            else if (getHorizontalKeysHeld())
                accelH = downhillAccelerations[collisionMgr.getGroundSteepness()];
            else
                accelH = downhillStopAccelerations[collisionMgr.getGroundSteepness()];
        }
    } else {
        if (subActionFlag & SUB_ACTION_SLIDING && collisionFlag & TOUCHES_SMOOTH_GROUND) {
            accelH = 0;
        } else if (walking || collisionFlag & TOUCHES_SLIPPERY_GROUND) {
            updateFlatAcceleration();
            if (actionFlag & ACTION_IN_SHELL)
                accelH <<= 1;
        } else {
            accelH = 0x120;
        }
    }
}

void Player::updateFlatAcceleration()
{
    fx32 speed = velH;
    if (targetVelH == 0) {
        if (speed * unitDirection[direction] < 0)
            accelH = accelerations.stopBackwards;
        else
            accelH = accelerations.walk;
        return;
    }
    if (FX_Mul(speed, targetVelH) < 0) {
        accelH = accelerations.turn;
        return;
    }
    speed = MATH_ABS(speed);
    if (speed < SLOW_VELOCITY)
        accelH = isMega() ? 0x400 : 0x120;
    else if (speed < constants->walkMaxVelocity)
        accelH = getRunKeyHeld() ? accelerations.walkRunKey : accelerations.walk;
    else if (speed < constants->dashThreshold)
        accelH = accelerations.dash;
    else
        accelH = accelerations.dashFast;
}

void Player::unusedRunUpdateVelocity()
{
    if (velH < targetVelH)
        velH = MATH_MIN(velH + accelH, targetVelH);
    else if (velH > targetVelH)
        velH = MATH_MAX(velH - accelH, targetVelH);

    s16 angle = unusedRunGetAngle();
    if (!(actionFlag & ACTION_UNUSED_FAST_RUN) && angle > 0x1800)
        angle = 0x1800;
    velocity.x = FX_Mul(FX_Mul(velH, FX_Cos(angle)), FX_Sin(lastRotation.y));
    velocity.y = FX_Mul(velH, FX_Sin(angle));
}

s16 Player::unusedRunGetAngle() const
{
    if (!(actionFlag & ACTION_UNUSED_FAST_RUN) && lastRotation.x > 0x1800)
        return 0x1800;
    return lastRotation.x;
}

inline void Player::approachTargetVelocity(fx32 step)
{
    if (velH < targetVelH)
        velH = MATH_MIN(velH + step, targetVelH);
    else if (velH > targetVelH)
        velH = MATH_MAX(velH - step, targetVelH);
}

void Player::updateVelocity()
{
    if (collisionMgr.attached) {
        approachTargetVelocity(accelH);
        velocity.x = velH;
        applyVelocityToPosition(Vec3(FX_Mul(velocity.x, FX_Cos(collisionMgr.surfaceAngle)),
                                     FX_Mul(velocity.x, FX_Sin(collisionMgr.surfaceAngle)), velocity.z));
        return;
    }

    if (subActionFlag & SUB_ACTION_SLIDING) {
        approachTargetVelocity(accelH);
    } else if (velH != targetVelH) {
        u32 side = velH < 0 ? LEFT : RIGHT;
        fx32 slope;
        if (side == LEFT ? velH > targetVelH : velH < targetVelH) {
            slope = collisionMgr.getSlopeAcceleration(side);
        } else {
            if (environmentFlag & ENVIRONMENT_SLOW_GROUND)
                slope = FX32(1);
            else
                slope = collisionMgr.getSlopeBraking(side);
            if (collisionMgr.isSlopeSteep() && !collisionMgr.isGroundUphill(side))
                slope = FX_Mul(slope, collisionMgr.getSlopeDownhillBraking());
        }
        approachTargetVelocity(FX_Mul(accelH, slope));
    }
    velocity.x = velH;

    // Quicksand pulls it down at its own speed.
    if (!(hitsTiles == true && collisionMgr.collisionResult & CollisionMgr::GROUND_ANY
            && collisionMgr.getBottomModifierType() == TILE_QUICKSAND)) {
        if (velocity.y < targetVelV)
            velocity.y = MATH_MIN(velocity.y - accelV, targetVelV);
        else if (velocity.y > targetVelV)
            velocity.y = MATH_MAX(velocity.y + accelV, targetVelV);
    }
    applyDirectionalVelocity(collisionMgr.getGroundAngle(velocity.x < 0));
}
