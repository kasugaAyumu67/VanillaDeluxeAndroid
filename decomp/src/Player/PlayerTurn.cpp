// ov010
#include "Player/Player.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

#define SKID_VELOCITY FX32(2.5)                     // from here on it skids before it turns

enum TurnStep { TURN_SLOWLY = 1, TURN_SKID, TURN_STAND, TURN_END };

const s16 Player::turnEndRotationY[2] = { 0x5000, -0x5000 };

bool Player::turnState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        unkAF4 = -velH;
        if (!isMega() && !(subActionFlag & SUB_ACTION_CARRYING)
            && !(collisionFlag & (TOUCHES_WATER | TOUCHES_TIGHTROPE))) {
            bool skids;
            if (collisionFlag & TOUCHES_SLIPPERY_GROUND)
                skids = (velH <= -SKID_VELOCITY && getRightKeyHeld() && direction == 0)
                    || (velH >= SKID_VELOCITY && getLeftKeyHeld() && direction == 1);
            else
                skids = MATH_ABS(velH) >= SKID_VELOCITY;
            if (skids) {
                skidTurn = true;
                setAnimation(ANIM_TURN, false, FRAME_RESTART, FX32(1), 0);
                mainStateStep++;
            }
        }
        turnVerticalVelocityStep = MATH_ABS(velH) >> 11 & 0xF;
        turnTimer = 0;
        turnedFrom = direction;
        direction ^= 1;
        targetVelH = 0;
        setMovementState(NULL);
        break;

    case STEP_END:
        skidTurn = false;
        break;

    default: {
        if (subActionFlag & SUB_ACTION_CARRYING)
            holdingItemFlag = true;
        if (tryGroundStates())
            return true;
        s16 target = getDirectionalRotation(direction);
        switch (mainStateStep) {
        case TURN_SLOWLY:
            turnToDirection(false);
            if (rotation.y == target) {
                rotation.y = target;
                u32 blend = 1;
                switchMainState(&Player::idleState, &blend);
            } else {
                updateAnimation();
            }
            return true;

        case TURN_SKID:
            if (velH == 0) {
                turnTimer = 8;
                mainStateStep++;
            }
            if (!getHorizontalKeysHeld()) {
                u32 blend = 0;
                if (velH != 0)
                    direction = velH < 0 ? 1 : 0;
                rotation.y = getDirectionalRotation(direction);
                switchMainState(&Player::idleState, &blend);
                return true;
            }
            break;

        case TURN_STAND:
            if (Math::tick(turnTimer) == 0) {
                mainStateStep++;
                setAnimation(ANIM_TURN_END, false, FRAME_RESTART, FX32(4), 0);
                setMovementState(&Player::normalMovement);
            }
            break;

        default:
            if (isBodyAnimationCompleted()) {
                endTurn();
                u32 blend = 0;
                switchMainState(&Player::idleState, &blend);
                return true;
            }
            break;
        }

        if (velH != 0) {
            if (isMini() && collisionFlag & TOUCHES_LIQUID) {
                if (velH < 0)
                    updateWaterWalkingParticlesLeft();
                else if (velH > 0)
                    updateWaterWalkingParticlesRight();
                playSFXContinuous(SFX_SKID_WATER, &position);
            } else {
                if (collisionFlag & TOUCHES_SLIPPERY_GROUND)
                    updateSlipperySkidParticles();
                else
                    updateSmokeParticles();
                playSFXContinuous(SFX_SKID, &position);
            }
        }
        updateAnimation();
        break;
    }
    }
    return true;
}

// ANIM_TURN_END turns the model on its own, so that it starts from the other side.
void Player::endTurn()
{
    if ((turnedFrom ^ 1) == direction)
        rotation.y = turnEndRotationY[turnedFrom];
    else
        rotation.y = turnEndRotationY[direction];
}

bool Player::turnToDirection(bool ignorePowerup)
{
    s32 step = currentPowerup == POWERUP_MEGA ? 0x1600 : 0x2000;
    s16 target = ignorePowerup ? directionalRotationY[direction] : getDirectionalRotation(direction);
    if (rotation.y == target)
        return true;
    if (rotation.y < target) {
        rotation.y += step;
        if (rotation.y >= target) {
            rotation.y = target;
            return true;
        }
    } else if (rotation.y > target) {
        rotation.y -= step;
        if (rotation.y <= target) {
            rotation.y = target;
            return true;
        }
    }
    return false;
}
