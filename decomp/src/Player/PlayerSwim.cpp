// ov010
#include "Player/Player.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

#define STROKE_VELOCITY FX32(1.25)          // added by each
#define SWIM_MAX_VELOCITY_V FX32(2)


enum SwimStep { SWIM_WAITS = 1, SWIM_PADDLES, SWIM_GOES, SWIM_STOPS, SWIM_CARRIES };

// arg: a u32, 1 when it doesn't push itself up at the beginning. NULL: its speed stays.
bool Player::swimState(void* arg)
{
    scoreComboStandard = 0;
    switch (mainStateStep) {
    case STEP_BEGIN: {
        const u32* noStroke = (const u32*)arg;
        if (collisionFlag & TOUCHES_WATER && !(lastCollisionFlag & TOUCHES_WATER))
            physicsFlag |= PHYSICS_WATER_IN;
        strokePressed = false;
        surfaceJumpPressed = false;
        if (subActionFlag & SUB_ACTION_CARRYING) {
            beginSwimCarrying();
            if (noStroke != NULL)
                velocity.y = *noStroke == 1 ? 0 : STROKE_VELOCITY;
        } else if (noStroke != NULL && *noStroke != 1) {
            velocity.y = STROKE_VELOCITY;
            if (getJumpKeyHeld())
                beginSwim(true);
            else
                beginPaddle(true);
        } else {
            if (noStroke != NULL)
                velocity.y = 0;
            if (getJumpKeyHeld())
                beginSwim(true);
            else
                beginSwimWait(true);
        }
        physicsFlag |= PHYSICS_SWIMMING | PHYSICS_NO_SWIM_START | PHYSICS_LOW_HITBOX;
        collisionFlag &= ~TOUCHES_GROUND;
        break;
    }
    case STEP_END:
        physicsFlag &= ~(PHYSICS_SWIMMING | PHYSICS_NO_SWIM_START | PHYSICS_LOW_HITBOX | PHYSICS_WATER_IN);
        break;
    default:
        if (tryThrow())
            break;
        if (collisionFlag & TOUCHES_WATER && !(environmentFlag & ENVIRONMENT_SENSOR_SUBMERGED))
            updateSwimSplash();

        // It jumps out when it comes up out of the water; with something in its hands only if the key was pressed near
        // the surface.
        bool jumpsOut;
        if (subActionFlag & SUB_ACTION_CARRYING) {
            if (position.y + centerOffset.y > liquidY - FX32(16)) {
                if (!surfaceJumpPressed)
                    surfaceJumpPressed = getJumpKeyPressed();
            } else {
                surfaceJumpPressed = false;
            }
            jumpsOut = !(collisionFlag & TOUCHES_WATER) && velocity.y >= 0 && surfaceJumpPressed;
            beginSwimCarrying();
        } else {
            surfaceJumpPressed = false;
            jumpsOut = !(collisionFlag & TOUCHES_WATER) && velocity.y >= 0;
        }
        if (!(collisionFlag & TOUCHES_GROUND) && jumpsOut) {
            JumpState jump;
            switch (currentPowerup) {
            case POWERUP_MEGA:
                jump.force = higherJumpFlag == 1 ? FX32(3.48046875) : FX32(4.125);
                break;
            case POWERUP_MINI:
                jump.force = FX32(2.625);
                break;
            default:
                jump.force = higherJumpFlag == 1 ? FX32(2.953125) : FX32(3.5);
                break;
            }
            jump.allowZeroForce = false;
            jump.triggerSFX = true;
            jump.noConsecutive = true;
            switchMainState(&Player::jumpState, &jump);
            physicsFlag |= PHYSICS_WATER_TALL_JUMP;
            physicsFlag |= PHYSICS_WATER_OUT;
            break;
        }

        if (!(Game::flags & Game::FLAG_FLOATING) && collisionFlag & TOUCHES_GROUND) {
            if (!isMega()) {
                trySpawnWaterLandParticles();
                u32 blend = true;
                switchMainState(&Player::idleState, &blend);
                break;
            }
            if (!scanMegaSwimCeiling()) {
                trySpawnMegaWaterLandParticles();
                u32 blend = true;
                switchMainState(&Player::idleState, &blend);
                break;
            }
        }

        turnToDirection(false);
        if (collisionFlag & TOUCHES_WATER) {
            if (getJumpKeyPressed()) {
                if (Game::flags & Game::FLAG_FLOATING) {
                    velocity.y -= STROKE_VELOCITY;
                    if (velocity.y < -SWIM_MAX_VELOCITY_V)
                        velocity.y = -SWIM_MAX_VELOCITY_V;
                } else {
                    velocity.y += STROKE_VELOCITY;
                    if (velocity.y > SWIM_MAX_VELOCITY_V)
                        velocity.y = SWIM_MAX_VELOCITY_V;
                }
                playSFXUnique(SFX_SWIM, &position);
                strokePressed = true;
            }
            if (collisionFlag & TOUCHES_CEILING && environmentFlag & ENVIRONMENT_ACTIVATED_CEILING)
                velocity.y = FX32(-1.875);
        }
        if (physicsFlag & PHYSICS_WATER_IN && velocity.y >= FX32(-0.25))
            physicsFlag &= ~PHYSICS_WATER_IN;
        if (strokePressed) {
            if (animID == ANIM_PADDLE_1) {
                if (getBodyAnimationFrame() > 9) {
                    setBodyAnimationFrame(0);
                    strokePressed = false;
                }
            } else {
                beginPaddle(false);
                strokePressed = false;
            }
        }

        switch (mainStateStep) {
        case SWIM_WAITS:
            if (getJumpKeyHeld())
                beginSwim(false);
            break;
        case SWIM_PADDLES:
            if (isBodyAnimationCompleted()) {
                if (getJumpKeyHeld())
                    beginSwim(false);
                else
                    beginPaddleEnd();
            }
            break;
        case SWIM_GOES:
            setBodyAnimationSpeed(isMega() ? FX32(0.5) : FX32(1));
            if (!getJumpKeyHeld())
                beginPaddleEnd();
            break;
        case SWIM_STOPS:
            if (isBodyAnimationCompleted())
                beginSwimWait(false);
            break;
        case SWIM_CARRIES:
            if (!isHoldingActor()) {
                if (getJumpKeyHeld())
                    beginSwim(false);
                else
                    beginSwimWait(false);
            }
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::updateSwimSplash()
{
    Vec3 place(model.nodeTransforms.face.m[3][0], liquidY, position.z);
    if (currentPowerup == POWERUP_MEGA) {
        if (velH < 0) {
            rightWaterSurfaceSwimMegaSplashEmitter = Particle::Handler::runEmitter(
                rightWaterSurfaceSwimMegaSplashEmitter, 0x5E, place, NULL, NULL, NULL, NULL);
        } else if (velH > 0) {
            leftWaterSurfaceSwimMegaSplashEmitter = Particle::Handler::runEmitter(
                leftWaterSurfaceSwimMegaSplashEmitter, 0x5F, place, NULL, NULL, NULL, NULL);
        }
    } else {
        if (velH < 0) {
            rightWaterSurfaceSwimSplashEmitter = Particle::Handler::runEmitter(
                rightWaterSurfaceSwimSplashEmitter, 0x60, place, NULL, NULL, NULL, NULL);
        } else if (velH > 0) {
            leftWaterSurfaceSwimSplashEmitter = Particle::Handler::runEmitter(
                leftWaterSurfaceSwimSplashEmitter, 0x61, place, NULL, NULL, NULL, NULL);
        }
    }
}

bool Player::scanMegaSwimCeiling() const
{
    fx32 y = position.y + sensors.bottom.y + FX32(104);
    for (fx32 x = sensors.bottom.left; x < sensors.bottom.right; x += FX32(16)) {
        if (CollisionMgr::scanPointSolid(position.x + x, y))
            return true;
    }
    return CollisionMgr::scanPointSolid(position.x + sensors.bottom.right, y);
}

void Player::beginSwimCarrying()
{
    if (mainStateStep != SWIM_CARRIES) {
        mainStateStep = SWIM_CARRIES;
        setAnimation(ANIM_PADDLE_CARRY, false, FRAME_RESTART, FX32(1), 0);
    }
}

void Player::beginPaddleEnd()
{
    mainStateStep = SWIM_STOPS;
    setAnimation(ANIM_PADDLE_2, false, FRAME_RESTART, FX32(1), 0);
}

void Player::beginSwim(bool doBlend)
{
    mainStateStep = SWIM_GOES;
    setAnimation(ANIM_SWIM, doBlend, FRAME_RESTART, FX32(1), 0);
}

void Player::beginPaddle(bool doBlend)
{
    mainStateStep = SWIM_PADDLES;
    setAnimation(ANIM_PADDLE_1, doBlend, FRAME_RESTART, FX32(1), 0);
    playSFXUnique(SFX_SWIM, &position);
    if (isMega() && !(environmentFlag & ENVIRONMENT_SENSOR_SUBMERGED)
            && Stage::liquidType[linkedPlayerID] == LIQUID_WATER) {
        const MtxFx43& face = model.nodeTransforms.face;
        Vec3 place(face.m[3][0], face.m[3][1], face.m[3][2]);
        Liquid::addRipple(place.x, 3);
    }
}

void Player::beginSwimWait(bool doBlend)
{
    mainStateStep = SWIM_WAITS;
    setAnimation(ANIM_SWIM_WAIT, doBlend, FRAME_RESTART, FX32(1), 0);
}
