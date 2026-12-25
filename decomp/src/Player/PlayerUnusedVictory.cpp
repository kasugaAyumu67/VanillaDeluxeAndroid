// ov010
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"

// A transition that nothing starts: the player walks to victoryState.target, turns and jumps into the background to it.

bool Player::unusedVictoryUpdateJump()
{
    Vec3 target = victoryState.target;
    bool landed = false;
    position.y += velocity.y;
    position.z += velocity.z;
    if (velocity.y < 0 && position.y <= target.y) {
        position.y = target.y;
        landed = true;
    }
    updateTallJumpGravity();
    updateVerticalVelocityClamped();
    return landed;
}

void Player::unusedVictoryBeginJump()
{
    Vec3 target = victoryState.target;
    setAnimation(ANIM_JUMP, false, FRAME_RESTART, FX32(0.5), 0);
    velocity.z = FX32(-7);
    velocity.y = FX32(3.5);
    targetVelV = FX32(-4);
    updateTallJumpGravity();
}

void Player::unusedVictoryBeginTurn()
{
    if (position.z > victoryState.target.z)
        transitRotation = -0x8000;
    else
        transitRotation = 0;
}

bool Player::unusedVictoryWalk()
{
    bool there = false;
    if (turnToDirection(false)) {
        Vec3 target = victoryState.target;
        fx32 way = target.x - position.x;
        way = MATH_ABS(way);
        if (way == 0) {
            velH = 0;
            targetVelH = 0;
            there = true;
        } else if (way < FX32(32)) {
            targetVelH = FX32(0.5);
        }
        updateHorizontalVelocityClamped();
        velocity.x = velH;
        position.x += velocity.x;
        if (velH < 0) {
            if (position.x < target.x)
                position.x = target.x;
        } else {
            if (position.x > target.x)
                position.x = target.x;
        }
        updateCommonAnimations(false, true);
    }
    return there;
}

void Player::beginUnusedVictoryTransition()
{
    direction = position.x > victoryState.target.x ? LEFT : RIGHT;
    velocity = Vec3(0, 0, 0);
    targetVelH = constants->dashThreshold * unitDirection[direction];
    accelH = accelerations.walk;
    accelV = 0;
    targetVelV = FX32(-4);
}

bool Player::unusedVictoryTransitState(void* arg)
{
    enum { WALKS = 1, TURNS };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginUnusedVictoryTransition();
        beginTransition();
        freezeStage();
        break;

    case STEP_END:
        break;

    default:
        switch (transitionStateStep) {
        case WALKS:
            if (unusedVictoryWalk()) {
                transitionStateStep++;
                unusedVictoryBeginTurn();
            }
            break;
        case TURNS:
            if (transitTurn()) {
                transitionStateStep++;
                unusedVictoryBeginJump();
            }
            break;
        default:
            unusedVictoryUpdateJump();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}
