// ov010
#include "Player/Player.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/PlayerAnimations.hpp"

using Particle::Handler;

// Narrow ledges: it walks along them with its back to the wall, or hangs from the edge.

#define LEDGE_VELOCITY FX32(1.25)
#define LEDGE_JUMP_VELOCITY FX32(3.001953125)

// A ledge that nobody can stand on: only for who hangs from it.
#define TILE_LEDGE_END_LEFT (TILE_LEDGE | TILE_UNK400 | 6)
#define TILE_LEDGE_END_RIGHT (TILE_LEDGE | TILE_UNK400 | 7)

enum LedgeHangStep { HANG_GRABS = 1, HANG_WAITS, HANG_CLIMBS };

const u32 Player::holdLedgeSFXs[2] = { SFX_VOICE_MARIO_WOO, SFX_VOICE_LUIGI_WOO };
const u32 Player::climbLedgeSFXs[2] = { SFX_VOICE_MARIO_CLIMB, SFX_VOICE_LUIGI_CLIMB };
const u32 Player::jumpLedgeSFXs[2] = { SFX_VOICE_MARIO_HOH, SFX_VOICE_LUIGI_HOH };

// By the speed, in steps of 1/16.
const fx32 Player::ledgeWalkAnimSpeeds[32] = {
    FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1.125),
    FX32(1.25), FX32(1.375), FX32(1.5), FX32(1.625), FX32(1.75), FX32(1.875), FX32(2), FX32(2.125),
    FX32(2.25), FX32(2.375), FX32(2.5), FX32(2.625), FX32(2.75), FX32(2.875), FX32(3), FX32(3.125),
    FX32(3.25), FX32(3.375), FX32(3.5), FX32(3.625), FX32(3.75), FX32(3.875), FX32(4), FX32(4.125)
};
const fx32 Player::ledgeGrabAnimSpeeds[32] = {
    FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1), FX32(1.125),
    FX32(1.25), FX32(1.375), FX32(1.5), FX32(1.625), FX32(1.75), FX32(1.875), FX32(2), FX32(2.125),
    FX32(2.25), FX32(2.375), FX32(2.5), FX32(2.625), FX32(2.75), FX32(2.875), FX32(3), FX32(3.125),
    FX32(3.25), FX32(3.375), FX32(3.5), FX32(3.625), FX32(3.75), FX32(3.875), FX32(4), FX32(4.125)
};

inline void Player::spawnLedgeHandDust()
{
    if (currentPowerup == POWERUP_MEGA) {
        Handler::createParticle(0x91, MTX::getPosition(model.nodeTransforms.leftWrist));
        Handler::createParticle(0x91, MTX::getPosition(model.nodeTransforms.rightWrist));
    } else if (currentPowerup != POWERUP_MINI) {
        Handler::createParticle(0x10C, position);
    }
}

bool Player::ledgeHangState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        tryReleaseHeldActor();
        animDuration = 0;
        if (arg != NULL)
            setAnimation(ANIM_JUMP_HANG, false, FRAME_RESTART, FX32(1), 0);
        else
            setAnimation(ANIM_HANG_START, false, FRAME_RESTART, FX32(1), 0);
        rotation.y = -0x8000;
        physicsFlag |= PHYSICS_HANG_LEDGE;
        setMovementState(&Player::ledgeMovement);
        break;

    case STEP_END:
        physicsFlag &= ~PHYSICS_HANG_LEDGE;
        break;

    default:
        if (!(collisionFlag & TOUCHES_GROUND)
            && (lastBottomTileType == TILE_LEDGE_END_LEFT || lastBottomTileType == TILE_LEDGE_END_RIGHT)) {
            rotation.y = getDirectionalRotation(direction);
            switchMainState(&Player::jumpState, NULL);
            return true;
        }

        switch (mainStateStep) {
        case HANG_GRABS: {
            bool over;
            if (animID == ANIM_JUMP_HANG) {
                over = isBodyAnimationCompleted() || getBodyAnimationFrame() > 9;
                if (isBodyAnimationPassing(3))
                    spawnHandSmokeParticles();
            } else {
                over = isBodyAnimationCompleted();
                if (over)
                    spawnLedgeHandDust();
            }
            if (over) {
                mainStateStep++;
                setAnimation(ANIM_HANG_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
            }
            break;
        }

        case HANG_WAITS: {
            // Up again: with the key, or at a wall.
            u32 keys = getHorizontalKeysHeld();
            if (getUpKeyHeld() || (keys && collisionFlag & (TOUCHES_WALL_LEFT | TOUCHES_WALL_RIGHT)
                                               & wallCollisionFlags[horizontalKeysDirection[keys]])) {
                mainStateStep++;
                playSFXUnique(climbLedgeSFXs[characterID], &position);
                setAnimation(ANIM_HANG_UP, false, FRAME_RESTART, isMega() ? FX32(1) : FX32(3), 0);
                spawnLedgeHandDust();
            } else {
                updateLedgeHangAnimation();
            }
            break;
        }

        default:
            if (isBodyAnimationCompleted()) {
                setAnimation(ANIM_WALL_WAIT, false, FRAME_RESTART, FX32(0.5), 0);
                switchMainState(&Player::ledgeState, NULL);
                return true;
            }
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

void Player::updateLedgeHangAnimation()
{
    fx32 animSpeed = ledgeGrabAnimSpeeds[MATH_ABS(velH) >> 8 & 0x1F];
    if (isMega()) {
        animSpeed >>= 1;
        if (animSpeed < FX32(1))
            animSpeed = FX32(1);
    }
    fx32 speed = velH;
    if (speed != 0) {
        if (currentPowerup == POWERUP_MEGA) {
            megaLeftHandLedgeDustEmitter = Handler::runEmitter(megaLeftHandLedgeDustEmitter, 0x93,
                MTX::getPosition(model.nodeTransforms.leftWrist), NULL, NULL, NULL, NULL);
            megaRightHandLedgeDustEmitter = Handler::runEmitter(megaRightHandLedgeDustEmitter, 0x93,
                MTX::getPosition(model.nodeTransforms.rightWrist), NULL, NULL, NULL, NULL);
        } else if (currentPowerup != POWERUP_MINI) {
            ledgeDustEmitter = Handler::runEmitter(ledgeDustEmitter, 0x10D, position, NULL, NULL, NULL, NULL);
        }
    }
    if (speed < 0) {
        continueAnimation(ANIM_HANG_WALK_LEFT, animSpeed);
        if (isBodyAnimationPassing(1))
            playSFXUnique(SFX_SHUFFLE, &position);
    } else if (speed > 0) {
        continueAnimation(ANIM_HANG_WALK_RIGHT, animSpeed);
        if (isBodyAnimationPassing(1))
            playSFXUnique(SFX_SHUFFLE, &position);
    } else {
        continueAnimation(ANIM_HANG_WAIT, FX32(0.5));
    }
}

bool Player::ledgeState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        tryReleaseHeldActor();
        setBodyAnimationFrame(0);
        animDuration = 0;
        updateLedgeWalkAnimation();
        rotation.y = 0;
        ledgeMovement();
        if (isTurning()) {
            if (velH < -LEDGE_VELOCITY)
                velH = -LEDGE_VELOCITY;
            else if (velH > LEDGE_VELOCITY)
                velH = LEDGE_VELOCITY;
        } else if (targetVelH == 0) {
            velH = 0;
        } else {
            limitToTarget();
        }
        setMovementState(&Player::ledgeMovement);
        break;

    case STEP_END:
        break;

    default:
        if (!(collisionFlag & TOUCHES_LEDGE)) {
            switchMainState(&Player::idleState, NULL);
            return true;
        }
        if (getDownKeyHeld()) {
            playSFXUnique(jumpLedgeSFXs[characterID], &position);
            switchMainState(&Player::ledgeHangState, NULL);
            return true;
        }
        if (getJumpKeyPressed()) {
            JumpState jump(LEDGE_JUMP_VELOCITY, true, true, false, 6);
            jumpFromLedge = true;
            switchMainState(&Player::jumpState, &jump);
            return true;
        }
        updateLedgeWalkAnimation();
        updateAnimation();
        break;
    }
    return true;
}

void Player::updateLedgeWalkAnimation()
{
    fx32 animSpeed = ledgeWalkAnimSpeeds[MATH_ABS(velH) >> 8 & 0x1F];
    fx32 speed = velH;
    if (speed != 0) {
        if (currentPowerup == POWERUP_MEGA) {
            megaLeftFootLedgeDustEmitter = Handler::runEmitter(megaLeftFootLedgeDustEmitter, 0x94,
                MTX::getPosition(model.nodeTransforms.leftAnkle), NULL, NULL, NULL, NULL);
            megaRightFootLedgeDustEmitter = Handler::runEmitter(megaRightFootLedgeDustEmitter, 0x94,
                MTX::getPosition(model.nodeTransforms.rightAnkle), NULL, NULL, NULL, NULL);
        } else if (currentPowerup != POWERUP_MINI) {
            ledgeDustEmitter = Handler::runEmitter(ledgeDustEmitter, 0x10D, position, NULL, NULL, NULL, NULL);
        }
    }
    // It looks at the player: its left is the right of the screen.
    if (speed > 0) {
        continueAnimation(ANIM_WALL_WALK_LEFT, animSpeed);
        updateShuffleSFX();
    } else if (speed < 0) {
        continueAnimation(ANIM_WALL_WALK_RIGHT, animSpeed);
        updateShuffleSFX();
    } else {
        continueAnimation(ANIM_WALL_WAIT, FX32(0.5));
    }
}

void Player::updateShuffleSFX()
{
    if (isBodyAnimationPassing(1))
        playSFXUnique(SFX_SHUFFLE, &position);
}
