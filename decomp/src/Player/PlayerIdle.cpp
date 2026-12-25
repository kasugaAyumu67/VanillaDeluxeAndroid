// ov010
#include "Player/Player.hpp"
#include "Game/ViewShaker.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// Standing, walking and running.

enum IdleStep { IDLE_STAND = 1, IDLE_WALK, IDLE_UNUSED };

const u32 Player::unbalancedRopeSFXs[2] = { SFX_VOICE_MARIO_UNBALANCED, SFX_VOICE_LUIGI_UNBALANCED };

bool Player::rotatedState(void* arg)
{
    Vec2 offset;
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        hitsTiles = false;
        rotationPivotX = position.x + centerOffset.x;
        rotationPivotY = position.y + centerOffset.y;
        rotationOffsetX = -centerOffset.x;
        rotationOffsetY = -centerOffset.y;
        firstRotationAngle = rotationAngle;
        break;

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        hitsTiles = true;
        break;

    default:
        accelH = 0;
        velH = 0;
        velocity.y = 0;
        offset = rotate(rotationOffsetX, rotationOffsetY, rotationAngle - firstRotationAngle);
        position.x = rotationPivotX + offset.x;
        position.y = rotationPivotY + offset.y;
        if (rotationAngle == 0)
            switchMainState(&Player::idleState, NULL);
        break;
    }
    return true;
}

bool Player::idleState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        if (arg != NULL)
            startIdling(*(u32*)arg);
        else
            startIdling(false);
        physicsFlag |= PHYSICS_NOT_SHOOTING;
        physicsFlag |= PHYSICS_NO_SWIM_START;
        break;

    case STEP_END:
        physicsFlag &= ~PHYSICS_NOT_SHOOTING;
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        if (animID == ANIM_ROPE_WAIT_2)
            stopSFX(unbalancedRopeSFXs[characterID]);
        break;

    default:
        if (tryThrow())
            return true;
        if (tryGroundStates())
            return true;
        switch (mainStateStep) {
        case IDLE_STAND:
            updateStanding();
            break;
        case IDLE_WALK:
            if (updateWalk())
                return true;
            break;
        case IDLE_UNUSED:
            updateUnusedIdle();
            break;
        }
        updateIdleAnimation();
        break;
    }
    return true;
}

void Player::updateIdleAnimation()
{
    updateAnimation();
    getBodyAnimationFrame();
    if (animID == ANIM_ROPE_WALK && (isBodyAnimationPassing(17) || isBodyAnimationPassing(43)))
        playSFXUnique(SFX_WALK_ON_ROPE, &position);
}

void Player::updateUnusedIdle()
{
    if (unusedIdleLock != 1) {
        rotation.y = getDirectionalRotation(direction);
        startIdling(false);
    }
}

bool Player::updateWalk()
{
    setMiniWaterWalk();
    turnToDirection(false);
    updateCommonAnimations(true, false);
    updateWalkParticles();
    if (currentPowerup == POWERUP_MEGA) {
        if (collisionFlag & TOUCHES_GROUND && (isBodyAnimationPassing(5) || isBodyAnimationPassing(25)))
            ViewShaker::start(ViewShaker::MEGA_STEP, viewID, linkedPlayerID);
    } else if (currentPowerup == POWERUP_SHELL) {
        if (MATH_ABS(velH) >= PLAYER_SHELL_VELOCITY) {
            tryReleaseHeldActor();
            switchMainState(&Player::shellState, NULL);
            return true;
        }
    }
    if ((!getHorizontalKeysHeld() || collisionFlag & TOUCHES_PUSH_WALL) && velH == 0) {
        beginStanding();
        transitBeginIdlePose(true);
    }
    return false;
}

void Player::beginWalk()
{
    mainStateStep = IDLE_WALK;
}

void Player::updateStanding()
{
    if (subActionFlag & SUB_ACTION_TURNTABLE && velH == 0)
        subActionFlag |= SUB_ACTION_TURNTABLE_STANDING;
    if (velH != 0) {
        updateCommonAnimations(true, false);
        beginWalk();
        return;
    }
    if (subActionFlag & SUB_ACTION_CARRYING) {
        if (actionFlag & ACTION_LOCK_CARRIED_ACTOR)
            holdingItemFlag = true;
        if (animID != ANIM_CARRY_WAIT)
            setAnimation(ANIM_CARRY_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
    } else {
        transitBeginIdlePose(false);
    }
    updateRotation(false);
    if (Math::tick(standingTimer) == 0)
        ignoreDeformingTimer = 8;
    if (Math::tick(waterStandTimer) == 0)
        physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
}

void Player::beginStanding()
{
    mainStateStep = IDLE_STAND;
    standingTimer = 150;
    waterStandTimer = 8;
    if (animID == ANIM_ROPE_WAIT_2)
        stopSFX(unbalancedRopeSFXs[characterID]);
}

void Player::startIdling(bool doBlend)
{
    if (velH != 0)
        beginWalk();
    else
        beginStanding();
    transitBeginIdlePose(doBlend);
}

bool Player::updateRotation(bool ignorePowerup)
{
    if (velH == 0) {
        if (!(subActionFlag & SUB_ACTION_SPIN_BLOCK))
            return turnToDirection(ignorePowerup);
        rotateWithSpinBlock();
    }
    return true;
}

// It looks to the side that it is turned to when it leaves.
void Player::rotateWithSpinBlock()
{
    position.x = spinBlockPosX;
    rotation.y += spinBlockAngle;
    if (rotation.y > -0x5800 && rotation.y < -0x2800)
        direction = 1;
    else if (rotation.y > 0x2800 && rotation.y < 0x5800)
        direction = 0;
}
