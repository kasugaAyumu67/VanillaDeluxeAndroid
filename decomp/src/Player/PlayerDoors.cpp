// ov010
#include "Actors/Door.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"

// Transitions through doors. The player opens them itself; those for Mini Mario are only tiles. In the doorway it
// is dark.

#define DOOR_BLEND_FACTOR 16

// arg: DoorType.
bool Player::exitDoorTransitState(void* arg)
{
    enum { OPENS_DOOR = 1, WALKS, CLOSES_DOOR };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        setAnimation(ANIM_DOOR_WALK, false, FRAME_RESTART, FX32(1), 0);
        switch ((u32)arg) {
        case DOOR_MINI:
            beginExitMiniDoorTransition();
            break;
        case DOOR_BOSS:
            beginExitBossDoorTransition();
            break;
        default:
            beginExitStandardDoorTransition();
            break;
        }
        beginTransition();
        return true;

    case STEP_END:
        physicsFlag &= ~PHYSICS_STANDARD_DOOR;
        Stage::stageLayout->releaseCamera(linkedPlayerID);
        transitionFlag |= TRANSITION_NO_BLINKING;
        updateTransitCollision();
        if (collisionFlag & TOUCHES_WATER)
            physicsFlag &= ~PHYSICS_WATER_IN;
        return true;
    }

    updateAnimation();
    switch (transitionStateStep) {
    case OPENS_DOOR:
        if (transitDoorType != DOOR_MINI && door != NULL && !door->open())
            break;
        transitionStateStep++;
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        break;

    case WALKS: {
        bool diffuseDone = diffuse.blend(GFX::diffuseColor, DOOR_BLEND_FACTOR);
        bool ambientDone = ambient.blend(GFX::ambientColor, DOOR_BLEND_FACTOR);
        if (diffuseDone && ambientDone)
            transitionStateStep++;
        break;
    }

    case CLOSES_DOOR:
        if (transitDoorType != DOOR_MINI && door != NULL) {
            if (!door->close())
                break;
            physicsFlag &= ~PHYSICS_STANDARD_DOOR;
        }
        transitionStateStep++;
        break;

    default: {
        s16 target = getDirectionalRotation(direction);
        if (smoothRotationY(target, 10) == 0) {
            rotation.y = target;
            spawnDefault();
        }
        break;
    }
    }
    return true;
}

void Player::beginExitBossDoorTransition()
{
    transitDoorType = DOOR_BOSS;
    physicsFlag |= PHYSICS_BOSS_DOOR;
    beginExitDoorTransition();
}

void Player::beginExitMiniDoorTransition()
{
    transitDoorType = DOOR_MINI;
    beginExitDoorTransition();
}

void Player::beginExitStandardDoorTransition()
{
    transitDoorType = DOOR_STANDARD;
    physicsFlag |= PHYSICS_STANDARD_DOOR;
    beginExitDoorTransition();
}

void Player::beginExitDoorTransition()
{
    subActionFlag |= SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    if (door != NULL) {
        door->position = Vec3(position.x, position.y, 0);
        door->open();
    }
    rotation.y = 0;
    perspectiveScale = FX32(1);
    diffuse.set(0);
    ambient.set(0);
    damageCooldown = ENTRANCE_DAMAGE_COOLDOWN;
}

// arg: DoorType.
bool Player::enterDoorTransitState(void* arg)
{
    enum { OPENS_DOOR = 1, WALKS, CLOSES_DOOR };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginEnterDoorTransition((DoorType)(u32)arg);
        return true;
    case STEP_END:
        return true;
    }

    updateAnimation();
    switch (transitionStateStep) {
    case OPENS_DOOR:
        smoothRotationY(-0x8000, 2);
        enterDoorOpen();
        break;
    case WALKS:
        enterDoorWalk();
        break;
    case CLOSES_DOOR:
        smoothRotationY(-0x8000, 2);
        enterDoorClose();
        break;
    default:
        transitEntranceWarp(ENTRANCE_DOOR);
        break;
    }
    return true;
}

void Player::enterDoorClose()
{
    switch (transitDoorType) {
    case DOOR_MINI:
        break;
    case DOOR_BOSS:
        if (bossDoor != NULL) {
            if (!bossDoor->close())
                return;
            transitionStateStep++;
            physicsFlag &= ~PHYSICS_BOSS_DOOR;
            return;
        }
        break;
    default:
        if (door != NULL) {
            if (!door->close())
                return;
            transitionStateStep++;
            physicsFlag &= ~PHYSICS_STANDARD_DOOR;
            return;
        }
        break;
    }
    transitionStateStep++;
}

// To the middle of the door, then in.
void Player::enterDoorWalk()
{
    fx32 distance = position.x - entrancePosition.x;
    if (distance < FX32(4) && distance > -FX32(4)) {
        smoothRotationY(-0x8000, 2);
        if (position.x < entrancePosition.x) {
            position.x += FX32(1);
            if (position.x > entrancePosition.x)
                position.x = entrancePosition.x;
        } else if (position.x > entrancePosition.x) {
            position.x -= FX32(1);
            if (position.x < entrancePosition.x)
                position.x = entrancePosition.x;
        }
        if (animID != ANIM_DOOR_WALK)
            setAnimation(ANIM_DOOR_WALK, false, FRAME_RESTART, FX32(1), 0);
        bool diffuseDone = diffuse.blend(0, DOOR_BLEND_FACTOR);
        bool ambientDone = ambient.blend(0, DOOR_BLEND_FACTOR);
        if (diffuseDone && ambientDone) {
            transitionStateStep++;
            subActionFlag |= SUB_ACTION_INVISIBLE;
        }
        return;
    }
    if (position.x < entrancePosition.x) {
        smoothRotationY(getDirectionalRotation(RIGHT), 2);
        position.x += FX32(1);
        if (position.x > entrancePosition.x)
            position.x = entrancePosition.x;
    } else {
        smoothRotationY(getDirectionalRotation(LEFT), 2);
        position.x -= FX32(1);
        if (position.x < entrancePosition.x)
            position.x = entrancePosition.x;
    }
    setAnimation(ANIM_RUN, false, FRAME_CONTINUE, FX32(2), 0);
}

void Player::enterDoorOpen()
{
    switch (transitDoorType) {
    case DOOR_MINI:
        break;
    case DOOR_BOSS:
        if (bossDoor != NULL) {
            if (bossDoor->open())
                transitionStateStep++;
            return;
        }
        break;
    default:
        if (door != NULL) {
            if (door->open())
                transitionStateStep++;
            return;
        }
        break;
    }
    transitionStateStep++;
}

void Player::beginEnterDoorTransition(DoorType type)
{
    transitionStateStep++;
    velH = 0;
    targetVelH = 0;
    velocity = Vec3(0, 0, 0);
    position.z = FX32(256);
    setAnimation(ANIM_DOOR_WALK, false, FRAME_RESTART, FX32(1), 0);
    perspectiveScale = FX32(1);
    rotation.x = 0;
    beginTransition();
    freezeStage();
    transitDoorType = type;
    unkB6A = 0;

    Vec3 place(entrancePosition.x, entrancePosition.y, 0);
    switch (transitDoorType) {
    case DOOR_MINI:
        break;
    case DOOR_BOSS:
        if (bossDoor != NULL) {
            bossDoor->position = place;
            bossDoor->open();
            physicsFlag |= PHYSICS_BOSS_DOOR;
        }
        break;
    default:
        if (door != NULL) {
            door->position = place;
            door->open();
            physicsFlag |= PHYSICS_STANDARD_DOOR;
        }
        break;
    }
    Stage::cameraHeld[linkedPlayerID] = true;
}
