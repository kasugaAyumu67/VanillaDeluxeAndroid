// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

// In cannons, and out of them again. Then what holds it from above, and pushing.

#define PIPE_CANNON_VELOCITY FX32(4)
#define PIPE_CANNON_ANGLE 0x2000            // 45 degrees
#define PIPE_CANNON_STRAIGHT_FRAMES 60
#define CANNON_SAFE_FRAMES 16

enum ShootStep { SHOOT_FLIES = 1, SHOOT_SLIPS, SHOOT_GETS_UP };

const u32 Player::cannonSFXs[2] = { SFX_CANNON_SHOT_MARIO, SFX_CANNON_SHOT_LUIGI };

bool Player::leavePipeCannonState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, 0, 0);
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_FIX_DIRECTION;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        subActionFlag |= SUB_ACTION_USING_PIPE_CANNON;
        subActionFlag |= SUB_ACTION_KEEP_LAYER;
        hitsTiles = false;
        constrainedMovement = CONSTRAINED_CANNON;
        cameraMode = CAMERA_SPIN;
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        accelV = 0;
        position.z = entrancePosition.z;
        playSFXUnique(SFX_CHANGE_SMALL, &position);
        setMovementState(NULL);
        break;
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        subActionFlag &= ~SUB_ACTION_IN_PIPE_CANNON;
        subActionFlag &= ~SUB_ACTION_USING_PIPE_CANNON;
        subActionFlag &= ~SUB_ACTION_KEEP_LAYER;
        hitsTiles = true;
        constrainedMovement = CONSTRAINED_NONE;
        cameraMode = CAMERA_CATCHES_UP;
        break;
    default:
        if (transitAdjustPipePositionY(FX32(0.5), 0)) {
            beginIdle(false);
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// First to its middle, then down into it. PipeCannon shoots it.
bool Player::enterPipeCannonState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, 0, 0);
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                       | SUB_ACTION_USING_PIPE_CANNON | SUB_ACTION_KEEP_LAYER;
        hitsTiles = false;
        constrainedMovement = CONSTRAINED_CANNON;
        cameraMode = CAMERA_SPIN;
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        accelV = 0;
        position.z = entrancePosition.z;
        playSFXUnique(SFX_CHANGE_SMALL, &position);
        setMovementState(NULL);
        break;
    case STEP_END:
        subActionFlag &= ~(SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                         | SUB_ACTION_USING_PIPE_CANNON | SUB_ACTION_KEEP_LAYER | SUB_ACTION_IN_PIPE_CANNON);
        hitsTiles = true;
        constrainedMovement = CONSTRAINED_NONE;
        break;
    default:
        if (mainStateStep == 1) {
            if (transitAdjustPipePositionX(FX32(0.5)))
                mainStateStep++;
        } else {
            if (transitAdjustPipePositionY(FX32(0.5), FX32(-32)))
                subActionFlag |= SUB_ACTION_IN_PIPE_CANNON;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::shootCannonState(void* arg)
{
    const ShootCannonArg* shot = (const ShootCannonArg*)arg;
    switch (mainStateStep) {
    case STEP_BEGIN: {
        mainStateStep++;
        setAnimation(ANIM_SHOOT, false, FRAME_RESTART, FX32(0.5), 0);
        hitsTiles = false;
        unhurtableTimer = CANNON_SAFE_FRAMES;
        noItemTimer = CANNON_SAFE_FRAMES;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                       | SUB_ACTION_KEEP_LAYER | SUB_ACTION_NO_PIT_DEATH | SUB_ACTION_SILENT_LANDING;
        physicsFlag |= PHYSICS_LOW_HITBOX | PHYSICS_HANG_LEDGE;
        cameraMode = CAMERA_CATCHES_UP;
        Stage::cameraOffsetSpecial[linkedPlayerID] = true;
        cannonUpward = false;
        fx32 velocityX;
        fx32 velocityY;
        if (shot != NULL) {
            velocityX = FX_Mul(shot->velocity, FX_Cos(shot->angle));
            velocityY = FX_Mul(shot->velocity, FX_Sin(shot->angle));
            if (shot->direction < 0)
                velocityX = -velocityX;
            cannonStraight = shot->straight;
            if (shot->angle == 0x4000)
                cannonUpward = true;
            straightTimer = cannonStraight ? shot->straightFrames : 0;
        } else {
            velocityX = FX_Mul(PIPE_CANNON_VELOCITY, FX_Cos(PIPE_CANNON_ANGLE));
            velocityY = FX_Mul(PIPE_CANNON_VELOCITY, FX_Sin(PIPE_CANNON_ANGLE));
            cannonStraight = true;
            straightTimer = PIPE_CANNON_STRAIGHT_FRAMES;
        }
        velH = velocityX;
        targetVelH = velocityX;
        velocity.y = velocityY;
        accelV = 0;
        cannonWallTimer = 4;
        cannonLayerTimer = 8;
        direction = rotation.y < 0 ? LEFT : RIGHT;
        if (cannonUpward)
            rotation.y = 0;
        else
            rotation.y = getDirectionalRotation(direction);
        setMovementState(NULL);
        break;
    }
    case STEP_END:
        hitsTiles = true;
        subActionFlag &= ~(SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                         | SUB_ACTION_KEEP_LAYER | SUB_ACTION_NO_PIT_DEATH | SUB_ACTION_SILENT_LANDING);
        physicsFlag &= ~(PHYSICS_LOW_HITBOX | PHYSICS_HANG_LEDGE);
        Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        if (Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_CANNON] != 0)
            Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_CANNON]--;
        rotation.x = 0;
        break;
    default:
        if (velocity.y > 0) {
            Vec3 smoke = position;
            cannonSmokeEmitter = Particle::Handler::runEmitter(cannonSmokeEmitter, 0x9A, smoke, NULL, NULL, NULL, NULL);
        } else {
            subActionFlag &= ~SUB_ACTION_NO_PIT_DEATH;
        }
        if (activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)
                && Game::getPlayer(linkedPlayerID ^ 1)->isStarman()) {
            u32 blend = false;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        if (cannonUpward && velocity.y <= 0) {
            if (collisionFlag & TOUCHES_CEILING)
                stopSFX(cannonSFXs[characterID]);
            switchMainState(&Player::jumpState, NULL);
            break;
        }
        if (Math::tick(cannonLayerTimer) == 0) {
            hitsTiles = true;
            subActionFlag &= ~SUB_ACTION_KEEP_LAYER;
        }
        Math::tick(cannonWallTimer);

        switch (mainStateStep) {
        case SHOOT_FLIES:
            if (collisionFlag & TOUCHES_GROUND) {
                mainStateStep++;
                setAnimation(ANIM_SLIP_BACK, false, FRAME_RESTART, FX32(0.5), 0);
            }
            break;
        case SHOOT_SLIPS:
            if (collisionFlag & TOUCHES_GROUND && MATH_ABS(velH) < FX32(1) && tryJumpState())
                return true;
            if (velH == 0) {
                mainStateStep++;
                setAnimation(ANIM_LOST, false, FRAME_RESTART, FX32(2), 0);
            } else {
                updateSmokeParticles();
                playSFXContinuous(SFX_SKID, &position);
            }
            break;
        default:
            if (isBodyAnimationCompleted()) {
                u32 blend = false;
                switchMainState(&Player::idleState, &blend);
                return true;
            }
            break;
        }

        if (collisionFlag & TOUCHES_GROUND) {
            targetVelH = 0;
            rotation.x = 0;
            Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        } else {
            rotation.x = Math::atan2(velocity.y, MATH_ABS(velH));
            if (cannonWallTimer == 0 && collisionFlag & TOUCHES_PUSH_WALL) {
                switchMainState(&Player::jumpState, NULL);
                break;
            }
        }
        if (cannonStraight && Math::tick(straightTimer) != 0)
            accelV = 0;
        else
            accelV = jumpCurveAccel->jumpPeak;
        updateAnimation();
        break;
    }
    return true;
}

// waitInCannon keeps it at the barrel.
bool Player::waitCannonState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_SHOOT, false, FRAME_RESTART, FX32(0.5), 0);
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_FIX_DIRECTION;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        subActionFlag |= SUB_ACTION_USING_PIPE_CANNON;
        subActionFlag |= SUB_ACTION_KEEP_LAYER;
        subActionFlag |= SUB_ACTION_INVISIBLE;
        visibleFlag = false;
        hitsTiles = false;
        constrainedMovement = CONSTRAINED_CANNON;
        cameraMode = CAMERA_SPIN;
        velH = 0;
        velocity.y = 0;
        accelV = 0;
        setMovementState(NULL);
        break;
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        subActionFlag &= ~SUB_ACTION_USING_PIPE_CANNON;
        subActionFlag &= ~SUB_ACTION_KEEP_LAYER;
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        hitsTiles = true;
        constrainedMovement = CONSTRAINED_NONE;
        break;
    default:
        updateAnimation();
        break;
    }
    return true;
}

bool Player::hangState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_MONKEY_START, false, FRAME_RESTART, FX32(0.5), 0);
        physicsFlag |= PHYSICS_HELD;
        break;
    case STEP_END:
        physicsFlag &= ~PHYSICS_HELD;
        break;
    default:
        if (mainStateStep == 1 && isBodyAnimationCompleted()) {
            mainStateStep++;
            setAnimation(ANIM_MONKEY_WAIT_RIGHT, false, FRAME_RESTART, FX32(0.5), 0);
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::hangMiniState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
        physicsFlag |= PHYSICS_HELD;
        break;
    case STEP_END:
        physicsFlag &= ~PHYSICS_HELD;
        break;
    default:
        updateAnimation();
        break;
    }
    return true;
}

bool Player::pushState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_PUSH, true, FRAME_RESTART, FX32(0.5), 0);
        rotation.y = getDirectionalRotation(direction);
        constrainedMovement = CONSTRAINED_PUSHING;
        break;
    case STEP_END:
        constrainedMovement = CONSTRAINED_NONE;
        break;
    default:
        if (tryKeyJump()) {
            pushTimer = 0;
            break;
        }
        if (pushTimer == 0 || !(keysHeld & horizontalKeysMask[direction])) {
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        fx32 speed = FX_Mul(MATH_ABS(velH), FX32(1));
        if (speed < FX32(0.5))
            speed = FX32(0.5);
        setAnimation(ANIM_PUSH, false, FRAME_CONTINUE, speed, 0);
        updateAnimation();
        break;
    }
    return true;
}
