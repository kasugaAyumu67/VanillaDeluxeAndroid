// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"

// States in which the keys do nothing: stuck in the snow, paralyzed, shocked.

#define BURIED_FRAMES 180
#define DAMAGE_COOLDOWN 127
#define MINI_SHOCK_FRAMES 360

enum BuriedStep { BURIED_FALLS_IN = 1, BURIED_STUCK, BURIED_GETS_OUT };
enum ElectrocutedStep { ELECTROCUTED_SHOCKED = 1, ELECTROCUTED_FALLS, ELECTROCUTED_LANDS };

const u32 Player::buriedSFXs[2] = { SFX_VOICE_MARIO_BURIED, SFX_VOICE_LUIGI_BURIED };
const u32 Player::electrocutedSFXs[2] = { SFX_VOICE_MARIO_SHOCKED, SFX_VOICE_LUIGI_SHOCKED };

// Hurt while it is stuck in the snow.
bool Player::buriedDamageState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_BURIED_DAMAGE, true, FRAME_RESTART, FX32(1), 0);
        break;
    case STEP_END:
        break;
    default:
        if (isBodyAnimationCompleted()) {
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        if (getBodyAnimationFrame() > 20) {
            if (getHorizontalKeysHeld()) {
                u32 blend = true;
                switchMainState(&Player::idleState, &blend);
                break;
            }
            if (tryGroundStates())
                break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// Stuck in the snow. Pressing keys gets it out sooner.
bool Player::buriedState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        playSFXUnique(buriedSFXs[characterID], &position);
        setAnimation(ANIM_BURIED_START, false, FRAME_RESTART, FX32(1), 0);
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                       | SUB_ACTION_SNOW_STUCK;
        physicsFlag |= PHYSICS_BURIED;
        velH = 0;
        targetVelH = 0;
        targetVelV = FX32(-4);
        accelV = FX32(-0.34375);
        if (velocity.y > 0)
            velocity.y = 0;
        break;
    case STEP_END:
        subActionFlag &= ~(SUB_ACTION_LOCK_HORIZONTAL | SUB_ACTION_FIX_DIRECTION | SUB_ACTION_GROUND_POUNDING
                         | SUB_ACTION_SNOW_STUCK);
        physicsFlag &= ~PHYSICS_BURIED;
        break;
    case BURIED_FALLS_IN:
        if (isBodyAnimationCompleted()) {
            mainStateStep++;
            setAnimation(ANIM_BURIED, true, FRAME_RESTART, FX32(1), 0);
            buriedTimer = BURIED_FRAMES;
        }
        updateAnimation();
        break;
    case BURIED_STUCK:
        if (getKeysPressed())
            buriedTimer -= 7;
        else
            buriedTimer--;
        if (buriedTimer < 0)
            buriedTimer = 0;
        if (buriedTimer == 0 && collisionFlag & TOUCHES_GROUND) {
            mainStateStep++;
            setAnimation(ANIM_BURIED_END, true, FRAME_RESTART, FX32(1), 0);
            physicsFlag &= ~PHYSICS_BURIED;
        }
        updateAnimation();
        break;
    default:                                            // BURIED_GETS_OUT
        if (isBodyAnimationCompleted()) {
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        if (getBodyAnimationFrame() > 15) {
            if (getHorizontalKeysHeld()) {
                u32 blend = true;
                switchMainState(&Player::idleState, &blend);
                break;
            }
            if (tryGroundStates())
                break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// Until PHYSICS_PARALYZED is taken away.
bool Player::paralyzedState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        rotation.y = 0;
        setAnimation(ANIM_ELECTRIC_SHOCK, false, FRAME_RESTART, FX32(0.5), 0);
        playSFXUnique(electrocutedSFXs[characterID], &position);
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        physicsFlag |= PHYSICS_PARALYZED;
        break;
    case STEP_END:
        constrainedMovement = CONSTRAINED_NONE;
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        break;
    default:
        velH = 0;
        accelV = 0;
        targetVelV = 0;
        if (!(physicsFlag & PHYSICS_PARALYZED)) {
            rotation.y = getDirectionalRotation(direction);
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// Until SUB_ACTION_LIGHTNING_SHOCK is taken away. Then it is mini for a while.
bool Player::lightningShockState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        rotation.y = 0;
        setAnimation(ANIM_ELECTRIC_SHOCK, false, FRAME_RESTART, FX32(0.5), 0);
        constrainedMovement = CONSTRAINED_SHOCKED;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        subActionFlag |= SUB_ACTION_LIGHTNING_SHOCK;
        break;
    case STEP_END:
        constrainedMovement = CONSTRAINED_NONE;
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        subActionFlag &= ~SUB_ACTION_LIGHTNING_SHOCK;
        break;
    default:
        velH = 0;
        accelV = 0;
        targetVelV = 0;
        updateElectrocutionParticles();
        if (!(subActionFlag & SUB_ACTION_LIGHTNING_SHOCK)) {
            rotation.y = getDirectionalRotation(direction);
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            damageCooldown = DAMAGE_COOLDOWN;
            requestPowerupSwitch(POWERUP_MINI);
            Game::playerMiniShockedTimer[linkedPlayerID] = MINI_SHOCK_FRAMES;
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

// Hurt by electricity: the stage stands still until it gets smaller or dies. It never comes to the steps after
// the shock.
bool Player::electrocutedState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        playSFXUnique(electrocutedSFXs[characterID], &position);
        velH = 0;
        targetVelH = 0;
        velocity.y = 0;
        rotation.y = 0;
        setAnimation(ANIM_ELECTRIC_SHOCK, false, FRAME_RESTART, FX32(0.5), 0);
        shockTimer = currentPowerup == POWERUP_SMALL ? 30 : 60;
        constrainedMovement = CONSTRAINED_SHOCKED;
        subActionFlag |= SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        freezeStage();
        break;
    case STEP_END:
        constrainedMovement = CONSTRAINED_NONE;
        subActionFlag &= ~SUB_ACTION_LOCK_HORIZONTAL;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        physicsFlag &= ~PHYSICS_ELECTROCUTED;
        unfreezeStage();
        break;
    case ELECTROCUTED_SHOCKED:
        Math::tick(shockTimer);
        if (shockTimer > 1)
            updateElectrocutionParticles();
        velH = 0;
        accelV = 0;
        targetVelV = 0;
        if (shockTimer == 0) {
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            if (currentPowerup == POWERUP_SMALL || isMini()) {
                switchTransitionState(&Player::standardDeathTransitState, NULL);
            } else {
                physicsFlag |= PHYSICS_ELECTROCUTED;
                losePowerup();
                damageCooldown = DAMAGE_COOLDOWN;
            }
            break;
        }
        updateAnimation();
        break;
    case ELECTROCUTED_FALLS:
    case ELECTROCUTED_LANDS:
        if (collisionFlag & TOUCHES_GROUND) {
            mainStateStep++;
            setAnimation(ANIM_ELECTRIC_DAMAGE_2, false, FRAME_RESTART, FX32(0.5), 0);
        }
        updateAnimation();
        break;
    default:
        if (isBodyAnimationCompleted()) {
            u32 blend = true;
            switchMainState(&Player::idleState, &blend);
            damageCooldown = DAMAGE_COOLDOWN;
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}
