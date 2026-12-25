// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageFX.hpp"
#include "Graphics/GFX.hpp"
#include "Sound/SNDInternal.hpp"

#define POWER_WARNING_TIME 60           // the music stops this long before the end

// The time that is left of being mega or invincible, and how the player blinks; returns whether it is invincible.
bool Player::updatePowerupTimers()
{
    if (constrainedMovement != CONSTRAINED_CANNON) {
        if (Game::playerMegaTimer[linkedPlayerID] != 0) {
            Game::playerMegaTimer[linkedPlayerID]--;
            if (isLocal() && Game::playerMegaTimer[linkedPlayerID] == 0) {
                if (Game::playerStarmanTimer[linkedPlayerID] <= POWER_WARNING_TIME)
                    disableInvincibility();
                else
                    enableInvincibility(BGM_MUTEKI);
            }
        }
        if (Game::playerStarmanTimer[linkedPlayerID] != 0) {
            Game::playerStarmanTimer[linkedPlayerID]--;
            if (isLocal() && Game::playerStarmanTimer[linkedPlayerID] == POWER_WARNING_TIME) {
                if (Game::playerMegaTimer[linkedPlayerID] == 0)
                    disableInvincibility();
                else
                    enableInvincibility(BGM_HUGE);
            }
        }
    }

    s16 megaTimer = Game::playerMegaTimer[linkedPlayerID];
    if (megaTimer != 0) {
        if (megaTimer < 240) {
            bool flash = megaTimer >> 3 & 1;
            u16 ambientColor = flash ? GX_RGB(0, 31, 0) : GFX::ambientColor;
            u16 diffuseColor = flash ? GX_RGB(0, 0, 0) : GFX::diffuseColor;
            diffuse.blend(diffuseColor, 0x20);
            ambient.blend(ambientColor, 0x20);
        }
        updateMegaParticles();
    } else {
        if (isMega()) {
            requestPowerupSwitch(POWERUP_SUPER);
            damageCooldown = 127;
            forceShrinkMegaSound = true;
            if (Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_MEGA] != 0)
                Stage::zoomRequests[linkedPlayerID][Stage::ZOOM_FOR_MEGA]--;
        }
        diffuse.blend(GFX::diffuseColor, 0x20);
        ambient.blend(GFX::ambientColor, 0x20);
    }

    if (Game::playerStarmanTimer[linkedPlayerID] > 10) {
        visibleFlag = true;
        if (Game::playerStarmanTimer[linkedPlayerID] > 25)
            updateStarParticles();
        return true;
    }
    disableStarmanState();
    // BUG: this has no effect, the attack is taken away in any case.
    if (Game::playerStarmanTimer[linkedPlayerID] != 0)
        activeCollider.config.attack = ATTACK_STARMAN;
    scoreComboStarman = 0;
    activeCollider.config.attack = ATTACK_NONE;

    if (subActionFlag & SUB_ACTION_INVISIBLE)
        visibleFlag = false;
    else if (constrainedMovement == CONSTRAINED_CANNON)
        visibleFlag = true;
    else if (crouchTimer >= 60)
        visibleFlag = !(Game::sceneTimer & 4);
    else if (!(transitionFlag & TRANSITION_NO_BLINKING) && damageCooldown != 0)
        visibleFlag = !(damageCooldown & (damageCooldown < 30 ? 2 : 4));
    else
        visibleFlag = true;
    return false;
}

// It hits what is on the other side of the fence.
void Player::updateFenceSlamCollider()
{
    if (isBehindFence())
        specialCollider.layerID = LAYER_FRONT;
    else
        specialCollider.layerID = LAYER_BACK;
    setSpecialColliderCallback();
    specialCollider.processSingle();
}

void Player::updateSpecialCollider()
{
    if (isBehindFence())
        specialCollider.layerID = LAYER_BACK;
    else
        specialCollider.layerID = LAYER_FRONT;
    setSpecialColliderCallback();
    specialCollider.processSingle();
}

// At a fence only what is on the same side of it touches the player.
void Player::updatePhysicsLayer()
{
    if (subActionFlag & SUB_ACTION_USING_PIPE_CANNON)
        return;
    if (!(collisionFlag & TOUCHES_CLIMBABLE))
        setCollisionLayer(LAYER_ANY);
    else if (isInFrontOfFence())
        setCollisionLayer(LAYER_FRONT);
    else if (isBehindFence())
        setCollisionLayer(LAYER_BACK);
    activeCollider.link();
}

// True when the time is over.
bool Player::updateTimesUpTransitions()
{
    if (Stage::getSecondsLeft() == 0 && constrainedMovement != CONSTRAINED_DAMAGED) {
        if (Game::isVS()) {
            switchTransitionState(&Player::versusTimesUpTransitState, NULL);
        } else {
            switchTransitionState(&Player::standardDeathTransitState, NULL);
            Actor::spawnActor(OBJECT_STAGE_FX, StageFX::getSettings(StageFX::TIMES_UP, characterID, 0), NULL, NULL, NULL, NULL);
        }
        return true;
    }
    return false;
}

// A player that comes in under water doesn't fall into it.
void Player::updateFirstLiquidCollision()
{
    updateLiquidCollision();
    if (collisionFlag & TOUCHES_WATER)
        physicsFlag &= ~PHYSICS_WATER_IN;
}
