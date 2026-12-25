// ov010
#include "Player/Player.hpp"

// What is going on is kept in pointers to functions that run every frame: the main state is what the player does, the
// movement state says how fast it wants to go, and the meta state looks after its animation.

void Player::updateMetaState()
{
    if (isSet(metaState))
        (this->*metaState)();
}

void Player::setMetaState(MetaFunction function)
{
    if (metaState != function)
        metaState = function;
}

void Player::updateMovementState()
{
    if (isSet(movementState))
        (this->*movementState)();
}

void Player::setMovementState(MoveFunction function)
{
    if (movementState != function)
        movementState = function;
}

bool Player::updateMainState(void* arg)
{
    if (velocity.y < FX32(0.75))
        actionFlag &= ~ACTION_WALL_JUMP;
    lastDirection = direction;
    if (!(actionFlag & ACTION_UNUSED_KEEP_DIRECTION)
        && !(actionFlag & (ACTION_UNUSED_KEEP_DIRECTION_2 | ACTION_IN_SHELL | ACTION_WALL_JUMP))
        && !(subActionFlag & SUB_ACTION_FIX_DIRECTION) && jumpLockHorizontalTimer == 0) {
        if (mainState == &Player::slideState) {
            if (velH * unitDirection[direction] < 0)
                direction ^= 1;
        } else {
            u16 keys = getHorizontalKeysHeld();
            if (keys != 0)
                direction = horizontalKeysDirection[keys];
        }
    }
    if (!isSet(mainState))
        switchMainState(&Player::idleState, NULL);
    return (this->*mainState)(arg);
}

// The old state is called once more, with STEP_END, and the new one with STEP_BEGIN; both get arg.
bool Player::switchMainState(StateFunction function, void* arg)
{
    if (mainState == function)
        return true;
    if (isSet(mainState)) {
        mainStateStep = STEP_END;
        (this->*mainState)(arg);
    }
    setMovementState(&Player::normalMovement);
    constrainedMovement = CONSTRAINED_NONE;
    prevMainState = mainState;
    mainState = function;
    if (isSet(mainState)) {
        mainStateStep = STEP_BEGIN;
        (this->*mainState)(arg);
    }
    return true;
}
