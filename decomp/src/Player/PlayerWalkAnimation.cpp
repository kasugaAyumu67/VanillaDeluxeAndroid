// ov010
#include "Player/Player.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// The animations and sounds of standing and walking, with a speed to match.

// A key is held, and no wall is in the way: the feet move, even if it can't get off the spot.
inline bool Player::isWalkKeyHeld() const
{
    return (getRightKeyHeld() && !(collisionFlag & TOUCHES_WALL_RIGHT))
        || (getLeftKeyHeld() && !(collisionFlag & TOUCHES_WALL_LEFT));
}

inline bool Player::isAgainstConveyor() const
{
    return (environmentFlag & ENVIRONMENT_CONVEYOR_LEFT && velH > 0)
        || (environmentFlag & ENVIRONMENT_CONVEYOR_RIGHT && velH < 0);
}

inline void Player::playWalkAnimation(u32 id, bool doBlend, fx32 speed)
{
    if (animID != id)
        setAnimation(id, doBlend, FRAME_RESTART, speed, 0);
    else
        setBodyAnimationSpeed(speed);
}

void Player::transitBeginIdlePose(bool doBlend)
{
    switch (animID) {
    case ANIM_WAIT:
    case ANIM_CROUCH:
    case ANIM_ROPE_WAIT:
    case ANIM_SWIM_STANDING:
    case ANIM_ROPE_WAIT_2:
    case ANIM_MEGA_WAIT:
        break;

    case ANIM_WALK:
    case ANIM_RUN:
    case ANIM_CARRY_WALK:
    case ANIM_ROPE_WALK:
    case ANIM_SWIM_WALK:
        if (!isHorizontalKeyHeld())
            setBodyAnimationFrame(0);
        break;

    default:
        setBodyAnimationFrame(0);
        break;
    }
    updateCommonAnimations(doBlend, true);
}

inline fx32 Player::getWalkAnimationSpeed(fx32 speed) const
{
    if (higherJumpFlag == 1)
        return Math::atMost(FX_Mul(speed, FX32(0.5)), FX32(1));
    if (collisionFlag & TOUCHES_WATER) {
        if (targetVelH != 0 && isTurning())
            return Math::atMost(Math::atLeast(speed + FX32(0.4375), FX32(1)), FX32(2));
        return FX32(1);
    }
    if (isAgainstConveyor())
        return Math::atMost(Math::atLeast(FX_Mul(speed, FX32(2.5)), FX32(2)), FX32(5));
    if (speed <= constants->walkMaxVelocity)
        return Math::atLeast(FX_Mul(speed, FX32(2.5)), FX32(2));
    return Math::atLeast(FX_Mul(speed, FX32(1.5)), FX32(0.5));
}

// doBlend: into the animation, if it is another; idle: standing still counts as standing, not as slow walking.
void Player::updateCommonAnimations(bool doBlend, bool idle)
{
    if (animID == ANIM_CROUCH && !isBodyAnimationCompleted())
        return;

    fx32 speed = MATH_ABS(velH);
    if (currentPowerup == POWERUP_MEGA) {
        fx32 animSpeed;
        if (collisionFlag & TOUCHES_WATER)
            animSpeed = Math::atMost(Math::atLeast(speed, FX32(0.25)), FX32(0.5));
        else
            animSpeed = getMegaWalkAnimationSpeed(speed);
        if (speed == 0) {
            switchMegaAnimation(doBlend, animSpeed);
        } else if (collisionFlag & TOUCHES_SLIPPERY_GROUND && !isHorizontalKeyHeld()) {
            switchMegaAnimation(doBlend, animSpeed);
            physicsFlag |= PHYSICS_SLIPPING;
        } else if (animID != ANIM_MEGA_WALK) {
            switchMegaWalkAnimation(animSpeed);
        } else {
            setBodyAnimationSpeed(animSpeed);
        }

        if (isStepping()) {
            if (collisionFlag & TOUCHES_LIQUID && !(collisionFlag & TOUCHES_WATER))
                playSFXUnique(SFX_LAND_WATER, &position);
            else
                playSFXUnique(SFX_STEP_MEGA, &position);
        }
    } else {
        fx32 animSpeed = getWalkAnimationSpeed(speed);
        if (collisionMgr.isGroundSteep() && collisionMgr.isGroundUphill(direction)
            && !((velH ^ unitDirection[direction]) & 0x80000000))
            animSpeed = Math::atMost(animSpeed << 1, FX32(4));
        if (collisionFlag & TOUCHES_SLIPPERY_GROUND && speed < constants->dashThreshold)
            animSpeed = Math::atMost(animSpeed << 3, FX32(4));

        if (idle && speed == 0) {
            beginIdleAnimation(doBlend, animSpeed);
        } else if (collisionFlag & TOUCHES_SLIPPERY_GROUND && !isHorizontalKeyHeld()) {
            beginIdleAnimation(doBlend, animSpeed);
            physicsFlag |= PHYSICS_SLIPPING;
        } else if (subActionFlag & SUB_ACTION_CARRYING) {
            holdingItemFlag = true;
            playWalkAnimation(ANIM_CARRY_WALK, false, animSpeed);
        } else if (collisionFlag & TOUCHES_TIGHTROPE) {
            playWalkAnimation(ANIM_ROPE_WALK, false, animSpeed);
        } else if (higherJumpFlag == 1) {
            playWalkAnimation(ANIM_ZERO_G_WALK, false, animSpeed);
        } else if (collisionFlag & TOUCHES_WATER) {
            playWalkAnimation(ANIM_SWIM_WALK, true, animSpeed);
        } else if (isAgainstConveyor() || speed <= constants->walkMaxVelocity) {
            playWalkAnimation(ANIM_RUN, doBlend, animSpeed);
        } else if (speed < constants->dashMaxVelocity) {
            playWalkAnimation(ANIM_DASH, doBlend, animSpeed);
        } else {
            playWalkAnimation(ANIM_DASH_2, doBlend, animSpeed);
        }

        if (isStepping()) {
            if (collisionFlag & TOUCHES_LIQUID && !(collisionFlag & TOUCHES_WATER))
                playSFXUnique(SFX_STEP_WATER, &position);
            else if (environmentFlag & ENVIRONMENT_SNOW)
                playSFXUnique(SFX_STEP_SNOW, &position);
            else if (environmentFlag & ENVIRONMENT_SAND || lastCollisionFlag & TOUCHES_QUICKSAND_TOP)
                playSFXUnique(SFX_STEP_SAND, &position);
            else
                playSFXUnique(SFX_STEP_FENCE, &position);
            if (collisionFlag & TOUCHES_SLIPPERY_GROUND && isTurning() && isStepping())
                playSFXUnique(SFX_ICE_SLIP, &position);
        }
    }
    if (speed > constants->walkMaxVelocity)
        subActionFlag |= SUB_ACTION_RUNNING;
}

void Player::beginIdleAnimation(bool doBlend, fx32 speed)
{
    if (isWalkKeyHeld()) {
        if (subActionFlag & SUB_ACTION_CARRYING) {
            holdingItemFlag = true;
            if (animID != ANIM_CARRY_WALK)
                setAnimation(ANIM_CARRY_WALK, false, FRAME_CONTINUE, speed >> 1, 0);
            else
                setBodyAnimationSpeed(speed >> 1);
        } else if (collisionFlag & TOUCHES_TIGHTROPE) {
            playWalkAnimation(ANIM_ROPE_WALK, false, speed);
        } else if (collisionFlag & TOUCHES_SLIPPERY_GROUND) {
            playWalkAnimation(ANIM_RUN, doBlend, speed);
        } else if (collisionFlag & TOUCHES_WATER) {
            playWalkAnimation(ANIM_SWIM_WALK, true, speed);
        } else {
            playWalkAnimation(ANIM_RUN, doBlend, speed);
        }
        return;
    }

    if (subActionFlag & SUB_ACTION_CARRYING) {
        if (actionFlag & ACTION_LOCK_CARRIED_ACTOR)
            holdingItemFlag = true;
        setAnimation(ANIM_CARRY_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
    } else if (collisionFlag & TOUCHES_TIGHTROPE) {
        // After a while it loses its balance.
        if (standingTimer < 100) {
            if (animID == ANIM_ROPE_WAIT)
                doBlend = true;
            if (animID != ANIM_ROPE_WAIT_2) {
                playSFXUnique(unbalancedRopeSFXs[characterID], &position);
                setAnimation(ANIM_ROPE_WAIT_2, doBlend, FRAME_RESTART, FX32(1), 0);
            }
        } else if (animID != ANIM_ROPE_WAIT) {
            setAnimation(ANIM_ROPE_WAIT, doBlend, FRAME_RESTART, FX32(1), 0);
        }
    } else if (collisionFlag & TOUCHES_WATER) {
        setAnimation(ANIM_SWIM_STANDING, true, FRAME_RESTART, FX32(1), 0);
    } else {
        setAnimation(ANIM_WAIT, doBlend, FRAME_RESTART, FX32(1), 0);
    }
}

void Player::switchMegaAnimation(bool doBlend, fx32 speed)
{
    if (isWalkKeyHeld()) {
        if (animID != ANIM_MEGA_WALK)
            switchMegaWalkAnimation(speed);
        else
            setBodyAnimationSpeed(speed);
    } else {
        setAnimation(ANIM_MEGA_WAIT, doBlend, FRAME_RESTART, FX32(1), 0);
    }
}

void Player::switchMegaWalkAnimation(fx32 speed)
{
    bool doBlend;
    switch (animID) {
    case ANIM_SWIM_WAIT:
    case ANIM_PADDLE_1:
    case ANIM_SWIM:
    case ANIM_PADDLE_2:
    case ANIM_PADDLE_CARRY:
    case ANIM_MEGA_WAIT:
        doBlend = true;
        break;
    default:
        doBlend = false;
        break;
    }
    setAnimation(ANIM_MEGA_WALK, doBlend, FRAME_CONTINUE, speed, 0);
}
