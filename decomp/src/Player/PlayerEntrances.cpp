// ov010
#include "Actors/Item.hpp"
#include "Actors/VSPipe.hpp"
#include "Game/Entrance.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SND.hpp"

// Transitions of a player that comes in by a vine, with a jump or out of the pipe of Mario vs. Luigi, and of the
// warp zone.

bool Player::vineTransitState(void* arg)
{
    enum { WAITS = 1, CLIMBS };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        setAnimation(ANIM_VINE_CLIMB, false, FRAME_RESTART, FX32(1.5), 0);
        transitStepTimer = 60;
        beginVineTransition();
        Item::spawnEntranceVine(position);
        beginTransition();
        return true;

    case STEP_END:
        Stage::stageLayout->releaseCamera(linkedPlayerID);
        return true;

    case WAITS:
        if (transitStepCompleted()) {
            transitionStateStep++;
            transitStepTimer = 95;
            velocity.y = FX32(1);
        }
        break;

    case CLIMBS:
        playClimbStepSFX(CollisionMgr::CLIMBABLE_VINE);
        position.y += velocity.y;
        collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        if (transitStepCompleted()) {
            endVineTransition();
            return true;
        }
        break;
    }
    updateAnimation();
    return true;
}

void Player::beginVineTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    direction = RIGHT;
    rotation.y = -0x8000;
}

bool Player::jumpTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        transitSpawnJump();
        damageCooldown = ENTRANCE_DAMAGE_COOLDOWN;
        beginJumpTransition();
        beginTransition();
        break;
    case STEP_END:
        break;
    default:
        if (transitUpdateJump(false))
            endJumpTransition();
        else
            updateAnimation();
        break;
    }
    return true;
}

void Player::beginJumpTransition()
{
    subActionFlag &= ~SUB_ACTION_INVISIBLE;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    direction = RIGHT;
    rotation.y = getDirectionalRotation(direction);
}

bool Player::warpZoneTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        velH = 0;
        targetVelH = 0;
        velocity = Vec3(0, 0, 0);
        beginTransition();
        freezeStage();
        break;
    case STEP_END:
        break;
    default:
        transitEntranceWarp(ENTRANCE_NORMAL);
        break;
    }
    return true;
}

bool Player::vsPipeTransitState(void* arg)
{
    enum { WAITS_FOR_PIPE = 1, COMES_OUT };

    s8 playerID = linkedPlayerID;
    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        entrancePosition = Vec3(position.x, position.y + FX32(48), position.z);
        beginVSPipeTransition();
        beginTransition();
        Vec3 place(position);
        place.z = 0;
        Actor::spawnActor(VSPipe::OBJECT_ID, 0, &place, NULL, NULL, &playerID);
        position.y += FX32(8);
        Game::setPlayerVSPipeState(playerID, Game::PIPE_RISING);
        break;
    }

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        break;

    default:
        if (transitionFlag & TRANSITION_MATCH_LOST)
            return true;
        if (transitionStateStep == WAITS_FOR_PIPE) {
            if (Game::getPlayerVSPipeState(playerID) == Game::PIPE_RISEN) {
                subActionFlag &= ~SUB_ACTION_INVISIBLE;
                playSFXUnique(SFX_CHANGE_SMALL, &position);
                transitionStateStep++;
            }
        } else if (transitionStateStep == COMES_OUT) {
            if (transitAdjustPipePositionY(FX32(0.75), 0)) {
                spawnDefault();
                Game::setPlayerVSPipeState(playerID, Game::PIPE_PLAYER_OUT);
                if (playerID == (s32)Game::localPlayerID)
                    SND::playStageBGM(Entrance::getSpawnMusic(playerID));
            }
        }
        break;
    }
    return true;
}

void Player::beginVSPipeTransition()
{
    subActionFlag |= SUB_ACTION_INVISIBLE;
    visibleFlag = false;
    physicsFlag |= PHYSICS_ENTRANCE_OUT;
    perspectiveScale = FX32(1);
    velocity = Vec3(0, 0, 0);
    velH = 0;
    position.z = -FX32(128);
}
