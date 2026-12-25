// ov011
#include "Player/PlayerBase.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Save.hpp"

#define MEGA_DURATION 840
#define MINI_SHOCK_DURATION 360

#define MINI_JUMP_FACTOR FX32(0.8125)
#define HEAD_TOP FX32(8)                    // above the middle of the face, at a scale of 1

// How far something can move the player in one frame.
#define WARP_LIMIT FX32(4)
#define PUSH_LIMIT FX32(15)

PlayerHeight PlayerBase::getHeight() const
{
    if (scale.y < FX32(0.675))
        return HEIGHT_MINI;
    if (scale.y < FX32(1.35))
        return HEIGHT_SMALL;
    if (scale.y < FX32(2))
        return HEIGHT_SUPER;
    return HEIGHT_MEGA;
}

fx32 PlayerBase::processJumpVelocity(fx32 velocity) const
{
    if (isMini())
        return FX_Mul(velocity, MINI_JUMP_FACTOR);
    return velocity;
}

void PlayerBase::setPosition2D(const Vec3& position)
{
    this->position.x = position.x;
    this->position.y = position.y;
}

void PlayerBase::setLinkedActor(StageActor* actor)
{
    linkedActor = actor;
    if (linkedActor == NULL || linkedActor->actorType == ACTOR_PLAYER)
        return;
    linkedActor->linkPlayer(linkedPlayerID);
}

bool PlayerBase::onDefeated()
{
    if (defeatedFlag)
        return false;
    s8 playerID = linkedPlayerID;
    s32 lives = Game::losePlayerLife(playerID);
    defeatedFlag = true;
    Game::addPlayerDeath(playerID);
    if (!Scene::softResetting)
        Game::fader.fadeMaskShape[linkedPlayerID] = FadeMask::BOWSER;
    if (Game::isVS())
        return lives != 0;
    if (lives != 0) {
        Stage::exitLevel(Stage::EXIT_NONE);
    } else {
        Save::onGameOver(Save::optionSave.activeSlot, &Save::mainSave);
        Stage::switchScene(SCENE_GAME_OVER, 0);
    }
    return false;
}

void PlayerBase::followCamera(s32 playerID)
{
    Vec3 focus;
    Vec2 target;
    switch (cameraMode) {
    case CAMERA_FOLLOWS:
        focus = position;
        break;
    case CAMERA_SPIN_X:
        focus = Stage::cameraFocus[playerID];
        focus.y = position.y;
        focus.z = position.z;
        target.x = spinState.position.x;
        Math::lerpFx32(focus.x, target.x, FX32(0.125), FX32(6), FX32(1));
        break;
    case CAMERA_SPIN:
        focus = Stage::cameraFocus[playerID];
        focus.z = position.z;
        target.x = spinState.position.x;
        target.y = spinState.position.y;
        Math::lerpFx32(focus.x, target.x, FX32(0.125), FX32(6), FX32(1));
        Math::lerpFx32(focus.y, target.y, FX32(0.125), FX32(6), FX32(1));
        break;
    case CAMERA_STAYS:
        focus = Stage::cameraFocus[playerID];
        break;
    case CAMERA_CATCHES_UP_Y:
        focus = Stage::cameraFocus[playerID];
        target.y = position.y;
        focus.x = position.x;
        focus.z = position.z;
        if (Math::lerpFx32(focus.y, target.y, FX32(0.125), FX32(8), FX32(1)) == 0)
            cameraMode = CAMERA_FOLLOWS;
        break;
    case CAMERA_CATCHES_UP_FAST: {
        focus = Stage::cameraFocus[playerID];
        focus.z = position.z;
        target.x = position.x;
        target.y = position.y;
        fx32 leftX = Math::lerpFx32(focus.x, target.x, FX32(0.5), FX32(8), FX32(2));
        fx32 leftY = Math::lerpFx32(focus.y, target.y, FX32(0.5), FX32(8), FX32(2));
        if (leftX == 0 && leftY == 0)
            cameraMode = CAMERA_FOLLOWS;
        break;
    }
    case CAMERA_CATCHES_UP:
    default: {
        focus = Stage::cameraFocus[playerID];
        focus.z = position.z;
        target.x = position.x;
        target.y = position.y;
        fx32 leftX = Math::lerpFx32(focus.x, target.x, FX32(0.125), FX32(8), FX32(1));
        fx32 leftY = Math::lerpFx32(focus.y, target.y, FX32(0.125), FX32(8), FX32(1));
        if (leftX == 0 && leftY == 0)
            cameraMode = CAMERA_FOLLOWS;
        break;
    }
    }
    Stage::cameraFocus[playerID] = focus;
    Stage::cameraSpeed[playerID] = velocity;
    Stage::cameraActorsFrozen[playerID] = Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY;
}

void PlayerBase::disableInvincibility()
{
    if (!(subActionFlag & SUB_ACTION_INVINCIBLE))
        return;
    subActionFlag &= ~SUB_ACTION_INVINCIBLE;
    SND::stopRequestedBGM(invincibleMusicID);
}

void PlayerBase::enableInvincibility(s32 bgmID)
{
    if (!isLocal())
        return;
    if (Game::isVS() && bgmID == BGM_HUGE)
        return;
    subActionFlag |= SUB_ACTION_INVINCIBLE;
    SND::requestSpecialBGM(bgmID);
    invincibleMusicID = bgmID;
}

void PlayerBase::stopLocalBGM(s32 frames) const
{
    if (isLocal())
        stopBGM(frames);
}

void PlayerBase::stopBGM(s32 frames) const
{
    SND::Internal::resumeSeq(frames, 30);
    SND::stopBGM(frames);
}

void PlayerBase::stopSFX(s32 sfxID) const
{
    SND::stopSFX(sfxID);
}

bool PlayerBase::playSFXUnique(s32 sfxID, const Vec3* position, s32 arg) const
{
    return SND::playSFXUnique(sfxID, position, arg);
}

bool PlayerBase::playSFXUnique(s32 sfxID, const Vec3* position) const
{
    return SND::playSFXUnique(sfxID, position);
}

bool PlayerBase::playSFXContinuous(s32 sfxID, const Vec3* position, s32 arg) const
{
    return SND::playSFXContinuous(sfxID, position, arg);
}

bool PlayerBase::playSFXContinuous(s32 sfxID, const Vec3* position) const
{
    return SND::playSFXContinuous(sfxID, position);
}

void PlayerBase::applyStarman(u16 timer)
{
    if (isMega())
        return;
    Game::playerStarmanTimer[linkedPlayerID] = timer;
    enableInvincibility(BGM_MUTEKI);
    enableStarmanState();
}

void PlayerBase::endTransition()
{
    Stage::busyFlags &= ~Stage::BUSY_TRANSITION;
    Stage::clockStops &= ~Stage::CLOCK_TRANSITION;
    transitioningFlag = false;
    activeCollider.collisionState &= ~ActiveCollider::DISABLED;
}

void PlayerBase::beginTransition()
{
    Stage::busyFlags |= Stage::BUSY_TRANSITION;
    Stage::clockStops |= Stage::CLOCK_TRANSITION;
    transitioningFlag = true;
    activeCollider.collisionState |= ActiveCollider::DISABLED;
}

void PlayerBase::restoreTextures()
{
    if (!(physicsFlag & PHYSICS_TEXTURES_OFF))
        return;
    physicsFlag &= ~PHYSICS_TEXTURES_OFF;
    model.restoreTextures();
}

void PlayerBase::disableStarmanState()
{
    if (physicsFlag & PHYSICS_STARMAN)
        physicsFlag &= ~PHYSICS_STARMAN;
}

void PlayerBase::enableStarmanState()
{
    physicsFlag |= PHYSICS_STARMAN;
}

void PlayerBase::powerupDummy()
{
}

bool PlayerBase::requestPowerupSwitch(PowerupState powerup)
{
    if (constrainedMovement == CONSTRAINED_DAMAGED || runtimePowerup == powerup)
        return false;
    runtimePowerup = powerup;
    return currentPowerup != runtimePowerup;
}

// Only what is better than what the player has, except for small and mini.
bool PlayerBase::applyPowerup(PowerupState powerup)
{
    if (isMega())
        return false;
    switch (powerup) {
    case POWERUP_SMALL:
        return requestPowerupSwitch(powerup);
    case POWERUP_SUPER:
        if (currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_MINI)
            return requestPowerupSwitch(powerup);
        break;
    case POWERUP_MINI:
        if (currentPowerup != POWERUP_MINI)
            return requestPowerupSwitch(powerup);
        break;
    case POWERUP_SHELL:
        if (currentPowerup != POWERUP_SHELL)
            return requestPowerupSwitch(powerup);
        break;
    case POWERUP_FIRE:
        if (currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_SUPER || currentPowerup == POWERUP_MINI)
            return requestPowerupSwitch(powerup);
        break;
    case POWERUP_MEGA:
    default:
        return requestPowerupSwitch(powerup);
    }
    return false;
}

void PlayerBase::startPowerupTimer()
{
    switch (currentPowerup) {
    case POWERUP_MEGA:
        Game::setMegaTimer(linkedPlayerID, MEGA_DURATION);
        Game::playerMiniShockedTimer[linkedPlayerID] = 0;
        Game::setMegaDestructionScore(linkedPlayerID, 0);
        break;
    case POWERUP_MINI:
        Game::setMegaTimer(linkedPlayerID, 0);
        Game::playerMiniShockedTimer[linkedPlayerID] = MINI_SHOCK_DURATION;
        playSFXUnique(SFX_CHANGE_MINI, &position);
        break;
    default:
        Game::setMegaTimer(linkedPlayerID, 0);
        Game::playerMiniShockedTimer[linkedPlayerID] = 0;
        break;
    }
}

bool PlayerBase::getHigherJump() const
{
    return higherJumpFlag == 1;
}

PlayerShellState PlayerBase::getShellState() const
{
    if (!(actionFlag & ACTION_IN_SHELL))
        return SHELL_NONE;
    return targetVelH != 0 ? SHELL_SLIDING : SHELL_IDLE;
}

void PlayerBase::endParalysis()
{
    physicsFlag &= ~PHYSICS_PARALYZED;
}

Vec3 PlayerBase::getHeadPosition() const
{
    const MtxFx43& face = model.nodeTransforms.face;
    Vec3 head(face.m[3][0], face.m[3][1], face.m[3][2]);
    head.y += FX_Mul(modelScale, HEAD_TOP);
    return head;
}

bool PlayerBase::safeVerticalWarp(fx32 distance)
{
    if (distance < 0) {
        if (!(collisionFlag & TOUCHES_GROUND)) {
            position.y += distance;
            return true;
        }
    } else if (distance > 0) {
        if (!(collisionFlag & TOUCHES_CEILING)) {
            position.y += distance;
            return true;
        }
    }
    return false;
}

bool PlayerBase::safeHorizontalWarp(fx32 distance)
{
    if (constrainedMovement == CONSTRAINED_POLE)
        return false;
    if (distance < 0) {
        if (!(collisionFlag & TOUCHES_WALL_LEFT)) {
            position.x += distance;
            collisionMgr.updateSideSensors(&distance, (CollisionMgr::SensorFlags)0);
            return true;
        }
    } else if (distance > 0) {
        if (!(collisionFlag & TOUCHES_WALL_RIGHT)) {
            position.x += distance;
            collisionMgr.updateSideSensors(&distance, (CollisionMgr::SensorFlags)0);
            return true;
        }
    }
    return false;
}

bool PlayerBase::pushingHorizontalWarp(fx32 distance)
{
    if (distance < 0) {
        actionFlag |= ACTION_PUSHED_LEFT;
        if (distance < -PUSH_LIMIT)
            distance = -PUSH_LIMIT;
    } else if (distance > 0) {
        actionFlag |= ACTION_PUSHED_RIGHT;
        if (distance > PUSH_LIMIT)
            distance = PUSH_LIMIT;
    }
    return safeHorizontalWarp(distance);
}

bool PlayerBase::limitedHorizontalWarp(fx32 distance)
{
    if (distance < -WARP_LIMIT)
        distance = -WARP_LIMIT;
    else if (distance > WARP_LIMIT)
        distance = WARP_LIMIT;
    return safeHorizontalWarp(distance);
}

void PlayerBase::removeLinkedActor(StageActor& actor)
{
    subActionFlag &= ~SUB_ACTION_CARRYING;
    if (linkedActor == &actor)
        setLinkedActor(NULL);
}

bool PlayerBase::doBouncyBricksJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!doJump(force, duration, playSFX, noConsecutive, variation))
        return false;
    actionFlag |= ACTION_BOUNCY_BRICKS_JUMP;
    return true;
}

bool PlayerBase::doWaterTallJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!doJump(force, duration, playSFX, noConsecutive, variation))
        return false;
    physicsFlag |= PHYSICS_WATER_TALL_JUMP;
    return true;
}

bool PlayerBase::doTallJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!doJump(force, duration, playSFX, noConsecutive, variation))
        return false;
    physicsFlag |= PHYSICS_TALL_JUMP;
    return true;
}

void PlayerBase::spawnSnowParticles() const
{
    Particle::Handler::createParticle(0xAA, position);
    Particle::Handler::createParticle(0xAB, position);
}

void PlayerBase::onOneUpCollected()
{
}

Vec3 PlayerBase::getTopSensorPosition()
{
    return position;
}
