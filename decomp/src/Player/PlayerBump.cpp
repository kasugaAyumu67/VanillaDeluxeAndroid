// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// Something knocks the player over: another player, an enemy that doesn't hurt, a boss.

#define BUMP_STAND_UP_VELOCITY FX32(0.5)            // slower than this it gets up
#define BUMP_COOLDOWN 60

enum BumpStep { BUMP_FALLS = 1, BUMP_SLIDES, BUMP_GETS_UP };

const u8 Player::bumpedAnimationIDs[4] = { ANIM_DOWN, ANIM_SHFDN, ANIM_DOWN_BACKWARD, ANIM_DOWN_FORWARD };
const u8 Player::bumpFallFrames[4] = { 9, 10 };
const s32 Player::bumpUnitDirections[4] = { -1, 1, -1, 1 };

inline void Player::beginBumpAnimation()
{
    setAnimation(bumpedAnimationIDs[bumpKind], false, FRAME_RESTART, FX32(0.5), 0);
}

// It falls over, then lies there until it has stopped.
inline void Player::updateBumpFlight()
{
    if (mainStateStep == BUMP_FALLS) {
        updateAnimation();
        if (getBodyAnimationFrame() >= bumpFallFrames[bumpKind])
            mainStateStep++;
    } else if (collisionFlag & TOUCHES_GROUND && MATH_ABS(velH) < BUMP_STAND_UP_VELOCITY) {
        mainStateStep++;
    }
}

inline void Player::updateBump()
{
    if (collisionFlag & TOUCHES_GROUND)
        targetVelH = 0;
    switch (mainStateStep) {
    case BUMP_FALLS:
    case BUMP_SLIDES:
        updateBumpFlight();
        break;
    case BUMP_GETS_UP:
        if (isBodyAnimationCompleted()) {
            u32 blend = 1;
            velH = 0;
            switchMainState(&Player::idleState, &blend);
        } else {
            updateAnimation();
        }
        break;
    }
}

bool Player::playerBumpState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN: {
        const PlayerBumpArg* bump = (const PlayerBumpArg*)arg;
        mainStateStep++;
        tryReleaseHeldActor();
        collisionFlag &= ~TOUCHES_GROUND;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_BUMPED;
        physicsFlag |= PHYSICS_BUMPED;
        accelV = jumpCurveAccel->jumpGravity;
        rotation.y = getDirectionalRotation(direction);
        BOOL groundPounded;
        if (bump != NULL) {
            velH = bump->velocity->x;
            velocity.y = bump->velocity->y;
            groundPounded = bump->groundPounded;
        } else {
            velH = unitDirection[direction] * FX32(1);
            velocity.y = FX32(2);
            groundPounded = false;
        }
        Stage::dropBattleStars(*this, false, groundPounded);
        if (Game::isVS() && !isMega())
            unhurtableTimer = 2;
        targetVelH = velH;
        if (unitDirection[direction] * velH < 0)
            bumpKind = BUMPED_BACKWARD;
        else
            bumpKind = BUMPED_FORWARD;
        beginBumpAnimation();
        if (!isMega())
            emptyBumpFunc();
        break;
    }

    case STEP_END:
        fireballImmunityTimer = BUMP_COOLDOWN;
        activeCollider.config.detectAttacks &= ~AC_BIT(ATTACK_FIREBALL);
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_BUMPED;
        physicsFlag &= ~PHYSICS_BUMPED;
        constrainedMovement = CONSTRAINED_NONE;
        if (Game::isVS() && !isMega())
            damageCooldown = BUMP_COOLDOWN;
        break;

    default:
        updateBump();
        break;
    }
    return true;
}

bool Player::bumpedState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN: {
        const Vec2* bump = (const Vec2*)arg;
        mainStateStep++;
        Stage::dropBattleStars(*this, false, false);
        tryReleaseHeldActor();
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        physicsFlag |= PHYSICS_BUMPED;
        accelV = jumpCurveAccel->jumpGravity;
        rotation.y = getDirectionalRotation(direction);
        bool onGround = collisionFlag & TOUCHES_GROUND && velocity.y <= 0;
        if (bump != NULL) {
            velH = bump->x;
            velocity.y = bump->y;
        } else {
            velH = unitDirection[direction] * FX32(1);
            velocity.y = FX32(2);
        }
        targetVelH = velH;
        bool backward = unitDirection[direction] * velH < 0;
        if (onGround) {
            bumpKind = backward ? BUMPED_BACKWARD_ON_GROUND : BUMPED_FORWARD_ON_GROUND;
            mainStateStep = BUMP_GETS_UP;
        } else {
            bumpKind = backward ? BUMPED_BACKWARD : BUMPED_FORWARD;
            collisionFlag &= ~TOUCHES_GROUND;
        }
        beginBumpAnimation();
        if (!isMega())
            emptyBumpFunc();
        break;
    }

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        physicsFlag &= ~PHYSICS_BUMPED;
        constrainedMovement = CONSTRAINED_NONE;
        if (Game::isVS() && !isMega())
            damageCooldown = BUMP_COOLDOWN;
        break;

    default:
        updateBump();
        break;
    }
    return true;
}

// Down, some frames there, and up again.
bool Player::pressedDownState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        setAnimation(ANIM_CROUCH, false, FRAME_RESTART, FX32(1), 0);
        setBodyAnimationSpeed(FX32(1));
        velH = 0;
        targetVelH = 0;
        pressedDownTimer = 16;
        emptyBumpFunc();
        break;

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        break;

    default:
        turnToDirection(false);
        if (mainStateStep == 1) {
            if (isBodyAnimationCompleted()) {
                mainStateStep++;
                setAnimation(ANIM_STOOP, false, FRAME_RESTART, FX32(1), 0);
            }
        } else if (Math::tick(pressedDownTimer) == 0) {
            setAnimation(ANIM_CROUCH, false, FRAME_RESTART, FX32(1), 0);
            setBodyAnimationFrame(model.getAnimationFrameCount() - 1);
            setBodyAnimationSpeed(FX32(-1));
            u32 blend = 1;
            switchMainState(&Player::idleState, &blend);
            return true;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::entityBumpState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN: {
        const BumpedArg* bump = (const BumpedArg*)arg;
        mainStateStep++;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        if (bump != NULL) {
            bumpKind = bump->kind;
            velH = unitDirection[direction] * (bump->velocity.x * bumpUnitDirections[bumpKind]);
            velocity.y = bump->velocity.y;
        } else {
            bumpKind = BUMPED_BACKWARD;
            velH = unitDirection[direction] * (bumpUnitDirections[bumpKind] * FX32(3));
            velocity.y = FX32(4);
        }
        beginBumpAnimation();
        targetVelH = velH;
        accelV = jumpCurveAccel->jumpGravity;
        actionFlag |= ACTION_CUTSCENE_FREEZE;
        constrainedMovement = CONSTRAINED_SHOCKED;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        physicsFlag |= PHYSICS_NO_SWIM_START;
        break;
    }

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        actionFlag &= ~ACTION_CUTSCENE_FREEZE;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        constrainedMovement = CONSTRAINED_NONE;
        damageCooldown = BUMP_COOLDOWN;
        break;

    default:
        if (collisionFlag & TOUCHES_GROUND)
            targetVelH = 0;
        if (mainStateStep == BUMP_FALLS || mainStateStep == BUMP_SLIDES) {
            updateBumpFlight();
        } else if (isBodyAnimationCompleted()) {
            u32 blend = 1;
            switchMainState(&Player::idleState, &blend);
        } else {
            updateAnimation();
        }
        break;
    }
    return true;
}
