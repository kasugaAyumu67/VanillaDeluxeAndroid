// ov010
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"

// Transitions of levels with a warp cannon: the turntable in front of it carries the player, then the cannon shoots
// it to another world.

bool Player::turntableTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        transitBeginIdlePose(false);
        beginTransition();
        break;
    case STEP_END:
        break;
    default:
        updateAnimation();
        break;
    }
    return true;
}

bool Player::turntableTurnTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        transitBeginIdlePose(false);
        beginTransition();
        break;
    case STEP_END:
        break;
    default:
        turnToDirection(false);
        updateAnimation();
        break;
    }
    return true;
}

// arg: ShootCannonArg, whose direction is an angle here.
bool Player::shootWorldCannonTransitState(void* arg)
{
    enum { FLIES = 1, GOES_OUT_OF_SIGHT, IS_GONE, SHOWS_STAR };

    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        setAnimation(ANIM_SHOOT, false, FRAME_RESTART, FX32(0.5), 0);
        const ShootCannonArg* shot = (const ShootCannonArg*)arg;
        if (shot != NULL) {
            lastRotation.x = shot->angle;
            lastRotation.y = shot->direction;
            velocity.y = FX_Mul(shot->velocity, FX_Sin(lastRotation.x));
            velH = FX_Mul(shot->velocity, FX_Cos(lastRotation.x));
            velocity.x = FX_Mul(velH, FX_Sin(lastRotation.y));
            velocity.z = FX_Mul(velH, FX_Cos(lastRotation.y));
        }
        rotation.x = lastRotation.x;
        rotation.y = lastRotation.y;
        transitionTimer = 60;
        cannonSmokeTimer = 79;
        cannonDepth = 0;
        accelV = 0;
        targetVelV = -FX32(4);
        beginTransition();
        cameraMode = CAMERA_CATCHES_UP;
        Stage::cameraOffsetSpecial[linkedPlayerID] = true;
        return true;
    }

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        return true;

    case FLIES:
    case GOES_OUT_OF_SIGHT:
        lastRotation.x = Math::atan2(velocity.y, velH);
        rotation.x = lastRotation.x;
        applyVelocity();
        if (Math::tick(transitionTimer) == 0)
            accelV = velocity.y >= FX32(1) ? -FX32(0.125) : -FX32(0.0625);
        cannonDepth += velocity.z;
        velocity.y += accelV;
        perspectiveScale = (cannonDepth >> 8) + FX32(1);
        if (Math::tick(cannonSmokeTimer) != 0) {
            fx16 scale = (cannonDepth >> 8) + FX32(2);
            worldCannonSmokeEmitter = Particle::Handler::runEmitter(
                worldCannonSmokeEmitter, Particle::WORLD_CANNON_SMOKE, position, NULL, NULL, &scale, NULL);
        }
        if (perspectiveScale < 0)
            perspectiveScale = 0;
        if (transitionStateStep == FLIES) {
            if (velocity.y < -FX32(2.25)) {
                transitionStateStep++;
                subActionFlag |= SUB_ACTION_INVISIBLE;
                transitStepTimer = 2;
            }
        } else if (transitStepCompleted()) {
            transitionStateStep++;
            transitStepTimer = 30;
        }
        break;

    case IS_GONE:
        if (transitStepCompleted()) {
            transitionStateStep++;
            transitStepTimer = 90;
            // The game also works out a place 3.0 further to the right, and doesn't use it.
            Particle::Handler::createParticle(Particle::WORLD_CANNON_STAR, position);
            playSFXUnique(SFX_TWINKLE, &position);
        }
        break;

    case SHOWS_STAR:
        if (transitStepCompleted()) {
            transitionStateStep++;
            Stage::exitLevel((Stage::ExitFlag)(Stage::EXIT_LEVEL_BEATEN | Stage::EXIT_WARP_CANNON));
        }
        break;
    }
    updateAnimation();
    return true;
}

// Something else moves the player, or it is out of sight. arg: BOOL, whether it is seen; NULL: it is.
bool Player::inactiveTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN: {
        const bool* visible = (const bool*)arg;
        if (visible != NULL && !*visible)
            subActionFlag |= SUB_ACTION_INVISIBLE;
        else
            subActionFlag &= ~SUB_ACTION_INVISIBLE;
        visibleFlag = !(subActionFlag & SUB_ACTION_INVISIBLE);
        transitionStateStep++;
        velocity = Vec3(0, 0, 0);
        velH = 0;
        beginTransition();
        break;
    }
    case STEP_END:
        subActionFlag &= ~SUB_ACTION_INVISIBLE;
        break;
    default:
        updateAnimation();
        break;
    }
    return true;
}
