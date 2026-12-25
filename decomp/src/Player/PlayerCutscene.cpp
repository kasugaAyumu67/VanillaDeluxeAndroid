// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SND.hpp"

using Particle::Handler;

// What the transitions around a boss and at the end of a level have the player do, step by step.

#define CHASE_VELOCITY FX32(2)
#define WALK_VELOCITY FX32(1)
#define FULL_VOLUME 127

const u32 Player::winSFXs[2] = { SFX_VOICE_MARIO_WIN, SFX_VOICE_LUIGI_WIN };

inline void Player::stopMoving()
{
    accelV = 0;
    velH = 0;
    externalForce = Vec3(0, 0, 0);
    velocity = Vec3(0, 0, 0);
}

inline bool Player::updateCutsceneGround()
{
    collisionFlag = 0;
    environmentFlag = 0;
    if (!(collisionMgr.updatePlayerGroundCollision() & CollisionMgr::GROUND_ANY))
        return false;

    switch (collisionMgr.getBottomModifierType()) {
    case TILE_ICE:
        collisionFlag |= TOUCHES_SLIPPERY_GROUND;
        break;
    case TILE_SNOW:
        environmentFlag |= ENVIRONMENT_SNOW;
        break;
    case TILE_LEDGE:
        collisionFlag |= TOUCHES_LEDGE;
        break;
    case TILE_SAND:
        environmentFlag |= ENVIRONMENT_SAND;
        break;
    case TILE_SURFACE:
        environmentFlag |= ENVIRONMENT_UNK80;
        break;
    default:
        break;
    }
    return true;
}

inline fx32 Player::getCutsceneWalkAnimationSpeed(fx32 speed) const
{
    if (speed < constants->walkMaxVelocity)
        return FX32(2);
    return Math::atLeast(FX_Mul(speed, FX32(1.5)), FX32(0.5));
}

bool Player::bossWalkToSwitch()
{
    position.y -= FX32(2);
    collisionMgr.updatePlayerGroundCollision();
    if (position.x > Game::bossSwitchPosition.x) {
        position.x -= WALK_VELOCITY;
        if (position.x > Game::bossSwitchPosition.x)
            return false;
        position.x = Game::bossSwitchPosition.x;
    } else if (position.x < Game::bossSwitchPosition.x) {
        position.x += WALK_VELOCITY;
        if (position.x < Game::bossSwitchPosition.x)
            return false;
        position.x = Game::bossSwitchPosition.x;
    }
    return true;
}

// Mini Mario runs in the air on the spot: he comes to the ground first.
bool Player::bossUpdateChasePeach()
{
    turnToDirection(false);
    updateVelocityClamped();
    applyVelocity();
    if (updateCutsceneGround()) {
        velH = CHASE_VELOCITY;
        targetVelH = CHASE_VELOCITY;
    } else if (isMini()) {
        velH = 0;
        targetVelH = 0;
    }
    bossUpdateDash();
    return false;
}

void Player::bossBeginChasePeach()
{
    direction = RIGHT;
    velocity = Vec3(0, 0, 0);
    velH = CHASE_VELOCITY;
    targetVelH = CHASE_VELOCITY;
    accelH = FX32(0.0546875);
    accelV = FX32(-0.34375);
    targetVelV = FX32(-4);
    bossUpdateDash();
    if (!isMini()) {
        sensors.bottom.left = FX32(-8);
        sensors.bottom.right = FX32(7);
    }
}

void Player::bossUpdateDash()
{
    fx32 animSpeed = getCutsceneWalkAnimationSpeed(MATH_ABS(velH));
    if (isMini())
        animSpeed <<= 1;
    setAnimation(ANIM_DASH, false, FRAME_RESTART, animSpeed, 0);
    updateStepParticles();
}

void Player::bossBeginReactPeach()
{
    setAnimation(ANIM_FIND_SURPRISE, false, FRAME_RESTART, FX32(1), 0);
    stopMoving();
}

void Player::bossBeginStarePeach()
{
    setAnimation(ANIM_FIND_LOOP, false, FRAME_RESTART, FX32(1), 0);
    stopMoving();
}

void Player::bossBeginCallPeach()
{
    setAnimation(ANIM_FIND, false, FRAME_RESTART, FX32(1), 0);
    stopMoving();
}

bool Player::cutsceneUpdateWalk(bool shellSlide)
{
    updateVelocityClamped();
    applyVelocity();
    updateCutsceneGround();
    if (collisionMgr.updateSideSensors(&velH, (CollisionMgr::SensorFlags)0)) {
        perspectiveScale = FX32(1);
        velH = 0;
        targetVelH = 0;
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        return true;
    }
    if (shellSlide) {
        rotation.y += velH >> 1;
        if (shellIsHeard) {
            updateSmokeParticles();
            playSFXContinuous(SFX_SHELL_SLIDE, &position, FULL_VOLUME);
        }
    } else {
        turnToDirection(false);
        cutsceneSetWalkAnimation(shellSlide);
    }
    return false;
}

void Player::cutsceneBeginWalk(bool shellSlide)
{
    direction = RIGHT;
    velocity = Vec3(0, 0, 0);
    velH = WALK_VELOCITY;
    targetVelH = WALK_VELOCITY;
    accelH = FX32(0.0546875);
    accelV = FX32(-0.34375);
    targetVelV = FX32(-4);
    cutsceneSetWalkAnimation(shellSlide);
}

void Player::cutsceneSetWalkAnimation(bool shellSlide)
{
    if (shellSlide) {
        perspectiveScale = FX32(0.9375);
        setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
        return;
    }

    fx32 speed = MATH_ABS(velH);
    if (currentPowerup == POWERUP_MEGA) {
        setAnimation(ANIM_MEGA_WALK, true, FRAME_CONTINUE, getMegaWalkAnimationSpeed(speed), 0);
    } else {
        fx32 animSpeed = getCutsceneWalkAnimationSpeed(speed);
        if (currentPowerup == POWERUP_MINI)
            animSpeed <<= 1;
        setAnimation(ANIM_RUN, false, FRAME_CONTINUE, animSpeed, 0);
        updateStepParticles();
    }
}

bool Player::bossPeachKissedCompleted()
{
    return isBodyAnimationCompleted();
}

void Player::bossBeginPeachKissed()
{
    setAnimation(ANIM_KISS, false, FRAME_RESTART, FX32(1), 0);
}

bool Player::bossPeachKissCompleted()
{
    return isBodyAnimationCompleted();
}

void Player::bossBeginPeachKiss()
{
    setAnimation(ANIM_SHY, false, FRAME_RESTART, FX32(1), 0);
}

bool Player::bossUpdateRemoveCap()
{
    if (getBodyAnimationFrame() < 50)
        model.flags &= ~PlayerModel::RENDER_SEPARATE_CAP;
    else
        model.flags |= PlayerModel::RENDER_SEPARATE_CAP;
    return isBodyAnimationCompleted();
}

void Player::bossBeginRemoveCap()
{
    setAnimation(ANIM_ESCORT, false, FRAME_RESTART, FX32(1), 0);
}

void Player::bossBeginWaitPeach()
{
    setAnimation(ANIM_FALL_WAIT, false, FRAME_RESTART, FX32(1), 0);
}

void Player::bowserJrBeginVictoryPose()
{
    setAnimation(ANIM_BOWSER_JR_CLEAR, false, FRAME_RESTART, FX32(1), 0);
    SND::playSFXUnique(winSFXs[characterID], NULL);
}

void Player::bossBeginVictoryPose()
{
    setAnimation(ANIM_BOSS_KEY_GET, false, FRAME_RESTART, FX32(1), 0);
    SND::playSFXUnique(winSFXs[characterID], NULL);
}

bool Player::cutsceneUpdateJump()
{
    updateVelocityClamped();
    applyVelocity();
    if (updateCutsceneGround()) {
        velH = 0;
        targetVelH = 0;
        return true;
    }
    return false;
}

void Player::updateStepParticles()
{
    if (!isStepping())
        return;
    if (environmentFlag & ENVIRONMENT_SNOW) {
        playSFXUnique(SFX_STEP_SNOW, &position, FULL_VOLUME);
        rightSnowDustEmitter = Handler::runEmitter(rightSnowDustEmitter, 0xF1, position, NULL, NULL, NULL, NULL);
    } else if (environmentFlag & ENVIRONMENT_SAND) {
        playSFXUnique(SFX_STEP_SAND, &position, FULL_VOLUME);
        rightSandDustEmitter = Handler::runEmitter(rightSandDustEmitter, 0xED, position, NULL, NULL, NULL, NULL);
    } else {
        playSFXUnique(SFX_STEP, &position);
    }
}
