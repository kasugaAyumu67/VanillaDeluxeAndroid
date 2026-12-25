// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageScene.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"

// How the player loses a life: a pose in front of everything, then up and down out of the picture.

#define IN_FRONT FX32(384)                          // z

enum DeathStep { DEATH_BEGINS = 1, DEATH_POSES, DEATH_WAITS };

const u32 Player::lavaDamageSFXs[2] = { SFX_BURN_MARIO, SFX_BURN_LUIGI };

// True once it is over.
bool Player::deathUpdateFlight()
{
    if (velocity.y > FX32(2.5))
        accelV = FX32(-0.0625);
    else if (velocity.y > FX32(0.5))
        accelV = FX32(-0.25);
    else if (velocity.y > FX32(-0.5))
        accelV = FX32(-0.046875);
    else
        accelV = FX32(-0.34375);
    position.y += velocity.y;
    updateVerticalVelocityClamped();
    return Math::tick(transitStepTimer) == 0;
}

void Player::deathBeginFlight(bool burning)
{
    if (burning == true) {
        setAnimation(ANIM_BURNING_JUMP, false, FRAME_RESTART, FX32(0.5), 0);
        velocity = Vec3(0, FX32(3.25), 0);
        targetVelV = FX32(-4);
    } else if (position.y + FX32(32) <= liquidY) {
        setAnimation(ANIM_SWIM_DEAD, false, FRAME_RESTART, FX32(1), 0);
        velocity = Vec3(0, FX32(3), 0);
        targetVelV = FX32(-1);
    } else {
        setAnimation(ANIM_DEAD, false, FRAME_RESTART, FX32(1.5), 0);
        velocity = Vec3(0, FX32(3.25), 0);
        targetVelV = FX32(-4);
    }
    model.flags |= PlayerModel::RENDER_DEAD_HEAD;
    accelV = FX32(-0.125);
    transitStepTimer = 77;
}

bool Player::deathPoseCompleted()
{
    return true;
}

void Player::deathBeginDeadPose()
{
    setAnimation(ANIM_DEAD_POSE, false, FRAME_RESTART, FX32(1), 0);
    velH = 0;
    rotation = Vec3s(0, 0, 0);
    position.y += FX32(2);
    position.z = IN_FRONT;
    model.flags |= PlayerModel::RENDER_DEAD_HEAD;
    targetVelV = 0;
    velocity = Vec3(0, 0, 0);
    accelV = 0;
}

inline void Player::updateDeathFlight()
{
    if (deathUpdateFlight())
        endDeathTransition();
}

// It fell out of the picture.
bool Player::pitDeathTransitState(void* arg)
{
    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        beginTransition();
        accelV = 0;
        velH = 0;
        externalForce = Vec3(0, 0, 0);
        velocity.y = 0;
        rotation.y = 0;
        position.z = IN_FRONT;
        fx32 bottom = -(Stage::cameraY[linkedPlayerID] + Stage::cameraHeight[linkedPlayerID]);
        Vec3 place(position.x, bottom, position.z);
        playSFXUnique(SFX_PLAYER_DOWN, &place);
        playDeathMusic(BGM_DOWN);
        beginDeathTransition();
        transitionTimer = 120;
        subActionFlag |= SUB_ACTION_INVISIBLE;
        visibleFlag = false;
        break;
    }

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        break;

    default:
        tryTransitVersusComplete();
        if (Math::tick(transitionTimer) == 0)
            endDeathTransition();
        updateAnimation();
        break;
    }
    return true;
}

// A mega player shrinks first.
bool Player::poisonDeathTransitState(void* arg)
{
    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        if (isMega())
            transitMegaShrink();
        break;

    case STEP_END:
        model.flags &= ~PlayerModel::RENDER_DEAD_HEAD;
        break;

    default:
        tryTransitVersusComplete();
        switch (transitionStateStep) {
        case DEATH_BEGINS:
            if (!updatePowerupState()) {
                transitionStateStep++;
                deathBeginDeadPose();
                playSFXUnique(SFX_PLAYER_DOWN, &position);
                stopLocalBGM(0);
                beginDeathTransition();
            }
            break;
        case DEATH_POSES:
            if (deathPoseCompleted()) {
                transitionStateStep++;
                transitStepTimer = 30;
                playDeathMusic(BGM_DOWN);
            }
            break;
        case DEATH_WAITS:
            if (transitStepCompleted()) {
                transitionStateStep++;
                deathBeginFlight(false);
            }
            break;
        default:
            updateDeathFlight();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::lavaDeathTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        if (isMega())
            transitMegaShrink();
        break;

    case STEP_END:
        model.flags &= ~PlayerModel::RENDER_DEAD_HEAD;
        break;

    default:
        tryTransitVersusComplete();
        switch (transitionStateStep) {
        case DEATH_BEGINS:
            if (!updatePowerupState()) {
                transitionStateStep++;
                deathBeginDeadPose();
                playSFXUnique(SFX_PLAYER_DOWN, &position);
                playDeathMusic(BGM_DOWN);
                beginDeathTransition();
            }
            break;
        case DEATH_POSES:
            if (deathPoseCompleted()) {
                transitionStateStep++;
                transitStepTimer = 30;
            }
            break;
        case DEATH_WAITS:
            if (transitStepCompleted()) {
                transitionStateStep++;
                model.flags &= ~PlayerModel::RENDER_DEAD_HEAD;
                deathBeginFlight(true);
                playSFXUnique(lavaDamageSFXs[characterID], &position);
                rotation.y = getDirectionalRotation(direction);
            }
            break;
        default:
            updateDeathFlight();
            updateLavaFireParticles();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::standardDeathTransitState(void* arg)
{
    enum { POSES = 1, WAITS };

    disableTransitParticles();
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        deathArg = arg != NULL;
        deathBeginDeadPose();
        stopSFX(cannonSFXs[characterID]);
        playSFXUnique(SFX_PLAYER_DOWN, &position);
        stopLocalBGM(0);
        beginDeathTransition();
        break;

    case STEP_END:
        model.flags &= ~PlayerModel::RENDER_DEAD_HEAD;
        break;

    default:
        tryTransitVersusComplete();
        switch (transitionStateStep) {
        case POSES:
            if (deathPoseCompleted()) {
                transitionStateStep++;
                transitStepTimer = 30;
                playDeathMusic(BGM_DOWN);
            }
            break;
        case WAITS:
            if (transitStepCompleted()) {
                transitionStateStep++;
                deathBeginFlight(false);
            }
            break;
        default:
            updateDeathFlight();
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::beginDeathTransition()
{
    s8 playerID = linkedPlayerID;
    Stage::clockStops |= Stage::CLOCK_PLAYER_DIED;
    Stage::cameraFrozen[playerID] = true;
    Game::setPlayerDead(playerID, true);
    constrainedMovement = CONSTRAINED_DAMAGED;
    Game::setMegaTimer(linkedPlayerID, 0);
    Game::playerStarmanTimer[linkedPlayerID] = 0;
    Game::playerMiniShockedTimer[linkedPlayerID] = 0;
    restoreTextures();
    disableStarmanState();
    visibleFlag = true;
    freezeStage();
    SND::requestsPaused[playerID] = true;
    if (Game::getPlayerLives(playerID) > 1)
        Stage::dropBattleStars(*this, true, false);
    currentPowerup = POWERUP_SMALL;
}
