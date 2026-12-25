// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SND.hpp"

// The steps of flagpoleTransitState: at the pole, off it, and the cap that is taken off to greet.

inline void Player::updateGoalCap()
{
    u32 frame = getBodyAnimationFrame();
    if (frame > 40 && frame < 105)
        model.flags |= PlayerModel::RENDER_SEPARATE_CAP;
    else
        model.flags &= ~PlayerModel::RENDER_SEPARATE_CAP;
    if (isLocal() && isBodyAnimationPassing(41))
        SND::playSFXUnique(winSFXs[characterID], NULL);
}

bool Player::goalMegaClearCompleted()
{
    return isBodyAnimationCompleted();
}

void Player::goalBeginMegaClear()
{
    setAnimation(ANIM_MEGA_GOAL, false, FRAME_RESTART, FX32(1), 0);
    SND::playSFXUnique(winSFXs[characterID], NULL);
}

// Until the cap is up; there it stays while the points are counted.
bool Player::goalUpdateRemoveCap()
{
    updateGoalCap();
    if (!isBodyAnimationPassing(59))
        return false;
    setBodyAnimationSpeed(0);
    return true;
}

bool Player::goalUpdatePutCap()
{
    updateGoalCap();
    return isBodyAnimationCompleted();
}

void Player::goalBeginRemoveCap()
{
    setAnimation(ANIM_GOAL_PUT_ON_CAP, false, FRAME_RESTART, FX32(1), 0);
    model.flags &= ~PlayerModel::RENDER_SEPARATE_CAP;
}

void Player::goalFaceCamera()
{
    smoothRotationY(0, 10);
}

bool Player::goalJumpLandCompleted()
{
    return isBodyAnimationCompleted();
}

void Player::goalBeginJumpLand()
{
    setAnimation(ANIM_GOAL_JUMP_END, false, FRAME_RESTART, FX32(1), 0);
}

void Player::goalBeginPoleJump()
{
    rotation.y = 0x4000;
    transitStepTimer = 120;
    velocity.y = FX32(4.5);
    accelV = FX32(-0.25);
    targetVelV = FX32(-4);
    velH = FX32(2);
    targetVelH = FX32(2);
    setAnimation(ANIM_GOAL_JUMP, false, FRAME_RESTART, FX32(0.5), 0);
    collisionMgr.forgetLastPosition();
}

bool Player::transitStepCompleted()
{
    return Math::tick(transitStepTimer) == 0;
}

// It waits until the flag is down, too.
bool Player::goalPoleTurn()
{
    if (Math::tick(transitStepTimer) == 0 && actionFlag & ACTION_FLAGPOLE_END && smoothRotationY(-0x4000, 10) == 0) {
        transitStepTimer = 10;
        return true;
    }
    return false;
}

void Player::goalBeginPoleWait()
{
    setAnimation(ANIM_TREE_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
    transitStepTimer = 10;
}

bool Player::goalPoleSlideCompleted()
{
    position.y += velocity.y;
    if (collisionMgr.updatePlayerGroundCollision() & CollisionMgr::GROUND_ANY) {
        velocity.y = 0;
        return true;
    }
    return false;
}

void Player::goalBeginPoleSlide()
{
    setAnimation(ANIM_TREE_POSE, false, FRAME_RESTART, FX32(0.5), 0);
    velocity.y = FX32(-1.5);
    collisionMgr.forgetLastPosition();
}

bool Player::goalPoleGrabCompleted()
{
    return isBodyAnimationCompleted();
}

void Player::goalBeginPoleGrab()
{
    setAnimation(ANIM_TREE_START, false, FRAME_RESTART, FX32(1), 0);
    rotation.x = 0;
    position.x = entrancePosition.x;
    velocity = Vec3(0, 0, 0);
}
