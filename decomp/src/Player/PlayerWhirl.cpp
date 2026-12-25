// ov010
#include "Player/Player.hpp"

// Something that spins has the player: a whirl from a block, or a tornado. It writes to spinState how the player stands,
// and clears spinState.enable at the end.

#define TORNADO_JUMP_VELOCITY FX32(5.5)

bool Player::bounceWhirlState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        velH = 0;
        targetVelH = 0;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        physicsFlag |= PHYSICS_NO_SWIM_START;
        cameraMode = CAMERA_SPIN_X;
        constrainedMovement = CONSTRAINED_TORNADO;
        break;

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        spinState.spinning = false;
        cameraMode = CAMERA_CATCHES_UP;
        constrainedMovement = CONSTRAINED_NONE;
        break;

    default:
        if (spinState.enable)
            rotation.y = spinState.rotationTimer;
        else
            switchMainState(prevMainState, NULL);
        break;
    }
    return true;
}

bool Player::tornadoWhirlState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        accelV = 0;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        physicsFlag |= PHYSICS_TORNADO;
        cameraMode = CAMERA_SPIN_X;
        constrainedMovement = CONSTRAINED_TORNADO;
        break;

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        physicsFlag &= ~PHYSICS_TORNADO;
        spinState.spinning = false;
        cameraMode = CAMERA_CATCHES_UP;
        constrainedMovement = CONSTRAINED_NONE;
        break;

    default:
        if (!spinState.enable) {
            SpinJumpState jump(TORNADO_JUMP_VELOCITY, 0x1000, false);
            switchMainState(&Player::spinJumpState, &jump);
            jumpLockHorizontalTimer = 30;
            playSFXUnique(SFX_JUMP_OUT, &position);
            fx32 limit = constants->dashThreshold;
            fx32 speed = spinState.exitVelocity;
            if (speed < -limit)
                speed = -limit;
            else if (speed > limit)
                speed = limit;
            velH = speed;
        } else {
            rotation.y = spinState.rotationTimer;
        }
        break;
    }
    return true;
}
