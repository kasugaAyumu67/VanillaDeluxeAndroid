// ov010
#include "Player/Player.hpp"
#include "Game/Stage.hpp"
#include "Player/PlayerAnimations.hpp"

// The jump from a spin block. With the crouch key it becomes a drill that breaks what is below.

#define DRILL_SPIN_SPEED 0x6000                     // angles a frame
#define SPIN_SPEED_STEP 0x400

enum SpinJumpStep { SPIN_JUMP = 1, SPIN_DRILL, SPIN_LANDED };

// Closer to the target, but not past it.
static inline void approach(s16& value, s16 target, s16 step)
{
    if (value < target) {
        value += step;
        if (value > target)
            value = target;
    } else if (value > target) {
        value -= step;
        if (value < target)
            value = target;
    }
}

inline void Player::landSpinJump()
{
    mainStateStep = SPIN_LANDED;
    rotation.y = getDirectionalRotation(direction);
    setAnimation(ANIM_SPIN_JUMP_END, false, FRAME_RESTART, FX32(0.5), 0);
    subActionFlag &= ~SUB_ACTION_DRILL_SPIN;
    Stage::cameraOffsetSpecial[linkedPlayerID] = false;
}

bool Player::spinJumpState(void* arg)
{
    JumpState jump;
    SpinJumpState unused;
    switch (mainStateStep) {
    case STEP_BEGIN:
        beginSpinJump((const SpinJumpState*)arg);
        spawnSpinJumpStarParticles();
        Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_SPIN_JUMP]++;
        actionFlag |= ACTION_SPINNING;
        physicsFlag |= PHYSICS_LOW_HITBOX;
        break;

    case STEP_END:
        setMetaState(NULL);
        actionFlag &= ~ACTION_SPINNING;
        subActionFlag &= ~SUB_ACTION_DRILL_SPIN;
        physicsFlag &= ~(PHYSICS_LOW_HITBOX | PHYSICS_NO_SWIM_START | PHYSICS_TALL_JUMP);
        if (Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_SPIN_JUMP] != 0)
            Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_SPIN_JUMP]--;
        Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        setupCollisionMgr(SHAPE_FAST);
        break;

    default:
        setMetaState(NULL);
        switch (mainStateStep) {
        case SPIN_JUMP:
            physicsFlag &= ~PHYSICS_NO_SWIM_START;
            if (collisionFlag & TOUCHES_GROUND) {
                if (tryCrouchState(false))
                    return true;
                landSpinJump();
                break;
            }
            if (jumpLockHorizontalTimer == 0 && getCrouchKeyHeldEx() && velocity.y < 0) {
                mainStateStep = SPIN_DRILL;
                setAnimation(ANIM_SPIN_JUMP_2, false, FRAME_RESTART, FX32(0.5), 0);
                setMetaState(&Player::updateDrillSpinParticles);
                spawnDrillSpinWhirlParticles();
                subActionFlag |= SUB_ACTION_DRILL_SPIN;
                velH = 0;
                break;
            }
            unkB56 = 1;
            approach(spinSpeed, spinJumpSpinForce, SPIN_SPEED_STEP);
            rotation.y += spinSpeed;
            if (animID != ANIM_SPIN_JUMP)
                setAnimation(ANIM_SPIN_JUMP, false, FRAME_RESTART, FX32(0.5), 0);
            subActionFlag &= ~SUB_ACTION_DRILL_SPIN;
            break;

        case SPIN_DRILL:
            if (isMega() ? collisionFlag & TOUCHES_WATER : environmentFlag & ENVIRONMENT_SUBMERGED)
                physicsFlag &= ~PHYSICS_NO_SWIM_START;
            else
                physicsFlag |= PHYSICS_NO_SWIM_START;
            if (environmentFlag & ENVIRONMENT_DESTROYED_GROUND) {
                velocity.y = 0;
                collisionFlag &= ~TOUCHES_GROUND;
                break;
            }
            if (collisionFlag & TOUCHES_GROUND && !(lastEnvironmentFlag & ENVIRONMENT_DESTROYED_GROUND)) {
                if (tryCrouchState(false))
                    return true;
                landSpinJump();
                break;
            }
            if (collisionFlag & TOUCHES_LIQUID)
                approach(spinSpeed, 0, isMega() ? 0x400 : 0x1000);
            else
                approach(spinSpeed, DRILL_SPIN_SPEED, SPIN_SPEED_STEP);
            rotation.y += spinSpeed;
            if (animID != ANIM_SPIN_JUMP_2)
                setAnimation(ANIM_SPIN_JUMP_2, false, FRAME_RESTART, FX32(0.5), 0);
            setMetaState(&Player::updateDrillSpinParticles);
            playSFXContinuous(SFX_DRILL, &position);
            subActionFlag |= SUB_ACTION_DRILL_SPIN;
            break;

        default:
            if (getJumpKeyPressed()) {
                if (!trySpinBlockJump()) {
                    jump.force = 0;
                    jump.triggerSFX = true;
                    jump.noConsecutive = true;
                    jump.allowZeroForce = false;
                    switchMainState(&Player::jumpState, &jump);
                }
                return true;
            }
            if (isBodyAnimationCompleted() || velH != 0) {
                endCarrying();
                return true;
            }
            if (subActionFlag & SUB_ACTION_SPIN_BLOCK)
                rotateWithSpinBlock();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::beginSpinJump(const SpinJumpState* jump)
{
    mainStateStep = SPIN_JUMP;
    setAnimation(ANIM_SPIN_JUMP_START, false, FRAME_RESTART, FX32(0.5), 0);
    consecutiveJumps = 0;
    if (jump != NULL) {
        velocity.y = jump->force;
        if (jump->triggerSFX)
            playJumpSFX();
        spinJumpSpinForce = jump->spinForce;
        spinSpeed = jump->spinForce;
    } else {
        beginJump();
        playJumpSFX();
        spinJumpSpinForce = 0x1000;
        spinSpeed = 0x1000;
    }
    unkB54 = 5;
    unkB56 = 1;
    Stage::cameraOffsetSpecial[linkedPlayerID] = true;
    collisionFlag &= ~TOUCHES_GROUND;
    setMiniWaterWalk();
}
