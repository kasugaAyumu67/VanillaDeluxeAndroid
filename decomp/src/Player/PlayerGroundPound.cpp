// ov010
#include "Player/Player.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/ViewShaker.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

enum GroundPoundStep {
    POUND_ROLL = 1,                                 // it turns over once
    POUND_HANG,
    POUND_FALL,
    POUND_STAY,                                     // on the ground, while the key is held
    POUND_MEGA_STAY,
    POUND_GET_UP
};

inline void Player::slideFromGroundPound(fx32 speed)
{
    velH = speed;
    if (currentPowerup == POWERUP_SHELL) {
        velH = velH < 0 ? -PLAYER_SHELL_VELOCITY : PLAYER_SHELL_VELOCITY;
        switchMainState(&Player::shellState, NULL);
    } else {
        switchMainState(&Player::slideState, NULL);
    }
}

bool Player::groundPoundState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        groundPoundTimer = 0;
        groundPoundFlag = false;
        consecutiveJumps = 0;
        rotation.y = getDirectionalRotation(direction);
        velH = 0;
        targetVelH = 0;
        accelV = 0;
        poundGroundFrames = 0;
        if (arg != NULL)
            beginGroundPoundHang();
        else
            beginGroundPoundRoll();
        setMovementState(&Player::groundPoundMovement);
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        physicsFlag |= PHYSICS_LOW_HITBOX | PHYSICS_NO_SWIM_START;
        physicsFlag &= ~(PHYSICS_NOT_SHOOTING | PHYSICS_WALKING_ON_WATER);
        break;

    case STEP_END:
        targetVelV = FX32(-4);
        actionFlag &= ~(ACTION_IN_SHELL | ACTION_GROUND_POUNDING);
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        physicsFlag &= ~(PHYSICS_LOW_HITBOX | PHYSICS_NO_SWIM_START | PHYSICS_GROUND_POUND_PRE_LAND);
        break;

    default:
        Math::tick(poundHangTimer);
        if (environmentFlag & ENVIRONMENT_SUBMERGED)
            physicsFlag &= ~PHYSICS_NO_SWIM_START;
        if (mainStateStep >= POUND_STAY && collisionFlag & TOUCHES_GROUND && tryKeyJump())
            return true;

        switch (mainStateStep) {
        case POUND_ROLL:
            if (isBodyAnimationCompleted())
                beginGroundPoundHang();
            break;

        case POUND_HANG:
            if (poundHangTimer == 0) {
                beginGroundPoundFall();
                updateGroundPoundPreLand();
            }
            break;

        case POUND_FALL:
            if (collisionFlag & TOUCHES_GROUND) {
                if (!getDownKeyHeld() && !isMega())
                    physicsFlag &= ~PHYSICS_GROUND_POUND_PRE_LAND;
                if (collisionFlag & TOUCHES_LEDGE) {
                    spawnGroundPoundLandParticles();
                    switchMainState(&Player::ledgeHangState, (void*)true);
                    return true;
                }
                if (poundGroundFrames == 0 && riddenCloudGUID == 0) {
                    spawnGroundPoundLandParticles();
                    if (currentPowerup == POWERUP_MEGA) {
                        ViewShaker::start(ViewShaker::MEGA_GROUND_POUND, viewID, linkedPlayerID);
                        Stage::spawnMegaDrop();
                        if (!Stage::muteGroundPound)
                            playSFXUnique(SFX_GROUND_POUND_MEGA, &position);
                    } else if (currentPowerup == POWERUP_MINI) {
                        if (!Stage::muteGroundPound)
                            playSFXUnique(SFX_GROUND_POUND_MINI, &position);
                    } else if (!Stage::muteGroundPound) {
                        playSFXUnique(SFX_GROUND_POUND, &position);
                    }
                }
                if (collisionMgr.canSlide()) {
                    actionFlag &= ~ACTION_GROUND_POUNDING;
                    if (collisionMgr.getGroundSteepness() >= 2)
                        slideFromGroundPound(getSlideSpeed(collisionMgr.isGroundUphillAbs()));
                    else
                        slideFromGroundPound(getSlideSpeed(collisionMgr.isGroundUphillAbs()) >> 1);
                    return true;
                }
                if (!getDownKeyHeld() || collisionFlag & TOUCHES_TIGHTROPE || poundGroundFrames > 0) {
                    if (landGroundPound())
                        return true;
                } else {
                    poundGroundFrames++;
                    velocity.y = 0;
                    accelV = 0;
                }
            } else {
                if (getDownKeyHeld())
                    updateGroundPoundPreLand();
                if (poundHangTimer == 0)
                    accelV = jumpCurveAccel->jumpGravity;
                poundGroundFrames = 0;
                if (getUpKeyHeld()) {
                    switchMainState(&Player::jumpState, NULL);
                    return true;
                }
            }
            break;

        case POUND_STAY:
            if (!getCrouchKeyHeld()) {
                if (currentPowerup == POWERUP_SHELL) {
                    switchMainState(&Player::shellState, NULL);
                    return true;
                }
                if (isBodyAnimationCompleted()) {
                    setAnimation(ANIM_SLIP_END, false, FRAME_RESTART, FX32(1), 0);
                    mainStateStep = POUND_GET_UP;
                    break;
                }
            } else if (!(collisionFlag & TOUCHES_GROUND)) {
                beginGroundPoundFall();
                velocity.y = 0;
            }
            setGroundPoundLandAnimation();
            if (collisionFlag & TOUCHES_GROUND) {
                if (collisionFlag & TOUCHES_TIGHTROPE) {
                    if (isBodyAnimationCompleted()) {
                        setAnimation(ANIM_SLIP_END, false, FRAME_RESTART, FX32(1), 0);
                        mainStateStep = POUND_GET_UP;
                        break;
                    }
                } else if (collisionMgr.canSlide()) {
                    actionFlag &= ~ACTION_GROUND_POUNDING;
                    slideFromGroundPound(getSlideSpeed(collisionMgr.isGroundUphillAbs()) >> 1);
                    return true;
                }
                updateRotation(false);
            }
            break;

        case POUND_MEGA_STAY:
            if (getBodyAnimationFrame() > 17)
                mainStateStep = POUND_GET_UP;
            updateRotation(false);
            break;

        default:
            if (tryCrouchState(true))
                return true;
            if (isBodyAnimationCompleted()) {
                u32 blend = 1;
                switchMainState(&Player::idleState, &blend);
                return true;
            }
            updateRotation(false);
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// Small and Mini Mario don't break what they land on.
void Player::updateGroundPoundPreLand()
{
    if (currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_MINI)
        physicsFlag &= ~PHYSICS_GROUND_POUND_PRE_LAND;
    else if (velocity.y < 0)
        physicsFlag |= PHYSICS_GROUND_POUND_PRE_LAND;
}

bool Player::landGroundPound()
{
    if (currentPowerup == POWERUP_MEGA) {
        mainStateStep = POUND_MEGA_STAY;
        setAnimation(ANIM_MEGA_GROUND_POUND_END, false, FRAME_RESTART, FX32(1), 0);
    } else if (currentPowerup == POWERUP_SHELL) {
        mainStateStep = POUND_STAY;
        setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
        actionFlag |= ACTION_IN_SHELL;
    } else {
        mainStateStep = POUND_STAY;
        setAnimation(ANIM_GROUND_POUND_END, false, FRAME_RESTART, FX32(1), 0);
    }
    actionFlag &= ~ACTION_GROUND_POUNDING;
    targetVelV = FX32(-4);
    velocity.y = targetVelV;
    return false;
}

void Player::setGroundPoundLandAnimation()
{
    if (currentPowerup == POWERUP_MEGA) {
        if (animID != ANIM_MEGA_GROUND_POUND_END)
            setAnimation(ANIM_MEGA_GROUND_POUND_END, false, FRAME_RESTART, FX32(1), 0);
    } else if (currentPowerup == POWERUP_SHELL) {
        if (animID != ANIM_SHELL_IN) {
            setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
            actionFlag |= ACTION_IN_SHELL;
        }
    } else if (animID != ANIM_GROUND_POUND_END) {
        setAnimation(ANIM_GROUND_POUND_END, false, FRAME_RESTART, FX32(1), 0);
    }
}

void Player::beginGroundPoundFall()
{
    mainStateStep = POUND_FALL;
    accelV = jumpCurveAccel->jumpGravity;
    targetVelV = jumpCurveLimit->groundPound;
    velocity.y = targetVelV;
    actionFlag |= ACTION_GROUND_POUNDING;
}

void Player::beginGroundPoundHang()
{
    mainStateStep = POUND_HANG;
    if (currentPowerup == POWERUP_MEGA) {
        setAnimation(ANIM_MEGA_GROUND_POUND, false, FRAME_RESTART, FX32(1), 0);
        poundHangTimer = 0;
    } else if (currentPowerup == POWERUP_SHELL) {
        setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
        actionFlag |= ACTION_IN_SHELL;
        poundHangTimer = 0;
    } else {
        setAnimation(ANIM_GROUND_POUND, false, FRAME_RESTART, FX32(1), 0);
        poundHangTimer = 5;
    }
    velocity.y = 0;
}

void Player::beginGroundPoundRoll()
{
    mainStateStep++;
    if (isMega()) {
        setAnimation(ANIM_MEGA_GROUND_POUND_START, false, FRAME_RESTART, FX32(1), 0);
    } else {
        setAnimation(ANIM_GROUND_POUND_START, false, FRAME_RESTART, FX32(1), 0);
        playSFXUnique(SFX_ROLL, &position);
    }
    velocity.y = FX32(1);
}
