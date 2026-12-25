// ov010
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"

// The transition state is what happens to a player that its keys don't move: doors, pipes, cutscenes, the flagpole.
// It is switched here. While there is no transition it is the default one, which looks for reasons to start one.

#define PIPE_PUSH_TIME 10

inline void Player::countHorizontalKeys()
{
    if (rightKeyHeld()) {
        rightHeldTimer++;
        if (rightHeldTimer > PIPE_PUSH_TIME)
            rightHeldTimer = PIPE_PUSH_TIME;
    } else {
        rightHeldTimer = 0;
    }
    if (leftKeyHeld()) {
        leftHeldTimer++;
        if (leftHeldTimer > PIPE_PUSH_TIME)
            leftHeldTimer = PIPE_PUSH_TIME;
    } else {
        leftHeldTimer = 0;
    }
}

// Into the pipe that pipeType tells of, if there is one: enter leaves for another entrance, crawl for a connected pipe.
inline bool Player::tryTransitPipe(StateFunction enter, StateFunction crawl)
{
    switch (pipeType & USE_TYPE_MASK) {
    case USE_REGULAR:
        switchTransitionState(enter, NULL);
        return true;
    case USE_CONNECTED_PIPE:
        switchTransitionState(crawl, NULL);
        return true;
    }
    return false;
}

inline bool Player::tryTransitDoor()
{
    if (!getGroundPoundCancelKeyHeldEx() || !(lastCollisionFlag & TOUCHES_GROUND) || position.y & 0xF000)
        return false;
    u32 door = collisionMgr.accessDoor(entrancePosition);
    entrancePosition.y &= ~0xFFF;
    if (physicsFlag & PHYSICS_NO_DOORS || door == CollisionMgr::DOOR_NONE)
        return false;
    switchTransitionState(&Player::enterDoorTransitState, (void*)(door - 1));
    return true;
}

bool Player::defaultTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        pipeExitTimer = 8;
        pipeLockTimer = 15;
        endTransition();
        unfreezeStage();
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        Stage::onPlayerCameIn();
        return false;
    case STEP_END:
        riddenCloudGUID = 0;
        physicsFlag &= ~PHYSICS_IGNORE_HORIZONTAL_KEYS;
        return false;
    }

    Math::tick(pipeLockTimer);
    if (collisionFlag & TOUCHES_GROUND)
        countHorizontalKeys();
    if (pipeExitTimer != 0) {
        pipeExitTimer--;
        return false;
    }
    if (transitioningFlag)
        return false;
    if (updateTimesUpTransitions())
        return true;
    if (Game::isVS()) {
        if (tryTransitVersusComplete())
            return true;
        if (tryTransitVersusDummy())
            return true;
    }
    if (powerupSwitchStep != SWITCH_NONE || constrainedMovement == CONSTRAINED_SHOCKED
        || constrainedMovement == CONSTRAINED_TORNADO)
        return false;

    if (actionFlag & ACTION_FLAGPOLE_GRAB) {
        tryReleaseHeldActor();
        switchTransitionState(&Player::flagpoleTransitState, NULL);
        return true;
    }
    if (actionFlag & ACTION_BOWSER_JR_BEATEN) {
        if (collisionFlag & TOUCHES_GROUND && !(collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND))
            && damageTileFlags == 0) {
            switchTransitionState(&Player::bowserJrVictoryTransitState, NULL);
            return true;
        }
        return false;
    }
    if (physicsFlag & PHYSICS_BOSS_DEFEATED) {
        subActionFlag |= SUB_ACTION_RELEASE_KEYS;
        velH = 0;
        targetVelH = 0;
        if (velocity.y > 0)
            velocity.y = 0;
        if (!(collisionFlag & TOUCHES_GROUND))
            return false;
        switchTransitionState(&Player::bossVictoryTransitState, NULL);
        return true;
    }

    if (!canAccessPipe())
        return false;
    if (downKeyHeld()) {
        pipeType = collisionMgr.accessPipeUp(&entrancePosition);
        if (tryTransitPipe(&Player::enterPipeDownTransitState, &Player::crawlPipeDownTransitState))
            return true;
    }
    if (upKeyHeld()) {
        pipeType = collisionMgr.accessPipeDown(entrancePosition);
        if (tryTransitPipe(&Player::enterPipeUpTransitState, &Player::crawlPipeUpTransitState))
            return true;
    }
    if (!(collisionFlag & TOUCHES_GROUND))
        return false;
    if (rightHeldTimer >= PIPE_PUSH_TIME && direction == RIGHT) {
        pipeType = collisionMgr.accessPipeSides(entrancePosition, direction);
        if (tryTransitPipe(&Player::enterPipeRightTransitState, &Player::crawlPipeRightTransitState))
            return true;
    }
    if (leftHeldTimer >= PIPE_PUSH_TIME && direction == LEFT) {
        pipeType = collisionMgr.accessPipeSides(entrancePosition, direction);
        if (tryTransitPipe(&Player::enterPipeLeftTransitState, &Player::crawlPipeLeftTransitState))
            return true;
    }
    return tryTransitDoor();
}

// Mega Mario is over at once.
void Player::transitMegaShrink()
{
    Game::playerMegaTimer[linkedPlayerID] = 0;
    diffuse.set(GFX::diffuseColor);
    ambient.set(GFX::ambientColor);
    requestPowerupSwitch(POWERUP_SUPER);
    updatePowerupState();
}

bool Player::tryTransitVersusDummy()
{
    if (!(transitionFlag & TRANSITION_MATCH_LOST))
        return false;
    switchTransitionState(&Player::versusDummyTransitState, NULL);
    return true;
}

bool Player::tryTransitVersusComplete()
{
    if (!(physicsFlag & PHYSICS_MATCH_WON))
        return false;
    tryReleaseHeldActor();
    switchMainState(&Player::idleState, NULL);
    switchTransitionState(&Player::versusCompleteTransitState, NULL);
    return true;
}

bool Player::updateTransitionState(void* arg)
{
    if (!isSet(transitionState))
        switchTransitionState(&Player::defaultTransitState, NULL);
    return (this->*transitionState)(arg);
}

// As switchMainState(), except that there always is one to call.
bool Player::switchTransitionState(StateFunction function, void* arg)
{
    if (transitionState == function)
        return true;
    if (isSet(transitionState)) {
        transitionStateStep = STEP_END;
        (this->*transitionState)(arg);
    }
    beginTransition();
    transitionState = function;
    transitionStateStep = STEP_BEGIN;
    (this->*transitionState)(arg);
    return true;
}

// Back to a player that moves on its own. The main state is taken away first, so that the next one begins in any case.
void Player::endVineTransition()
{
    tryUpdateCollision(false);
    position.z = 0;
    switchMainState(NULL, NULL);
    switchTransitionState(&Player::defaultTransitState, NULL);
    switchMainState(&Player::climbState, (void*)true);    // on the vine already
}

void Player::endJumpTransition()
{
    tryUpdateCollision(false);
    position.z = 0;
    switchMainState(NULL, NULL);
    switchTransitionState(&Player::defaultTransitState, NULL);
    switchMainState(&Player::jumpState, NULL);
}

void Player::spawnFalling()
{
    tryUpdateCollision(false);
    position.z = 0;
    switchMainState(NULL, NULL);
    switchTransitionState(&Player::defaultTransitState, NULL);
    doJump(0, 0, true, false, 0);
}

void Player::spawnDefault()
{
    position.z = 0;
    switchMainState(NULL, NULL);
    transitIdle(false);
    switchTransitionState(&Player::defaultTransitState, NULL);
    tryUpdateCollision(false);
}

void Player::updateTransitCollision()
{
    updateLiquidCollision();
    lastCollisionFlag = collisionFlag;
    lastEnvironmentFlag = environmentFlag;
    lastBottomTileType = bottomTileType;
}

// For the other player.
void Player::signalFlagpoleWait()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::players[i];
        if (player != NULL && linkedPlayerID != player->linkedPlayerID)
            player->transitFlagpoleWait();
    }
}

void Player::transitFlagpoleWait()
{
    switchTransitionState(&Player::flagpoleWaitTransitState, NULL);
}

void Player::transitVictory()
{
    transitIdle(false);
    switchTransitionState(&Player::unusedVictoryTransitState, NULL);
}

void Player::transitTurntable()
{
    transitIdle(false);
    switchTransitionState(&Player::turntableTransitState, NULL);
}

void Player::transitTurntableTurn()
{
    transitIdle(false);
    switchTransitionState(&Player::turntableTurnTransitState, NULL);
}

void Player::transitWorldCannon(const ShootCannonArg* arg)
{
    transitIdle(false);
    switchTransitionState(&Player::shootWorldCannonTransitState, (void*)arg);
}

void Player::tryLeaveTransition()
{
    if (transitionState == &Player::defaultTransitState)
        return;
    subActionFlag &= ~SUB_ACTION_RELEASE_KEYS;
    subActionFlag &= ~SUB_ACTION_TURNTABLE;
    subActionFlag &= ~SUB_ACTION_TURNTABLE_STANDING;
    switchTransitionState(&Player::defaultTransitState, NULL);
    tryUpdateCollision(false);
}

void Player::enterTransition(bool visible)
{
    switchTransitionState(&Player::inactiveTransitState, &visible);
}

void Player::beginBossDefeatCutscene()
{
    transitIdle(true);
    switchTransitionState(&Player::bossDefeatTransitState, NULL);
}

void Player::endCutscene()
{
    u32 doBlend = true;
    switchMainState(NULL, NULL);
    switchMainState(&Player::idleState, &doBlend);
    switchTransitionState(&Player::defaultTransitState, NULL);
}

void Player::beginCutscene(bool castleBoss)
{
    transitIdle(true);
    if (castleBoss)
        switchTransitionState(&Player::bossCutsceneTransitState, NULL);
    else
        switchTransitionState(&Player::cutsceneTransitState, NULL);
}

void Player::spawnVine()
{
    switchTransitionState(&Player::vineTransitState, NULL);
}

void Player::spawnJumping()
{
    switchTransitionState(&Player::jumpTransitState, NULL);
}

void Player::spawnVSPipe()
{
    transitIdle(false);
    switchTransitionState(&Player::vsPipeTransitState, NULL);
}

void Player::spawnDoor15()
{
    transitIdle(false);
    switchTransitionState(&Player::exitDoorTransitState, (void*)DOOR_BOSS);
}

void Player::spawnDoor14()
{
    transitIdle(false);
    switchTransitionState(&Player::exitDoorTransitState, (void*)DOOR_MINI);
}

void Player::spawnDoor()
{
    transitIdle(false);
    switchTransitionState(&Player::exitDoorTransitState, (void*)DOOR_STANDARD);
}

void Player::spawnMiniPipeRight()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeRightTransitState, (void*)PIPE_EXIT_MINI);
}

void Player::spawnMiniPipeLeft()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeLeftTransitState, (void*)PIPE_EXIT_MINI);
}

void Player::spawnMiniPipeDown()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeDownTransitState, (void*)PIPE_EXIT_MINI);
}

void Player::spawnMiniPipeUp()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeUpTransitState, (void*)PIPE_EXIT_MINI);
}

void Player::spawnPipeRight()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeRightTransitState, NULL);
}

void Player::spawnPipeLeft()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeLeftTransitState, NULL);
}

void Player::spawnPipeDown()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeDownTransitState, NULL);
}

void Player::spawnPipeUp()
{
    transitIdle(false);
    switchTransitionState(&Player::exitPipeUpTransitState, NULL);
}
