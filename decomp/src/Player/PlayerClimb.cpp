// ov010
#include "Player/Player.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

// On fences and vines.

#define CLIMB_VELOCITY FX32(1)
#define CLIMB_RUN_VELOCITY FX32(1.5)
#define FENCE_SIDE_VELOCITY FX32(0.875)
#define FENCE_SIDE_RUN_VELOCITY FX32(1.25)
#define VINE_SIDE_VELOCITY FX32(0.5)
#define VINE_SIDE_RUN_VELOCITY FX32(0.6875)

enum ClimbStep { CLIMB_GRAB = 1, CLIMB_HOLD };

const FxRect Player::fenceSlamHitbox = { 0, FX32(8), FX32(4), FX32(4) };
const u16 Player::climbStepFrames[2][2] = { { 10, 30 }, { 10, 30 } };

// It hits the fence. That hurts who is on the other side, and turns the parts that can turn.
bool Player::fenceSlamState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        slamAgain = false;
        actionFlag |= ACTION_CLIMBING;
        setAnimation(ANIM_FENCE_ATTACK, false, FRAME_RESTART, FX32(1), 0);
        accelV = 0;
        velH = 0;
        targetVelH = 0;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        position.z = 0;
        fenceOffsetX = position.x - fenceCenter.x;
        fenceOffsetZ = position.z - fenceCenter.z;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER;
        setClimbingFlag();
        Stage::cameraOffsetSpecial[linkedPlayerID] = true;
        break;
    case STEP_END:
        accelV = jumpCurveAccel->jumpGravity;
        actionFlag &= ~ACTION_CLIMBING;
        subActionFlag &= ~(SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER);
        physicsFlag &= ~PHYSICS_CLIMBING;
        Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        break;
    default:
        setClimbingFlag();
        fx32 x = FX_Mul(fenceSlamHitbox.x, modelScale);
        fx32 y = FX_Mul(fenceSlamHitbox.y, modelScale);
        u16 frame = getBodyAnimationFrame();
        if (getRunKeyPressed())
            slamAgain = true;
        if (isBodyAnimationPassing(3)) {
            const MtxFx43& hand = model.nodeTransforms.rightWrist;
            Vec3 place(hand.m[3][0], hand.m[3][1], hand.m[3][2]);
            if (CollisionMgr::getFilteredTileType(place.x, place.y, TILE_CLIMBABLE)) {
                spawnFenceHitParticles(place);
                playSFXUnique(SFX_FENCE_TURN_SMALL, &position);
            }
        }
        if (frame >= 11) {
            if (physicsFlag & PHYSICS_CLIMBABLE_ACTOR) {
                switchMainState(&Player::fenceTurnState, (void*)true);
                break;
            }
            if (getDirectionalKeysHeld()) {
                switchMainState(&Player::climbState, NULL);
                break;
            }
        }
        if (isBodyAnimationCompleted()) {
            if (physicsFlag & PHYSICS_CLIMBABLE_ACTOR)
                switchMainState(&Player::fenceTurnState, NULL);
            else
                switchMainState(&Player::climbState, NULL);
            break;
        }
        if (frame < 24) {
            specialCollider.config.rect.x = x;
            specialCollider.config.rect.y = y;
            specialCollider.config.rect.halfWidth = FX_Mul(fenceSlamHitbox.halfWidth, modelScale);
            specialCollider.config.rect.halfHeight = FX_Mul(fenceSlamHitbox.halfHeight, modelScale);
            specialCollider.config.attack = ATTACK_FENCE_SLAM;
            scoreComboFenceSlam = 0;
            updateFenceSlamCollider();
        }
        if (!(physicsFlag & PHYSICS_CLIMBABLE_ACTOR) && frame >= 23 && slamAgain) {
            setBodyAnimationFrame(0);
            slamAgain = false;
        }
        updateAnimation();
        break;
    }
    return true;
}

// arg: not NULL while it still hits the fence.
bool Player::fenceTurnState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        actionFlag |= ACTION_CLIMBING;
        if (arg == NULL) {
            mainStateStep++;
            setFenceTurnAnimation();
        }
        accelV = 0;
        velH = 0;
        targetVelH = 0;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        hitsTiles = false;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER;
        physicsFlag |= PHYSICS_CLIMBING;
        Stage::cameraOffsetSpecial[linkedPlayerID] = true;
        break;
    case STEP_END:
        accelV = jumpCurveAccel->jumpGravity;
        actionFlag &= ~ACTION_CLIMBING;
        hitsTiles = true;
        updateCollision(false);
        subActionFlag &= ~(SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER);
        physicsFlag &= ~PHYSICS_CLIMBING;
        Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        break;
    default:
        if (mainStateStep == 1 && isBodyAnimationCompleted())
            setFenceTurnAnimation();
        updateAnimation();
        break;
    }
    return true;
}

void Player::setFenceTurnAnimation()
{
    if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE)
        setAnimation(ANIM_FENCE_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
    else
        setAnimation(ANIM_VINE_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
}

// arg: not NULL when it held on already.
bool Player::climbState(void* arg)
{
    u32 keys = getDirectionalKeysHeld();
    u32 waitAnimation = collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE ? ANIM_FENCE_WAIT : ANIM_VINE_WAIT;
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        actionFlag |= ACTION_CLIMBING;
        accelV = 0;
        velH = 0;
        targetVelH = 0;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        rotation.y = fenceRotation;
        position.z = 0;
        if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE) {
            climbedType = CollisionMgr::CLIMBABLE_FENCE;
            setAnimation(waitAnimation, false, FRAME_RESTART, FX32(0.5), 0);
            mainStateStep++;
        } else {
            climbedType = CollisionMgr::CLIMBABLE_VINE;
            if (arg == NULL) {
                setAnimation(ANIM_VINE_START, false, FRAME_RESTART, FX32(1), 0);
                playClimbSFX();
            } else {
                setAnimation(waitAnimation, false, FRAME_RESTART, FX32(0.5), 0);
                mainStateStep++;
            }
        }
        subActionFlag |= SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER;
        setClimbingFlag();
        Stage::cameraOffsetSpecial[linkedPlayerID] = true;
        break;
    case STEP_END:
        accelV = jumpCurveAccel->jumpGravity;
        actionFlag &= ~ACTION_CLIMBING;
        subActionFlag &= ~(SUB_ACTION_GROUND_POUNDING | SUB_ACTION_KEEP_LAYER);
        physicsFlag &= ~PHYSICS_CLIMBING;
        Stage::cameraOffsetSpecial[linkedPlayerID] = false;
        break;
    default:
        setClimbingFlag();
        bool lost = climbedType != CollisionMgr::CLIMBABLE_VINE ? !(collisionFlag & TOUCHES_CLIMBABLE)
                            : !(environmentFlag & (ENVIRONMENT_CLIMBABLE_BOTTOM | ENVIRONMENT_CLIMBABLE_TOP));
        if (lost || (collisionFlag & TOUCHES_GROUND && !getUpKeyHeld())) {
            rotation.y = getDirectionalRotation(direction);
            u32 blend = false;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE && getRunKeyPressed()) {
            switchMainState(&Player::fenceSlamState, NULL);
            break;
        }

        fx32 speed = getRunKeyHeld() ? CLIMB_RUN_VELOCITY : CLIMB_VELOCITY;
        velocity.y = 0;
        if (keys & PAD_KEY_UP)
            velocity.y = speed;
        else if (keys & PAD_KEY_DOWN)
            velocity.y = -speed;
        velH = 0;
        if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE) {
            speed = getRunKeyHeld() ? FENCE_SIDE_RUN_VELOCITY : FENCE_SIDE_VELOCITY;
            if (!(collisionFlag & TOUCHES_WALL_LEFT) && keys & PAD_KEY_LEFT)
                velH = -speed;
            else if (!(collisionFlag & TOUCHES_WALL_RIGHT) && keys & PAD_KEY_RIGHT)
                velH = speed;
        } else {
            speed = getRunKeyHeld() ? VINE_SIDE_RUN_VELOCITY : VINE_SIDE_VELOCITY;
            if (!(keys & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                if (!(collisionFlag & TOUCHES_WALL_LEFT) && keys & PAD_KEY_LEFT)
                    velH = -speed;
                else if (!(collisionFlag & TOUCHES_WALL_RIGHT) && keys & PAD_KEY_RIGHT)
                    velH = speed;
            }
        }

        if (mainStateStep == CLIMB_GRAB) {
            if (isBodyAnimationCompleted()) {
                mainStateStep++;
                setAnimation(waitAnimation, false, FRAME_RESTART, FX32(0.5), 0);
            }
        } else if (velocity.x != 0 || velocity.y != 0) {
            fx32 animationSpeed;
            if (getRunKeyHeld())
                animationSpeed = velocity.y < 0 ? FX32(1.875) : FX32(-1.875);
            else
                animationSpeed = velocity.y < 0 ? FX32(1.5) : FX32(-1.5);
            if (positionStep.x != 0 || positionStep.y != 0)
                playClimbStepSFX((CollisionMgr::ClimbableType)climbedType);
            u32 animation = ANIM_VINE_CLIMB;
            if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE)
                animation = velocity.y != 0 ? ANIM_FENCE_CLIMB : ANIM_FENCE_CLIMB_SIDE;
            setAnimation(animation, false, FRAME_RESTART, animationSpeed, 0);
        } else {
            setAnimation(waitAnimation, false, FRAME_RESTART, FX32(0.5), 0);
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::setClimbingFlag()
{
    if (isMini())
        physicsFlag &= ~PHYSICS_CLIMBING;
    else
        physicsFlag |= PHYSICS_CLIMBING;
}

void Player::playClimbStepSFX(CollisionMgr::ClimbableType type)
{
    if (isBodyAnimationPassing(climbStepFrames[type][0]) || isBodyAnimationPassing(climbStepFrames[type][1]))
        playClimbSFX();
}

void Player::playClimbSFX()
{
    if (collisionMgr.climbableType == CollisionMgr::CLIMBABLE_FENCE)
        playSFXUnique(SFX_WALK_ON_METAL, &position);
    else
        playSFXUnique(SFX_CLIMB_ROPE, &position);
}

void Player::endFenceTurn(s16 rotation)
{
    u32 held = 0;
    fenceRotation = (u16)(fenceRotation + rotation);
    this->rotation.y = fenceRotation;
    perspectiveScale = FX32(1);
    powerupScaleOffset = 0;
    if (isInFrontOfFence())
        setCollisionLayer(LAYER_FRONT);
    else if (isBehindFence())
        setCollisionLayer(LAYER_BACK);
    switchMainState(&Player::climbState, &held);
}

void Player::setPerspectivePosition(s16 rotation, fx32 scale, const Vec3& position)
{
    this->rotation.y = fenceRotation + rotation;
    this->position = position;
    perspectiveScale = scale;
}

void Player::rotateWithFence(s16 rotation, fx32 scale, fx32 offsetY)
{
    this->rotation.y = fenceRotation + rotation;
    s16 sin = FX_Sin(rotation);
    s16 cos = FX_Cos(rotation);
    position.x = fenceCenter.x + FX_Mul(cos, fenceOffsetX) + FX_Mul(sin, fenceOffsetZ);
    position.z = fenceCenter.z + FX_Mul(cos, fenceOffsetZ) - FX_Mul(sin, fenceOffsetX);
    perspectiveScale = scale;
    powerupScaleOffset = offsetY;
}

bool Player::holdTurningFence(const Vec3& center)
{
    if (mainState != &Player::fenceTurnState)
        switchMainState(&Player::fenceTurnState, NULL);
    position.z = 0;
    fenceCenter = center;
    fenceRotation = (u16)rotation.y;
    fenceOffsetX = position.x - fenceCenter.x;
    fenceOffsetZ = position.z - fenceCenter.z;
    return true;
}

bool Player::touchTurningFence()
{
    if (mainState == &Player::fenceTurnState)
        return true;
    physicsFlag |= PHYSICS_CLIMBABLE_ACTOR;
    return false;
}
