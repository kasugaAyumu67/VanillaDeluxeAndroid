// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/ViewShaker.hpp"
#include "Player/PlayerAnimations.hpp"

bool Player::crouchState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        if ((u32)arg == true) {
            if (isMega())
                setAnimation(ANIM_MEGA_CROUCH, false, FRAME_RESTART, FX32(1), 0);
            else
                setAnimation(ANIM_CROUCH, false, FRAME_CUSTOM, FX32(1), 4);
        } else {
            setAnimation(ANIM_CROUCH, false, FRAME_RESTART, FX32(1), 0);
        }
        rotation.y = getDirectionalRotation(direction);
        playSFXUnique(SFX_CROUCH, &position);
        crouchTimer = 0;
        physicsFlag |= PHYSICS_LOW_HITBOX;
        setMovementState(&Player::crouchMovement);
        break;

    case STEP_END:
        if (unkB54 != 0)
            unkB54 = 0;
        crouchTimer = 0;
        physicsFlag &= ~PHYSICS_LOW_HITBOX;
        break;

    default:
        if (isHoldingActor()) {
            bool drop;
            if (linkedActor->actorType == ACTOR_PLAYER)
                drop = getActionKeysPressed() != 0;
            else
                drop = getCarryKeysHeld() == 0;
            if (drop)
                tryReleaseHeldActor();
        }
        if (currentPowerup == POWERUP_MINI) {
            switchMainState(&Player::idleState, NULL);
            return true;
        }
        if (currentPowerup == POWERUP_SHELL) {
            switchMainState(&Player::shellState, NULL);
            return true;
        }
        if (trySlideOnStairs())
            return true;
        if (collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND)) {
            standUp();
            return true;
        }

        if (collisionFlag & TOUCHES_GROUND) {
            subActionFlag &= ~SUB_ACTION_AIRBORNE;
            scanCrouchedCeiling();
            if (!(lastCollisionFlag & TOUCHES_GROUND)) {
                if (isMega())
                    ViewShaker::start(ViewShaker::MEGA_LAND, viewID, linkedPlayerID);
                if (collisionFlag & TOUCHES_LEDGE) {
                    switchMainState(&Player::ledgeHangState, (void*)true);
                    return true;
                }
            }
            if (collisionFlag & TOUCHES_LEDGE) {
                switchMainState(&Player::ledgeState, NULL);
                return true;
            }
            if (collisionFlag & TOUCHES_TIGHTROPE) {
                standUp();
                return true;
            }
            if (getJumpKeyPressed()) {
                if (trySpinBlockJump() || crouchJump())
                    return true;
            } else {
                if (tryCrouchSlide())
                    return true;
                if (velH != 0 && !(collisionFlag & TOUCHES_WATER)) {
                    if (!(collisionFlag & TOUCHES_SLIPPERY_GROUND))
                        updateSmokeParticles();
                    playSFXContinuous(SFX_SKID, &position);
                }
                if (physicsFlag & PHYSICS_LAKITU_CLOUD) {
                    if (!getCrouchKeyHeld()) {
                        standUp();
                        return true;
                    }
                } else if (updateRotation(false) && !getCrouchKeyHeld()) {
                    standUp();
                    return true;
                }
            }
            physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
        } else {
            waterStandTimer = 0;
            turnToDirection(false);
            if (velocity.y < 0 && !getCrouchKeyHeld()) {
                JumpState fall;
                fall.force = velocity.y;
                fall.triggerSFX = false;
                fall.noConsecutive = true;
                fall.allowZeroForce = false;
                setMiniWaterWalk();
                switchMainState(&Player::jumpState, &fall);
                return true;
            }
        }

        if (mainStateStep == 1 && isBodyAnimationCompleted()) {
            mainStateStep++;
            setAnimation(ANIM_STOOP, false, FRAME_RESTART, FX32(1), 0);
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::tryCrouchSlide()
{
    if (velH <= 0 && environmentFlag & ENVIRONMENT_LEFT_END)
        return false;
    if (getCrouchKeyHeld() && !(collisionFlag & TOUCHES_WATER) && collisionMgr.canSlide()) {
        switchMainState(&Player::slideState, NULL);
        return true;
    }
    return false;
}

bool Player::crouchJump()
{
    if (collisionFlag & TOUCHES_WATER) {
        u32 stroke = 0;
        switchMainState(&Player::swimState, &stroke);
        return true;
    }
    crouchTimer = 0;
    beginJump();
    playJumpSFX();
    collisionFlag &= ~TOUCHES_GROUND;
    subActionFlag |= SUB_ACTION_AIRBORNE;
    applyJumpExternalForce();
    riddenCloudGUID = 0;
    physicsFlag &= ~PHYSICS_IGNORE_HORIZONTAL_KEYS;
    return false;
}

// The animation of going down, backwards.
void Player::standUp()
{
    if (animID != ANIM_CROUCH) {
        setAnimation(ANIM_CROUCH, false, FRAME_RESTART, FX32(1), 0);
        setBodyAnimationFrame(model.getAnimationFrameCount() - 1);
    }
    setBodyAnimationSpeed(FX32(-1));
    u32 blend = 1;
    switchMainState(&Player::idleState, &blend);
}

TileType Player::scanCrouchedCeiling() const
{
    fx32 halfWidth = FX_Mul(modelScale, FX32(4));
    fx32 height = FX_Mul(modelScale, FX32(8));
    return CollisionMgr::scanTileRow(position.x - halfWidth, position.y + height + FX32(1), halfWidth * 2,
                                     TILE_ANY_CEILING);
}
