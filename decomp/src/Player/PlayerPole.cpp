// ov010
#include "Player/Player.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

// On poles, on ropes that swing, and hand over hand along ropes over its head.

#define CLIMB_VELOCITY FX32(1)
#define CLIMB_RUN_VELOCITY FX32(1.5)
#define POLE_SLIDE_VELOCITY FX32(-2)
#define POLE_GRAB_FRAMES 5

#define MONKEY_VELOCITY FX32(0.875)
#define MONKEY_RUN_VELOCITY FX32(1.125)

enum PoleStep { POLE_GRAB = 1, POLE_WAIT, POLE_CLIMB, POLE_SLIDE };
enum RopeStep { ROPE_GRAB = 1, ROPE_WAIT, ROPE_CLIMB, ROPE_DESCEND };
enum MonkeyStep { MONKEY_GRAB = 1, MONKEY_WAIT_RIGHT, MONKEY_WAIT_LEFT, MONKEY_RIGHT_TO_LEFT, MONKEY_LEFT_TO_RIGHT };

const u32 Player::grabRopeSFXs[2] = { SFX_VOICE_MARIO_DANGLE, SFX_VOICE_LUIGI_DANGLE };

// From here on the player looks away from the pole: it turns when it lets go.
bool Player::poleState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        rotation.y = getDirectionalRotation(direction);
        direction ^= 1;
        poleX = (position.x & -FX32(16)) + FX32(8);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        velH = 0;
        targetVelH = 0;
        beginPoleGrab();
        subActionFlag |= SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER | SUB_ACTION_SNOW_STUCK;
        constrainedMovement = CONSTRAINED_POLE;
        setMovementState(NULL);
        break;
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        subActionFlag &= ~SUB_ACTION_KEEP_LAYER;
        subActionFlag &= ~SUB_ACTION_SNOW_STUCK;
        poleGrabTimer = POLE_GRAB_FRAMES;
        break;
    default:
        if (collisionFlag & TOUCHES_GROUND) {
            rotation.y = getDirectionalRotation(direction);
            switchMainState(&Player::idleState, NULL);
            break;
        }
        if (!(collisionFlag & TOUCHES_POLE)) {
            rotation.y = getDirectionalRotation(direction);
            switchMainState(&Player::jumpState, NULL);
            break;
        }
        if (getJumpKeyPressed()) {
            JumpState jump;
            rotation.y = getDirectionalRotation(direction);
            jump.force = 0;
            jump.allowZeroForce = false;
            jump.triggerSFX = true;
            jump.noConsecutive = true;
            switchMainState(&Player::jumpState, &jump);
            velH = constants->walkMaxVelocity * unitDirection[direction];
            break;
        }

        position.x = poleX;
        if (velocity.y < 0)
            playSFXContinuous(SFX_POLE_SLIDE, &position);
        if (mainStateStep != POLE_GRAB) {
            turnOnPole();
            if (velocity.y < 0) {
                setAnimation(ANIM_TREE_POSE, true, FRAME_RESTART, FX32(0.5), 0);
            } else if (velocity.y > 0) {
                setAnimation(ANIM_TREE_CLIMB, false, FRAME_RESTART, FX32(1), 0);
                if (getRunKeyHeld())
                    setBodyAnimationSpeed(FX32(1.875));
                else
                    setBodyAnimationSpeed(FX32(1.5));
            } else {
                setAnimation(ANIM_TREE_WAIT, true, FRAME_RESTART, FX32(0.5), 0);
            }
        }
        switch (mainStateStep) {
        case POLE_GRAB:
            updatePoleGrab();
            break;
        case POLE_WAIT:
            updatePoleWait();
            break;
        case POLE_CLIMB:
            updatePoleClimb();
            break;
        case POLE_SLIDE:
            updatePoleSlide();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::turnOnPole()
{
    s16 angle = rotation.y;
    if (direction == LEFT) {
        s16 target = getDirectionalRotation(RIGHT);
        rotation.y -= 0x2000;
        if (angle >= target && rotation.y <= target) {
            rotation.y = target;
            return true;
        }
    } else {
        s16 target = getDirectionalRotation(LEFT);
        rotation.y += 0x2000;
        if (angle <= target && rotation.y >= target) {
            rotation.y = target;
            return true;
        }
    }
    return false;
}

void Player::updatePoleSlide()
{
    if (getUpKeyHeld())
        beginPoleClimb();
    else if (velocity.y == 0)
        beginPoleWait();
}

void Player::beginPoleSlide()
{
    mainStateStep = POLE_SLIDE;
    targetVelV = POLE_SLIDE_VELOCITY;
}

void Player::updatePoleClimb()
{
    if (isBodyAnimationPassing(0))
        playSFXUnique(SFX_POLE_CLIMB, &position);
    if (getRunKeyHeld())
        targetVelV = CLIMB_RUN_VELOCITY;
    else
        targetVelV = CLIMB_VELOCITY;
    if (getDownKeyHeld())
        beginPoleSlide();
    else if (!getUpKeyHeld())
        beginPoleWait();
}

void Player::beginPoleClimb()
{
    mainStateStep = POLE_CLIMB;
    targetVelV = CLIMB_VELOCITY;
}

void Player::updatePoleWait()
{
    if (getDownKeyHeld())
        beginPoleSlide();
    else if (getUpKeyHeld())
        beginPoleClimb();
}

void Player::beginPoleWait()
{
    mainStateStep = POLE_WAIT;
    accelV = jumpCurveAccel->jumpGravity;
    targetVelV = 0;
}

void Player::updatePoleGrab()
{
    if (isBodyAnimationCompleted())
        beginPoleWait();
}

void Player::beginPoleGrab()
{
    mainStateStep = POLE_GRAB;
    accelV = jumpCurveAccel->jumpGravity;
    targetVelV = 0;
    setAnimation(ANIM_TREE_START, false, FRAME_RESTART, FX32(0.5), 0);
}

// pendulum holds the rope and moves the player with it.
bool Player::pendulumState(void* arg)
{
    Pendulum* rope = pendulum.grabbedPendulum;
    ropeFlags = 0;
    ropeSwings = false;
    ropePose = 0;
    if (rope != NULL) {
        ropeFlags = rope->flags;
        ropeSwings = rope->unk25;
        if (direction == LEFT) {
            rotation.x = -pendulum.getAngle();
            ropePose = -rope->unk1E;
        } else {
            rotation.x = pendulum.getAngle();
            ropePose = rope->unk1E;
        }
    }

    switch (mainStateStep) {
    case STEP_BEGIN:
        if (arg != NULL)
            beginRopeWait();
        else
            beginRopeGrab();
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        velocity.y = 0;
        accelV = 0;
        velH = 0;
        targetVelH = 0;
        ropeVelocity = 0;
        ropeHeld = true;
        ropeClimbResult = PendulumController::CLIMBING;
        if (ropeSwings == true) {
            rotation.y = ropeDirectionalRotationY[direction];
            subActionFlag |= SUB_ACTION_FIX_DIRECTION;
        } else {
            direction ^= 1;
        }
        cameraMode = CAMERA_CATCHES_UP_FAST;
        break;
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        if (ropeHeld) {
            pendulum.letGo();
            groundPoundRotateTimer = 0;
        }
        if (ropeSwings != true)
            direction ^= 1;
        rotation.x = 0;
        break;
    default:
        if (ropeClimbResult & PendulumController::LET_GO) {
            switchMainState(&Player::jumpState, NULL);
            break;
        }
        if (mainStateStep != ROPE_GRAB && !ropeSwings)
            turnOnRope();
        if (getJumpKeyPressed()) {
            if (collisionFlag & TOUCHES_CEILING) {
                switchMainState(&Player::jumpState, NULL);
                break;
            }
            JumpState jump;
            jump.force = 0;
            if (ropeSwings == true) {
                // It takes the swing along.
                fx32 speed = FX_Mul(lastStep.x, FX32(1.5));
                if (getLeftKeyHeld())
                    speed -= FX32(1.5);
                else if (getRightKeyHeld())
                    speed += FX32(1.5);
                if (speed < 0) {
                    if (speed < FX32(-4))
                        speed = FX32(-4);
                    else if (speed > FX32(-0.5))
                        speed = FX32(-0.5);
                } else if (speed > 0) {
                    if (speed > FX32(4))
                        speed = FX32(4);
                    else if (speed < FX32(0.5))
                        speed = FX32(0.5);
                } else {
                    speed = constants->walkMaxVelocity * unitDirection[direction];
                }
                velH = speed;
                jump.force = FX32(2);
                jumpDuration = 10;
                if (speed * unitDirection[direction] < 0)
                    direction ^= 1;
            } else {
                jump.force = FX32(3.5);
                u32 keys = getHorizontalKeysHeld();
                if (keys) {
                    direction = horizontalKeysDirection[keys];
                    velH = constants->walkMaxVelocity * unitDirection[direction];
                } else {
                    velH = constants->walkMaxVelocity * unitDirection[direction];
                }
                direction ^= 1;
                rotation.y = ropeDirectionalRotationY[direction];
            }
            jump.triggerSFX = true;
            jump.noConsecutive = true;
            jump.allowZeroForce = true;
            switchMainState(&Player::jumpState, &jump);
            break;
        }

        switch (mainStateStep) {
        case ROPE_GRAB:
            updateRopeGrab();
            break;
        case ROPE_WAIT:
            if (updateRopeWait())
                return true;
            break;
        case ROPE_CLIMB:
            updateRopeClimb();
            break;
        case ROPE_DESCEND:
            if (updateRopeDescend())
                return true;
            break;
        }
        ropeClimbResult = pendulum.climb(ropeVelocity);
        updateAnimation();
        break;
    }
    return true;
}

bool Player::turnOnRope()
{
    if (direction == LEFT) {
        rotation.y += 0x800;
        if (rotation.y >= ropeDirectionalRotationY[RIGHT]) {
            rotation.y = ropeDirectionalRotationY[RIGHT];
            return true;
        }
    } else {
        rotation.y -= 0x800;
        if (rotation.y <= ropeDirectionalRotationY[LEFT]) {
            rotation.y = ropeDirectionalRotationY[LEFT];
            return true;
        }
    }
    return false;
}

bool Player::updateRopeDescend()
{
    if (ropeFlags & Pendulum::NO_CLIMBING) {
        beginRopeWait();
        return false;
    }
    playRopeClimbSFX();
    if (getRunKeyHeld()) {
        ropeVelocity = -CLIMB_RUN_VELOCITY;
        setBodyAnimationSpeed(FX32(-1.875));
    } else {
        ropeVelocity = -CLIMB_VELOCITY;
        setBodyAnimationSpeed(FX32(-1.5));
    }
    if (getUpKeyHeldEx())
        beginRopeClimb();
    else if (ropeClimbResult & PendulumController::AT_END || !getDownKeyHeldEx())
        beginRopeWait();
    return false;
}

void Player::beginRopeDescend()
{
    mainStateStep = ROPE_DESCEND;
    setAnimation(ANIM_TREE_CLIMB, false, FRAME_RESTART, FX32(-1.5), 0);
    ropeVelocity = -CLIMB_VELOCITY;
}

void Player::updateRopeClimb()
{
    if (ropeFlags & Pendulum::NO_CLIMBING) {
        beginRopeWait();
        return;
    }
    playRopeClimbSFX();
    if (getRunKeyHeld()) {
        ropeVelocity = CLIMB_RUN_VELOCITY;
        setBodyAnimationSpeed(FX32(1.875));
    } else {
        ropeVelocity = CLIMB_VELOCITY;
        setBodyAnimationSpeed(FX32(1.5));
    }
    if (getDownKeyHeldEx())
        beginRopeDescend();
    else if (ropeClimbResult & (PendulumController::AT_TOP | PendulumController::AT_TOP_2) || !getUpKeyHeldEx())
        beginRopeWait();
}

void Player::beginRopeClimb()
{
    mainStateStep = ROPE_CLIMB;
    setAnimation(ANIM_TREE_CLIMB, false, FRAME_RESTART, FX32(1.5), 0);
    ropeVelocity = CLIMB_VELOCITY;
}

bool Player::updateRopeWait()
{
    if (!(ropeFlags & Pendulum::NO_CLIMBING)) {
        if (getUpKeyHeldEx()) {
            if (!(ropeClimbResult & (PendulumController::AT_TOP | PendulumController::AT_TOP_2)))
                beginRopeClimb();
        } else if (getDownKeyHeldEx()) {
            if (!(ropeClimbResult & PendulumController::AT_END))
                beginRopeDescend();
        }
        if (collisionFlag & TOUCHES_GROUND && getHorizontalKeysHeld()) {
            switchMainState(&Player::idleState, NULL);
            return true;
        }
    }
    if (ropeSwings == true)
        setBodyAnimationFrame((ropePose >> 9) & 0x7F);
    return false;
}

void Player::beginRopeWait()
{
    mainStateStep = ROPE_WAIT;
    if (ropeSwings == true) {
        setAnimation(ANIM_ROPE_SWING, true, FRAME_RESTART, 0, 0);
    } else {
        setAnimation(ANIM_TREE_WAIT, true, FRAME_RESTART, FX32(0.5), 0);
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
    }
    ropeVelocity = 0;
}

void Player::updateRopeGrab()
{
    if (isBodyAnimationCompleted())
        beginRopeWait();
}

void Player::beginRopeGrab()
{
    mainStateStep = ROPE_GRAB;
    setAnimation(ANIM_TREE_START, false, FRAME_RESTART, FX32(0.5), 0);
    subActionFlag |= SUB_ACTION_FIX_DIRECTION;
}

void Player::playRopeClimbSFX()
{
    if (isBodyAnimationPassing(0) || isBodyAnimationPassing(10))
        playSFXUnique(SFX_CLIMB_ROPE, &position);
}

bool Player::monkeyBarsState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_GROUND_POUNDING | SUB_ACTION_MONKEY_BARS;
        physicsFlag |= PHYSICS_CLIMBING;
        velocity.y = 0;
        accelV = 0;
        velH = 0;
        targetVelH = 0;
        beginMonkeyGrab();
        break;
    case STEP_END:
        subActionFlag &= ~(SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_GROUND_POUNDING | SUB_ACTION_MONKEY_BARS);
        physicsFlag &= ~PHYSICS_CLIMBING;
        break;
    default:
        if (!(collisionFlag & TOUCHES_ROPE) || getDownKeyHeld()) {
            switchMainState(&Player::jumpState, NULL);
            break;
        }
        turnToDirection(false);
        u32 keys = keysHeld & (PAD_KEY_RIGHT | PAD_KEY_LEFT);
        if (!keys) {
            velH = 0;
            targetVelH = 0;
        }
        switch (mainStateStep) {
        case MONKEY_GRAB:
            updateMonkeyGrab(keys);
            break;
        case MONKEY_WAIT_RIGHT:
            updateMonkeyWaitRight(keys);
            break;
        case MONKEY_WAIT_LEFT:
            updateMonkeyWaitLeft(keys);
            break;
        case MONKEY_RIGHT_TO_LEFT:
            updateMonkeyRightToLeft(keys);
            break;
        case MONKEY_LEFT_TO_RIGHT:
            updateMonkeyLeftToRight(keys);
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::updateMonkeyLeftToRight(u32 keys)
{
    moveOnMonkeyBars();
    if (isBodyAnimationCompleted()) {
        if (keys)
            beginMonkeyRightToLeft();
        else
            beginMonkeyWaitRight();
    }
}

void Player::beginMonkeyLeftToRight()
{
    mainStateStep = MONKEY_LEFT_TO_RIGHT;
    setAnimation(ANIM_MONKEY_LEFT_TO_RIGHT, false, FRAME_RESTART, FX32(1), 0);
    moveOnMonkeyBars();
    playSFXUnique(SFX_MONKEY_BARS, &position);
}

void Player::updateMonkeyRightToLeft(u32 keys)
{
    moveOnMonkeyBars();
    if (isBodyAnimationCompleted()) {
        if (keys)
            beginMonkeyLeftToRight();
        else
            beginMonkeyWaitLeft();
    }
}

void Player::beginMonkeyRightToLeft()
{
    mainStateStep = MONKEY_RIGHT_TO_LEFT;
    setAnimation(ANIM_MONKEY_RIGHT_TO_LEFT, false, FRAME_RESTART, FX32(1), 0);
    moveOnMonkeyBars();
    playSFXUnique(SFX_MONKEY_BARS, &position);
}

void Player::moveOnMonkeyBars()
{
    if (getRunKeyHeld()) {
        velH = unitDirection[direction] * MONKEY_RUN_VELOCITY;
        targetVelH = velH;
        setBodyAnimationSpeed(FX32(1.5));
    } else {
        velH = unitDirection[direction] * MONKEY_VELOCITY;
        targetVelH = velH;
        setBodyAnimationSpeed(FX32(1));
    }
}

void Player::updateMonkeyWaitLeft(u32 keys)
{
    velH = 0;
    if (keys)
        beginMonkeyLeftToRight();
}

void Player::beginMonkeyWaitLeft()
{
    mainStateStep = MONKEY_WAIT_LEFT;
    setAnimation(ANIM_MONKEY_WAIT_LEFT, false, FRAME_RESTART, FX32(0.5), 0);
}

void Player::updateMonkeyWaitRight(u32 keys)
{
    velH = 0;
    if (keys)
        beginMonkeyRightToLeft();
}

void Player::beginMonkeyWaitRight()
{
    mainStateStep = MONKEY_WAIT_RIGHT;
    setAnimation(ANIM_MONKEY_WAIT_RIGHT, false, FRAME_RESTART, FX32(0.5), 0);
}

void Player::updateMonkeyGrab(u32 keys)
{
    velH = 0;
    if (isBodyAnimationCompleted()) {
        if (keys)
            beginMonkeyRightToLeft();
        else
            beginMonkeyWaitRight();
    } else if (keys) {
        beginMonkeyRightToLeft();
    }
}

void Player::beginMonkeyGrab()
{
    mainStateStep = MONKEY_GRAB;
    setAnimation(ANIM_MONKEY_START, false, FRAME_RESTART, FX32(0.5), 0);
    playSFXUnique(grabRopeSFXs[characterID], &position);
    playSFXUnique(SFX_MONKEY_BARS, &position);
}
