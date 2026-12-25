// ov013
#include "Actors/Bowser.hpp"
#include "Game/Game.hpp"
#include "Net/Net.hpp"

// How Bowser moves in the fight: walking to and fro, jumping, and running back when the player got past it.

#define RUN_SPEED FX32(1.03125)
#define RUN_ACCEL FX32(0.01611328125)
#define RUN_SLOWDOWN FX32(0.016845703125)
#define LANDING_HEIGHT FX32(16)             // from there on the landing's animation runs
#define LANDING_END_FRAME FX32(19.5)
#define WALK_TURN_FRAME FX32(41.5)          // the frames of the walk in which it can turn around
#define WALK_BACK_TURN_FRAME FX32(2)

const s16 Bowser::turnSpeeds[2] = { 0x444, -0x444 };
const u32 Bowser::jumpHoldFrames[KIND_COUNT] = { FX32(49.5), FX32(32), FX32(49.5) };
const u32 Bowser::jumpLeaveFrames[KIND_COUNT] = { FX32(35), FX32(16), FX32(35) };
const fx32 Bowser::jumpVelocities[KIND_COUNT] = { FX32(6.25), FX32(6.25), FX32(7.25) };

inline void Bowser::speedUp()
{
    velocity.x += RUN_ACCEL;
    if (velocity.x > RUN_SPEED)
        velocity.x = RUN_SPEED;
}

inline void Bowser::setStandingBoxes()
{
    (this->*setBody)();
    bodyCollider.link();
    (this->*setHead)();
    headCollider.link();
}

bool Bowser::dashEndState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = true;
        startDashEnd();
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        updateVerticalVelocity();
        applyMovement();
        stopAtTiles();
        if (position.x > arenaRight - FX32(18))
            velocity.x = 0;
        raiseHeadAfterDash();
        if (velocity.x > 0) {
            velocity.x -= RUN_SLOWDOWN;
        } else {
            velocity.x = 0;
            if (model.finished())
                switchState(&Bowser::turnLeftState);
        }
    }
    return true;
}

// It runs until the player is behind it.
bool Bowser::dashState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = true;
        startDash();
        stateTimer = 16;
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        (this->*makeDashSteps)();
        if (position.x > arenaRight - FX32(18)) {
            velocity.x = 0;
        } else {
            speedUp();
            updateVerticalVelocity();
        }
        if (stateTimer != 0) {
            stateTimer--;
            if (stateTimer == 0) {
                (this->*setDashingBody)();
                bodyCollider.link();
            }
        }
        applyMovement();
        stopAtTiles();
        lookAtPlayer();
        if (direction != getHorizontalDirectionToPlayer(position))
            switchState(&Bowser::dashEndState);
    }
    return true;
}

bool Bowser::turnRightState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = true;
        startDashStart();
        direction = RIGHT;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        speedUp();
        applyMovement();
        stopAtTiles();
        (this->*setTurningBody)();
        bodyCollider.link();
        if (position.x > arenaRight - FX32(32))
            velocity.x = 0;
        rotation.y += turnSpeeds[RIGHT];
        raiseHeadToHighPlayer();
        if (rotation.y >= facingAngles[RIGHT]) {
            rotation.y = facingAngles[RIGHT];
            setStandingBoxes();
            if (model.finished())
                switchState(&Bowser::dashState);
        }
    }
    return true;
}

bool Bowser::turnLeftState(bool switching)
{
    if (updateStep == 0) {
        velocity.x = 0;
        turnsHead = true;
        startTurn();
        direction = LEFT;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        updateVerticalVelocity();
        applyMovement();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        (this->*setTurningBody)();
        bodyCollider.link();
        rotation.y += turnSpeeds[direction];
        levelHeadTurning();
        if (rotation.y >= facingAngles[RIGHT]) {
            rotation.y = facingAngles[RIGHT];
            setStandingBoxes();
            switchState(&Bowser::turnRightState);
        } else if (rotation.y <= facingAngles[LEFT]) {
            rotation.y = facingAngles[LEFT];
            setStandingBoxes();
            walkSide = 0;
            stateArg = 0;
            switchState(&Bowser::walkState);
        }
    }
    return true;
}

// To and fro, unless it is at the arena's end.
s32 Bowser::chooseWalkSide()
{
    if (nextWalkSide > 0) {
        walkSide = nextWalkSide;
        nextWalkSide = -1;
        return walkSide;
    }
    s32 side;
    if (stateArg & ARG_RIGHT) {
        fx32 end = arenaRight;
        side = getBackX() < end;
    } else {
        fx32 end = arenaLeft;
        side = getFrontX() <= end;
    }
    nextWalkSide = side;
    walkSide = side;
    return side;
}

bool Bowser::mustTurn()
{
    turnTimer--;
    return turnTimer == 0 && getHorizontalDirectionToPlayer(position) == RIGHT;
}

void Bowser::beginJump()
{
    static const fx32 speeds[2] = { FX32(-0.5), FX32(0.5) };
    fx32 velocityY = jumpVelocities[kind];
    turnsHead = true;
    turnTimer = 0;
    velocity.x = speeds[chooseWalkSide()];
    velocity.y = velocityY;
    velocity.z = 0;
    startJump();
}

bool Bowser::landState(bool switching)
{
    if (updateStep == 0) {
        turnTimer = 0;
        startLanding();
        landed = false;
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        lookAtPlayer();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING) {
            stop();
            if (!landed) {
                (this->*land)();
                landed = true;
            }
            if (turnToPlayer())
                return true;
            if (model.frameController.currentFrame >= LANDING_END_FRAME)
                switchToWalk();
        } else {
            if (getBackX() >= arenaRight + FX32(8))
                velocity.x = 0;
        }
    }
    return true;
}

bool Bowser::jumpState(bool switching)
{
    if (updateStep == 0) {
        beginJump();
        updateStep++;
    } else if (updateStep != -1) {
        if ((u32)model.frameController.currentFrame < jumpHoldFrames[kind])
            updateAnimation();
        lookAtPlayer();
        if ((u32)model.frameController.currentFrame >= jumpLeaveFrames[kind]) {
            updateVerticalVelocity();
            applyMovement();
            Vec3 place = position;
            Vec3 ground;
            bool found = CollisionMgr::raycastSolidTileDown(place, ground);
            if (velocity.y < 0 && found && position.y - ground.y <= LANDING_HEIGHT) {
                switchState(&Bowser::landState);
                return true;
            }
            if (getBackX() >= arenaRight + FX32(8))
                velocity.x = 0;
        } else {
            turnToPlayer();
        }
    }
    return true;
}

s32 Bowser::checkGiantArenaEnd()
{
    if (velocity.x < 0) {
        if (getFrontX() <= arenaLeft && model.frameController.currentFrame == WALK_TURN_FRAME)
            return AT_END;
    } else if (velocity.x > 0) {
        if (getBackX() >= arenaRight - FX32(16) && model.frameController.currentFrame == WALK_BACK_TURN_FRAME)
            return AT_END;
    }
    return NOT_AT_END;
}

s32 Bowser::checkDryArenaEnd()
{
    if (velocity.x < 0) {
        if (getFrontX() <= arenaLeft)
            return AT_END;
    } else if (velocity.x > 0) {
        if (getBackX() >= arenaRight - FX32(2))
            return AT_END_THROWS;
    }
    return NOT_AT_END;
}

s32 Bowser::checkNormalArenaEnd()
{
    if (velocity.x < 0) {
        if (getFrontX() <= arenaLeft && model.frameController.currentFrame == WALK_TURN_FRAME)
            return AT_END;
    } else if (velocity.x > 0) {
        if (getBackX() >= arenaRight - FX32(8) && model.frameController.currentFrame == WALK_BACK_TURN_FRAME)
            return AT_END;
    }
    return NOT_AT_END;
}

s32 Bowser::checkEnd()
{
    return (this->*checkArenaEnd)();
}

// It always looks to the left, so it walks backwards to the right.
void Bowser::beginWalk()
{
    static const fx32 speeds[KIND_COUNT] = { FX32(0.34375), FX32(0.515625), FX32(0.34375) };
    fx32 speed = speeds[kind];
    turnTimer = 0;
    turnsHead = true;
    if (chooseWalkSide() == 0) {
        velocity.x = -speed;
        velocity.y = 0;
        velocity.z = 0;
        startWalk();
    } else {
        velocity.x = speed;
        velocity.y = 0;
        velocity.z = 0;
        startWalkBackwards();
    }
}

bool Bowser::walkState(bool switching)
{
    if (updateStep == 0) {
        beginWalk();
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        if ((this->*checkJuniorBeaten)())
            return true;
        (this->*countActionTimers)();
        if ((this->*chooseAction)(true))
            return true;
        updateVerticalVelocity();
        applyMovement();
        stopAtTiles();
        (this->*makeSteps)();
        if (turnToPlayer())
            return true;
        lookAtPlayer();
        s32 end = checkEnd();
        if (end == AT_END) {
            switchState(&Bowser::idleState);
        } else if (end == AT_END_THROWS) {
            nextWalkSide = -1;
            walkSide = 0;
            resetThrowTimer();
            switchState(&Bowser::throwState);
        }
    }
    return true;
}
