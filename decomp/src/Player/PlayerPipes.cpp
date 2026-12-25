// ov010
#include "Game/Entrance.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"

// Transitions through pipes. By what the pipe leads to there are three kinds: the player comes out of one (exit),
// it goes into one that is connected with another in the same view and shows up there (crawl), or it leaves for
// another entrance (enter). Right, left, up and down are the way it moves.

#define PIPE_SPEED FX32(0.75)
#define PIPE_ALIGN_SPEED FX32(1)                // to the middle of an upright one
#define PIPE_LAYER -FX32(128)

inline void Player::beginPipeWalk()
{
    if (currentPowerup == POWERUP_SHELL) {
        setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
        powerupScaleOffset = FX32(1);
    } else {
        setAnimation(ANIM_LOW_WALK, false, FRAME_RESTART, FX32(1), 0);
    }
}

// Goes into one that lies.
inline void Player::beginSidePipe()
{
    transitionStateStep++;
    beginPipeWalk();
    setBodyAnimationFrame(0);
    velH = 0;
    targetVelH = 0;
    velocity = Vec3(0, 0, 0);
    position.z = PIPE_LAYER;
    rotation.x = 0;
    playSFXUnique(SFX_CHANGE_SMALL, &position);
    beginTransition();
    freezeStage();
}

inline void Player::beginVerticalPipe()
{
    transitionStateStep++;
    if (pipeType & USE_MINI_PIPE)
        pipeTargetY = 0;
    else
        pipeTargetY = FX32(4);                  // that far from the middle is all right
    setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
    model.bodyAnmBlendRatio = FX32(1);
    setBodyAnimationFrame(0);
    velH = 0;
    targetVelH = 0;
    velocity = Vec3(0, 0, 0);
    position.z = PIPE_LAYER;
    rotation.x = 0;
    rotation.y = getDirectionalRotation(direction);
    playSFXUnique(SFX_CHANGE_SMALL, &position);
    beginTransition();
    freezeStage();
}

// Out of sight, along the path that joins the two pipes.
inline void Player::beginCrawl()
{
    transitionStateStep++;
    transitBeginConnectedPipe();
    subActionFlag |= SUB_ACTION_INVISIBLE;
}

inline void Player::updateCrawl()
{
    u16 exit;
    if (transitUpdateConnectedPipe(exit)) {
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        transitPipeExit((PipeType)exit);
    }
}

inline void Player::beginPipeExit(u32 kind, fx32 distanceX, fx32 distanceY)
{
    entrancePosition = Vec3(position.x + distanceX, position.y + distanceY, position.z);
    transitionTimer = 0;
    damageCooldown = kind == PIPE_EXIT_CONNECTED ? 0 : ENTRANCE_DAMAGE_COOLDOWN;
}

inline void Player::startPipeExit()
{
    if (transitionStateStep == 1) {
        playSFXUnique(SFX_CHANGE_SMALL, &position);
        transitionStateStep++;
    }
}

inline void Player::endPipeExit()
{
    Stage::stageLayout->releaseCamera(linkedPlayerID);
    physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
    transitionFlag |= TRANSITION_NO_BLINKING;
    updateTransitCollision();
    if (collisionFlag & TOUCHES_WATER)
        physicsFlag &= ~PHYSICS_WATER_IN;
}

static inline bool isMiniExit(u32 kind)
{
    return kind == Player::PIPE_EXIT_MINI || kind == (Player::PIPE_EXIT_MINI | Player::PIPE_EXIT_CONNECTED);
}

// arg: PipeExit, as for the other three.
bool Player::exitPipeRightTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginPipeWalk();
        beginPipeExit((u32)arg, isMiniExit((u32)arg) ? FX32(12) : FX32(24), 0);
        beginExitPipeRightTransition();
        beginTransition();
        break;
    case STEP_END:
        endPipeExit();
        powerupScaleOffset = 0;
        break;
    default:
        startPipeExit();
        if (Math::tick(transitionTimer) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                spawnDefault();
        }
        break;
    }
    return true;
}

void Player::beginExitPipeRightTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    direction = RIGHT;
    rotation.y = getDirectionalRotation(direction);
    position.z = PIPE_LAYER;
}

bool Player::crawlPipeLeftTransitState(void* arg)
{
    enum { WALKS_IN = 1, GOES_THROUGH };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginSidePipe();
        Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        break;
    case STEP_END:
        powerupScaleOffset = 0;
        break;
    case WALKS_IN:
        if (smoothRotationY(getDirectionalRotation(direction), 10) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                beginCrawl();
        }
        break;
    case GOES_THROUGH:
        updateCrawl();
        break;
    }
    return true;
}

bool Player::enterPipeLeftTransitState(void* arg)
{
    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginSidePipe();
        Stage::cameraHeld[linkedPlayerID] = true;
        break;
    case STEP_END:
        powerupScaleOffset = 0;
        break;
    default:
        if (smoothRotationY(getDirectionalRotation(direction), 10) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                transitEntranceWarp(ENTRANCE_PIPE_RIGHT);
        }
        break;
    }
    return true;
}

bool Player::exitPipeLeftTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginPipeWalk();
        beginPipeExit((u32)arg, isMiniExit((u32)arg) ? -FX32(12) : -FX32(24), 0);
        beginExitPipeLeftTransition();
        beginTransition();
        break;
    case STEP_END:
        endPipeExit();
        powerupScaleOffset = 0;
        break;
    default:
        startPipeExit();
        if (Math::tick(transitionTimer) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                spawnDefault();
        }
        break;
    }
    return true;
}

void Player::beginExitPipeLeftTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    direction = LEFT;
    rotation.y = getDirectionalRotation(direction);
    position.z = PIPE_LAYER;
}

bool Player::crawlPipeRightTransitState(void* arg)
{
    enum { WALKS_IN = 1, GOES_THROUGH };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginSidePipe();
        Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        break;
    case STEP_END:
        powerupScaleOffset = 0;
        break;
    case WALKS_IN:
        if (smoothRotationY(getDirectionalRotation(direction), 10) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                beginCrawl();
        }
        break;
    case GOES_THROUGH:
        updateCrawl();
        break;
    }
    return true;
}

bool Player::enterPipeRightTransitState(void* arg)
{
    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginSidePipe();
        Stage::cameraHeld[linkedPlayerID] = true;
        break;
    case STEP_END:
        powerupScaleOffset = 0;
        break;
    default:
        if (smoothRotationY(getDirectionalRotation(direction), 10) == 0) {
            updateAnimation();
            if (transitAdjustPipePositionX(PIPE_SPEED))
                transitEntranceWarp(ENTRANCE_PIPE_LEFT);
        }
        break;
    }
    return true;
}

bool Player::exitPipeDownTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        fx32 height;
        switch (currentPowerup) {
        case POWERUP_SMALL:
            height = FX32(20);
            break;
        case POWERUP_MINI:
            height = FX32(12);
            break;
        default:
            height = constants->bodyHeight;
            break;
        }
        beginPipeExit((u32)arg, 0, -height);
        beginExitPipeDownTransition();
        beginTransition();
        break;
    }
    case STEP_END:
        endPipeExit();
        break;
    default:
        startPipeExit();
        if (Math::tick(transitionTimer) == 0 && transitAdjustPipePositionY(PIPE_SPEED, 0))
            spawnDefault();
        break;
    }
    return true;
}

void Player::beginExitPipeDownTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    position.y += FX32(2);
    position.z = PIPE_LAYER;
}

bool Player::crawlPipeUpTransitState(void* arg)
{
    enum { WALKS_TO_MIDDLE = 1, GOES_IN, GOES_THROUGH };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginVerticalPipe();
        Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        break;
    case WALKS_TO_MIDDLE:
        if (transitAdjustPipePositionX(PIPE_ALIGN_SPEED, pipeTargetY))
            transitionStateStep++;
        break;
    case GOES_IN:
        if (transitAdjustPipePositionY(PIPE_SPEED, 0))
            beginCrawl();
        break;
    case GOES_THROUGH:
        updateCrawl();
        break;
    }
    return true;
}

bool Player::enterPipeUpTransitState(void* arg)
{
    enum { WALKS_TO_MIDDLE = 1 };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginVerticalPipe();
        Stage::cameraHeld[linkedPlayerID] = true;
        break;
    case STEP_END:
        break;
    case WALKS_TO_MIDDLE:
        if (transitAdjustPipePositionX(PIPE_ALIGN_SPEED, pipeTargetY))
            transitionStateStep++;
        break;
    default:
        if (transitAdjustPipePositionY(PIPE_SPEED, FX32(2)))
            transitEntranceWarp(ENTRANCE_PIPE_DOWN);
        break;
    }
    return true;
}

bool Player::exitPipeUpTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        beginPipeExit((u32)arg, 0, isMiniExit((u32)arg) ? FX32(16) : FX32(32));
        beginExitPipeUpTransition();
        beginTransition();
        break;
    case STEP_END:
        endPipeExit();
        break;
    default:
        startPipeExit();
        if (Math::tick(transitionTimer) == 0 && transitAdjustPipePositionY(PIPE_SPEED, 0))
            spawnDefault();
        break;
    }
    return true;
}

void Player::beginExitPipeUpTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    position.z = PIPE_LAYER;
    position.y -= FX32(2);
}

// arg: with 1 it goes only half as deep; nothing passes that.
bool Player::crawlPipeDownTransitState(void* arg)
{
    enum { WALKS_TO_MIDDLE = 1, GOES_IN, GOES_THROUGH };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginVerticalPipe();
        Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        pipeTargetX = (u32)arg == 1 ? -FX32(18) : -FX32(34);        // how deep
        break;
    case WALKS_TO_MIDDLE:
        if (transitAdjustPipePositionX(PIPE_ALIGN_SPEED, pipeTargetY))
            transitionStateStep++;
        break;
    case GOES_IN:
        if (transitAdjustPipePositionY(PIPE_SPEED, pipeTargetX))
            beginCrawl();
        break;
    case GOES_THROUGH:
        updateCrawl();
        break;
    }
    return true;
}

bool Player::enterPipeDownTransitState(void* arg)
{
    enum { WALKS_TO_MIDDLE = 1 };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        beginVerticalPipe();
        Stage::cameraHeld[linkedPlayerID] = true;
        break;
    case STEP_END:
        break;
    case WALKS_TO_MIDDLE:
        if (transitAdjustPipePositionX(PIPE_ALIGN_SPEED, pipeTargetY))
            transitionStateStep++;
        break;
    default:
        if (transitAdjustPipePositionY(PIPE_SPEED, -FX32(2)))
            transitEntranceWarp(ENTRANCE_PIPE_UP);
        break;
    }
    return true;
}

// At the other end of a connected pipe.
void Player::transitPipeExit(PipeType type)
{
    transitIdle(false);
    switch (type) {
    case PIPE_DOWN:
        switchTransitionState(&Player::exitPipeDownTransitState, (void*)PIPE_EXIT_CONNECTED);
        break;
    case PIPE_RIGHT:
        switchTransitionState(&Player::exitPipeRightTransitState, (void*)PIPE_EXIT_CONNECTED);
        break;
    case PIPE_UP:
        switchTransitionState(&Player::exitPipeUpTransitState, (void*)PIPE_EXIT_CONNECTED);
        break;
    default:
        switchTransitionState(&Player::exitPipeLeftTransitState, (void*)PIPE_EXIT_CONNECTED);
        break;
    }
}
