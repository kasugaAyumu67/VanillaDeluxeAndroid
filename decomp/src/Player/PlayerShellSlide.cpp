// ov010
#include "Player/Player.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// Mario in the blue shell: he pulls his arms and legs in and slides until he hits a wall and comes back.

#define SHELL_WATER_LIMIT FX32(0.84375)
#define SHELL_SPIN_VELOCITY FX32(0.25)              // slower than this it doesn't turn, and stops at walls
#define SHELL_PUSH_VELOCITY FX32(0.859375)

#define SHELL_SCALE FX32(0.9375)                    // the way it is drawn
#define SHELL_SLIDE_JUMP_TIME 8

bool Player::shellState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
        if (MATH_ABS(velH) >= PLAYER_SHELL_VELOCITY)
            targetVelH = velH < 0 ? -PLAYER_SHELL_VELOCITY : PLAYER_SHELL_VELOCITY;
        else
            setShellTargetSpeed();
        perspectiveScale = SHELL_SCALE;
        slideJumpTimer = SHELL_SLIDE_JUMP_TIME;
        unkB54 = 0;
        actionFlag |= ACTION_IN_SHELL;
        physicsFlag |= PHYSICS_LOW_HITBOX;
        setMovementState(NULL);
        break;

    case STEP_END:
        actionFlag &= ~ACTION_IN_SHELL;
        subActionFlag &= ~SUB_ACTION_SLIDE_JUMP;
        physicsFlag &= ~PHYSICS_LOW_HITBOX;
        transitionFlag &= ~0x20;
        scoreComboBlueShell = 0;
        perspectiveScale = FX32(1);
        break;

    default: {
        fx32 speed = MATH_ABS(velH);
        perspectiveScale = SHELL_SCALE;
        if (speed > SHELL_SPIN_VELOCITY)
            rotation.y += velH >> 1;
        if (velH < 0)
            direction = 1;
        else if (velH > 0)
            direction = 0;

        if (collisionFlag & TOUCHES_GROUND) {
            if (collisionFlag & TOUCHES_LEDGE) {
                rotation.y = getDirectionalRotation(direction);
                switchMainState(&Player::idleState, NULL);
                return true;
            }
            if (getJumpKeyPressed()) {
                if (collisionFlag & TOUCHES_WATER) {
                    u32 stroke = 0;
                    switchMainState(&Player::swimState, &stroke);
                    return true;
                }
                if (trySpinBlockJump())
                    return true;
                shellJump();
            }
            updateRotation(false);
            if (velH == 0) {
                scoreComboBlueShell = 0;
            } else if (speed > SHELL_SPIN_VELOCITY) {
                u32 pitch = 0;                      // it whirs faster than it walks
                if (speed > constants->walkMaxVelocity) {
                    pitch = (u8)(FX_Mul(speed - constants->walkMaxVelocity, FX32(3)) >> 8);
                    if (pitch > 127)
                        pitch = 127;
                }
                if (collisionFlag & TOUCHES_SLIPPERY_GROUND) {
                    updateSlipperySlideParticles();
                    playSFXContinuous(SFX_SHELL_SLIDE, &position, pitch);
                } else if (collisionFlag & TOUCHES_LIQUID) {
                    updateWaterWalkingParticles();
                    playSFXContinuous(SFX_SKID_WATER, &position);
                } else {
                    updateSmokeParticles();
                    playSFXContinuous(SFX_SHELL_SLIDE, &position, pitch);
                }
            }
        } else if (collisionFlag & TOUCHES_WATER) {
            switchMainState(&Player::swimState, NULL);
            return true;
        }

        if ((collisionFlag & TOUCHES_WATER || collisionMgr.getGroundSteepness() == CollisionMgr::STEEPNESS_FLAT)
            && slideTimer == 0) {
            if (velH != 0) {
                if (!getRunKeyHeld() && !getDownKeyHeld()) {
                    leaveShell();
                    return true;
                }
            } else if (!getDownKeyHeld()) {
                leaveShell();
                return true;
            }
        }

        if (collisionFlag & wallCollisionFlags[direction]) {
            if (targetVelH != 0 && MATH_ABS(velH) > SHELL_SPIN_VELOCITY) {
                velH *= -1;
                targetVelH *= -1;
                playSFXUnique(SFX_SHELL_BOUNCE, &position);
            } else {
                velH = 0;
            }
        }

        if (collisionFlag & TOUCHES_WATER) {
            targetVelH = 0;
            if (MATH_ABS(velH) > SHELL_WATER_LIMIT)
                velH = velH > 0 ? SHELL_WATER_LIMIT : -SHELL_WATER_LIMIT;
        } else if (velH <= 0 && environmentFlag & ENVIRONMENT_LEFT_END) {
            targetVelH = 0;
            velH = 0;
            if (!getDownKeyHeld()) {
                leaveShell();
                return true;
            }
        } else if (getRunKeyHeld()) {
            if (collisionFlag & TOUCHES_GROUND) {
                if (collisionMgr.isSlopeSteep()) {
                    if (MATH_ABS(velH) < SHELL_PUSH_VELOCITY)
                        setShellTargetSpeed();
                } else if (MATH_ABS(velH) < MATH_ABS(targetVelH)) {
                    setShellTargetSpeed();
                }
            }
        } else {
            setShellTargetSpeed();
        }

        if (!(collisionFlag & TOUCHES_GROUND)) {
            if (Math::tick(slideJumpTimer) == 0) {
                subActionFlag &= ~SUB_ACTION_SLIDE_JUMP;
            } else {
                accelV = 0;
                subActionFlag |= SUB_ACTION_SLIDE_JUMP;
            }
        }
        updateAnimation();
        break;
    }
    }
    return true;
}

void Player::shellJump()
{
    slideJumpTimer = 0;
    consecutiveJumps = 0;
    playJumpSFX();
    beginJump();
    collisionFlag &= ~TOUCHES_GROUND;
    lastCollisionFlag &= ~TOUCHES_GROUND;
    velH += externalForceH;
    riddenCloudGUID = 0;
    physicsFlag &= ~PHYSICS_IGNORE_HORIZONTAL_KEYS;
}

void Player::leaveShell()
{
    rotation.y = getDirectionalRotation(direction);
    if (collisionFlag & TOUCHES_GROUND) {
        switchMainState(&Player::idleState, NULL);
        return;
    }
    JumpState fall;
    fall.force = velocity.y;
    fall.triggerSFX = false;
    fall.noConsecutive = true;
    fall.allowZeroForce = false;
    switchMainState(&Player::jumpState, &fall);
}

void Player::setShellTargetSpeed()
{
    if (!(collisionFlag & TOUCHES_GROUND))
        return;
    if (collisionMgr.getGroundSteepness() == CollisionMgr::STEEPNESS_FLAT) {
        targetVelH = 0;
        return;
    }
    slideJumpTimer = SHELL_SLIDE_JUMP_TIME;
    targetVelH = getShellSlopeSpeed();
}

// Downhill, always as fast.
fx32 Player::getShellSlopeSpeed() const
{
    if (collisionMgr.isSlopeSteep())
        return unitDirection[collisionMgr.isGroundUphillAbs()] * PLAYER_SHELL_VELOCITY;
    return 0;
}
