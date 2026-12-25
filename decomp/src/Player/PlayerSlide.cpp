// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

// Sliding down slopes on its back.

#define SLIDE_VELOCITY FX32(4)
#define SLIDE_END_VELOCITY FX32(0.5)
#define SLIDE_JUMP_FRAMES 8

enum SlideStep { SLIDE_SLIDES = 1, SLIDE_GETS_UP };

const FxRect Player::slidingHitboxes[2] = {             // Small Mario's and the others'
    { FX32(2), FX32(3), FX32(5), FX32(3) },
    { FX32(1), FX32(2), FX32(3), FX32(2) }
};

inline bool Player::updateSlide()
{
    if (!isMega() && velH <= 0 && environmentFlag & ENVIRONMENT_LEFT_END) {
        beginSlideEnd();
        return false;
    }
    if (MATH_ABS(velH) < SLIDE_END_VELOCITY && collisionMgr.changeFlags & CollisionMgr::SLOPE_TURNED) {
        beginSlideEnd();
        return false;
    }

    if (collisionFlag & TOUCHES_GROUND) {
        fx32 speed = MATH_ABS(velH);
        u8 volume = 0;
        if (speed > constants->walkMaxVelocity) {
            volume = FX_Mul(speed - constants->walkMaxVelocity, FX32(3)) >> 8;
            if (volume > 0x7F)
                volume = 0x7F;
        }
        playSFXContinuous(SFX_GLIDE, &position, volume);
        if (velH != 0) {
            if (collisionFlag & TOUCHES_SLIPPERY_GROUND)
                updateSlipperySlideParticles();
            else if (currentPowerup == POWERUP_MEGA)
                updateMegaSlideParticles();
            else
                updateSmokeParticles();
        }
        if (collisionMgr.getGroundSteepness() != CollisionMgr::STEEPNESS_FLAT) {
            subActionFlag |= SUB_ACTION_SLIDING;
            slideJumpTimer = SLIDE_JUMP_FRAMES;
            targetVelH = getSlideSpeed(direction);
        } else {
            slideJumpTimer = 0;
            targetVelH = 0;
            if (velH != 0) {
                subActionFlag |= SUB_ACTION_SLIDING;
            } else {
                subActionFlag &= ~SUB_ACTION_SLIDING;
                if (isMega() || !getCrouchKeyHeld())
                    beginSlideEnd();
            }
        }
        return false;
    }

    if (getJumpKeyPressed() || getDirectionalKeysPressed()) {
        switchMainState(&Player::jumpState, NULL);
        return true;
    }
    subActionFlag |= SUB_ACTION_SLIDING;
    if (lastCollisionFlag & TOUCHES_GROUND) {
        // It flies on the way the slope went.
        fx32 speed = velH;
        if (collisionFlag & TOUCHES_BLOCKED_SLOPE) {
            targetVelH = velH;
            velocity.y = CollisionMgr::getSlopeHeight(MATH_ABS(speed), groundSteepness);
            if (positionStep.y < 0)
                velocity.y = -velocity.y;
        } else {
            velH = FX_Mul(speed, FX_Cos(groundAngle));
            targetVelH = velH;
            velocity.y = FX_Mul(MATH_ABS(speed), FX_Sin(groundAngle));
        }
    }
    if (Math::tick(slideJumpTimer) != 0) {
        accelV = 0;
        subActionFlag |= SUB_ACTION_SLIDE_JUMP;
    } else {
        subActionFlag &= ~SUB_ACTION_SLIDE_JUMP;
    }
    return false;
}

bool Player::slideState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        unk7AF++;
        mainStateStep++;
        setAnimation(ANIM_SLIP, false, FRAME_RESTART, FX32(1), 0);
        targetVelH = getSlideSpeed(direction);
        slideJumpTimer = SLIDE_JUMP_FRAMES;
        tryReleaseHeldActor();
        subActionFlag |= SUB_ACTION_SLIDING;
        scoreComboSliding = 0;
        setMovementState(NULL);
        break;
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_SLIDING;
        subActionFlag &= ~SUB_ACTION_SLIDE_JUMP;
        scoreComboSliding = 0;
        slideTimer = 0;
        break;
    default:
        bool turned = turnToDirection(false);
        if (collisionFlag & TOUCHES_WATER) {
            if (collisionFlag & TOUCHES_GROUND)
                switchMainState(&Player::crouchState, (void*)true);
            else
                switchMainState(&Player::swimState, NULL);
            break;
        }
        if (!(collisionFlag & TOUCHES_COLLAPSED_STAIRS)) {
            if (tryJumpState())
                break;
            if (turned && canEndSlide()) {
                endSlide(false);
                break;
            }
        }

        if (mainStateStep == SLIDE_SLIDES) {
            if (updateSlide())
                break;
            const MtxFx43& foot = model.nodeTransforms.rightAnkle;
            unk734.x = foot.m[3][0];
            unk734.y = foot.m[3][1];
            unk734.z = foot.m[3][2];
            const FxRect& hitbox = currentPowerup == POWERUP_SMALL ? slidingHitboxes[0] : slidingHitboxes[1];
            specialCollider.config.rect.x = unitDirection[direction] * FX_Mul(hitbox.x, modelScale);
            specialCollider.config.rect.y = FX_Mul(hitbox.y, modelScale);
            specialCollider.config.rect.halfWidth = FX_Mul(hitbox.halfWidth, modelScale);
            specialCollider.config.rect.halfHeight = FX_Mul(hitbox.halfHeight, modelScale);
            specialCollider.config.attack = ATTACK_SLIDING;
            updateSpecialCollider();
            if (isMega()) {
                CollisionMgr::hitTilesInside(specialCollider,
                    (CollisionMgr::SensorFlags)(CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_QUESTION_BLOCKS
                                              | CollisionMgr::SENSOR_BRICKS | CollisionMgr::SENSOR_BREAK_SOUND),
                    direction, linkedPlayerID, 0);
            }
        } else if (isBodyAnimationCompleted()) {
            endSlide(true);
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::beginSlideEnd()
{
    mainStateStep++;
    velH = 0;
    targetVelH = 0;
    setAnimation(ANIM_SLIP_END, false, FRAME_RESTART, FX32(1), 0);
    playSFXUnique(SFX_GLIDE_END, &position);
}

void Player::endSlide(u32 blend)
{
    if (getLeftKeyHeld() && direction != LEFT && velH > 0) {
        direction = LEFT;
        rotation.y = getDirectionalRotation(RIGHT);
        switchMainState(&Player::turnState, NULL);
        return;
    }
    if (getRightKeyHeld() && direction != RIGHT && velH < 0) {
        direction = RIGHT;
        rotation.y = getDirectionalRotation(LEFT);
        switchMainState(&Player::turnState, NULL);
        return;
    }
    switchMainState(&Player::idleState, &blend);
}

// On a slope only up or uphill, and never on the steepest.
bool Player::canEndSlide() const
{
    if (!(collisionFlag & TOUCHES_GROUND) || slideTimer != 0)
        return false;
    switch (collisionMgr.getGroundSteepness()) {
    case CollisionMgr::STEEPNESS_FLAT:
        return !getDownKeyHeld() && keysHeld & (PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP);
    case CollisionMgr::STEEPNESS_1X2:
        return false;
    default:
        if (collisionMgr.getGroundSteepness() == CollisionMgr::STEEPNESS_1X2 || getDownKeyHeld())
            return false;
        return keysHeld & horizontalInvKeysMask[collisionMgr.isGroundUphillAbs()] || getUpKeyHeld();
    }
}

fx32 Player::getSlideSpeed(u8 direction) const
{
    if (!collisionMgr.isSlopeSteep())
        return 0;
    if (higherJumpFlag == 1)
        return constants->dashMaxVelocityHigherJump * unitDirection[collisionMgr.isGroundUphillAbs()];
    return unitDirection[collisionMgr.isGroundUphillAbs()] * SLIDE_VELOCITY;
}

void Player::playDeathMusic(s32 seqID) const
{
    if (isLocal())
        Game::playTransitionMusic(seqID);
}
