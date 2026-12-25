// ov010
#include "Player/Player.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/PlayerAnimations.hpp"

#define FIRE_SWIM_VELOCITY FX32(1.25)

enum {                                              // frames of its animation
    FIRE_THROW_FRAME = 4,
    FIRE_GROUND_END_FRAME = 5,                      // from here on it can go on to something else
    FIRE_AIR_END_FRAME = 10
};

bool Player::fireState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_FIRE, false, FRAME_RESTART, FX32(1), 0);
        rotation.y = getDirectionalRotation(direction);
        fireDirection = direction;
        physicsFlag |= PHYSICS_NO_SWIM_START;
        tryFireJump();
        break;

    case STEP_END:
        subActionFlag &= ~SUB_ACTION_AIRBORNE;
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        break;

    default:
        if (collisionFlag & TOUCHES_GROUND)
            subActionFlag &= ~SUB_ACTION_AIRBORNE;
        else
            subActionFlag |= SUB_ACTION_AIRBORNE;

        if (isBodyAnimationPassing(FIRE_THROW_FRAME)) {
            const MtxFx43& hand = model.nodeTransforms.leftWrist;
            Vec3 place(hand.m[3][0], hand.m[3][1], hand.m[3][2]);
            place.y -= FX32(4);
            if (Stage::hasSetting(STAGE_WRAP_AROUND))
                place.x &= Game::wrapX;
            u8 way = physicsFlag & PHYSICS_LAKITU_CLOUD ? direction : (u8)fireDirection;
            playSFXUnique(SFX_THROW_FIREBALL, &position);
            Fireballs::spawnPlayerFireball(linkedPlayerID, place, way);
        }

        if (getBodyAnimationFrame() >= FIRE_GROUND_END_FRAME) {
            if (collisionFlag & TOUCHES_GROUND) {
                if (tryJumpState())
                    return true;
                if (velH != 0) {
                    switchMainState(&Player::idleState, NULL);
                    return true;
                }
            } else if (getBodyAnimationFrame() >= FIRE_AIR_END_FRAME) {
                switchMainState(&Player::jumpState, NULL);
                return true;
            }
            if (currentPowerup == POWERUP_FIRE && Fireballs::activeFireballs[linkedPlayerID] < Fireballs::PLAYER_LIMIT
                && getFireKeyPressed())
                setBodyAnimationFrame(0);
        } else {
            tryFireJump();
        }

        if (isBodyAnimationCompleted()) {
            if (collisionFlag & TOUCHES_GROUND) {
                if (prevMainState == &Player::jumpState) {
                    u32 blend = 1;
                    switchMainState(&Player::idleState, &blend);
                } else {
                    switchMainState(prevMainState, NULL);
                }
                return true;
            }
            if (velocity.y <= 0) {
                switchMainState(&Player::jumpState, NULL);
                return true;
            }
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::tryFireJump()
{
    if (collisionFlag & TOUCHES_GROUND && getJumpKeyPressed()) {
        if (collisionFlag & TOUCHES_WATER) {
            velocity.y = FIRE_SWIM_VELOCITY;
        } else {
            playJumpSFX();
            beginJump();
        }
        collisionFlag &= ~TOUCHES_GROUND;
        return true;
    }
    return false;
}
