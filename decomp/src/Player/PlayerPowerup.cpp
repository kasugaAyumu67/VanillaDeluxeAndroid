// ov010
#include "Actors/Item.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageHUD.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Save.hpp"

// The player changes its powerup: runtimePowerup is the one asked for, and when that isn't the current one the
// stage stands still while the player changes its size and looks.

#define POWERUP_STAR_LOST 7                 // not a powerup: a star falls out of it

#define SWITCH_TIME 40
#define SWITCH_FRAME_TIME 6
#define MEGA_SHRINK_TIME 60
#define MEGA_GROW_TIME 68                   // the animation goes on until 95
#define MEGA_DURATION 840
#define STAR_LOST_TIME 60

#define MODEL_SIZE FX32(0.9)                // at a scale of 1

// How far apart the hands are for two sizes: what hangs from monkey bars keeps them where they are.
#define HANDS_SMALL_MINI FX32(10)
#define HANDS_SUPER_SMALL FX32(11)
#define HANDS_SUPER_MINI FX32(21)

const u32 Player::switchMegaSFXs[2] = { SFX_CHANGE_MEGA_MARIO, SFX_CHANGE_MEGA_LUIGI };

// How tall the small model is drawn in each picture of a change, from the old size to the new one.
const fx32 Player::powerupShrinkAnimationHeights[7][7] = {
    { FX32(1.375), FX32(1.1875), FX32(1.5625), FX32(1.375), FX32(1.75), FX32(1.5625), FX32(2) },
    { FX32(1.375), FX32(1.5), FX32(1.25), FX32(1.375), FX32(1.125), FX32(1.25), FX32(1) },
    { FX32(0.84375), FX32(0.75), FX32(0.9375), FX32(0.84375), FX32(1.03125), FX32(0.9375), FX32(1.125) },
    { FX32(0.9375), FX32(1.03125), FX32(0.84375), FX32(0.9375), FX32(0.75), FX32(0.84375), FX32(0.625) },
    { FX32(1.175), FX32(0.9), FX32(1.4498), FX32(1.175), FX32(1.7247), FX32(1.4498), FX32(2) },
    { FX32(1.3125), FX32(1.53125), FX32(1.09375), FX32(1.3125), FX32(0.875), FX32(1.09375), FX32(0.625) },
    { FX32(2), FX32(2), FX32(2), FX32(2), FX32(2), FX32(2), FX32(2) }
};

const fx32 Player::powerupShrinkAnimationOffsets[7][7] = {
    { FX32(7), FX32(9), FX32(5), FX32(7), FX32(2), FX32(5), 0 },
    { FX32(-6), FX32(-8), FX32(-5), FX32(-6), FX32(-4), FX32(-2), 0 },
    { FX32(4), FX32(5), FX32(2), FX32(4), 0, FX32(2), 0 },
    { FX32(-6), FX32(-8), FX32(-5), FX32(-6), FX32(-3), FX32(-5), 0 },
    { FX32(12), FX32(16), FX32(8), FX32(12), FX32(4), FX32(8), 0 },
    { FX32(-14), FX32(-16), FX32(-9), FX32(-14), FX32(-7), FX32(-9), 0 },
    { 0, 0, 0, 0, 0, 0, 0 }
};

inline void Player::applyModelScale()
{
    fx32 size = FX_Mul(modelScale, MODEL_SIZE);
    scale.x = size;
    scale.y = size;
    scale.z = size;
}

// At once.
void Player::switchPowerupDirect(PowerupState powerup)
{
    runtimePowerup = powerup;
    previousPowerup = currentPowerup;
    currentPowerup = runtimePowerup;
    if (modelID != powerupParams[runtimePowerup].modelID)
        model.switchBodyAnimations(modelID, powerupParams[runtimePowerup].modelID);
    fetchPowerupParams();
    modelScale = constants->scale;
    applyModelScale();
    startPowerupTimer();
    renderShell = isShell();
    modelWidth = constants->width;
    modelHeight = constants->height;
    playPowerupSound();
}

// Returns true while nothing else is to happen to the player: with two of them the other one plays on.
bool Player::updatePowerupState()
{
    if (powerupSwitchStep == SWITCH_NONE) {
        if (constrainedMovement == CONSTRAINED_DAMAGED)
            runtimePowerup = currentPowerup;
        if (currentPowerup != runtimePowerup) {
            powerupSwitchStep++;
            freezeStage();
        }
    }

    switch (powerupSwitchStep) {
    case SWITCH_NONE:
        return false;
    case SWITCH_BEGINS:
        return updatePowerupGain();
    case SWITCH_MEGA_SHRINKS:
        if (!updateMegaShrinking())
            return false;
        disableTransitParticles();
        return (Game::flags & Game::FLAG_SINGLE_PLAYER) != 0;
    case SWITCH_ENDS:
        if (!updatePowerupApplied())
            return false;
        return (Game::flags & Game::FLAG_SINGLE_PLAYER) != 0;
    case SWITCH_MEGA_GROWS:
        return updateMegaGrowing();
    case SWITCH_SIZES:
        if (!updatePowerupSwitch())
            return false;
        disableTransitParticles();
        return (Game::flags & Game::FLAG_SINGLE_PLAYER) != 0;
    case SWITCH_MEGA_REVERTS:
        return updateMegaRevert();
    default:
        powerupApplied();
        return false;
    }
}

bool Player::updateMegaRevert()
{
    modelScale -= powerupScaleStep;
    if (modelScale < powerupTargetScale)
        modelScale = powerupTargetScale;
    applyModelScale();
    if (!isBodyAnimationCompleted() || modelScale != powerupTargetScale) {
        updateAnimation();
        return true;
    }

    powerupApplied();
    StageHUD::giveItem(linkedPlayerID, Item::STORED_MEGA_MUSHROOM);
    fetchPowerupParams();
    setupColliderPowerup();
    setupCollisionMgr(SHAPE_AT_ONCE);
    tryUpdateCollision(true);
    renderShell = isShell();
    Game::setMegaTimer(linkedPlayerID, 0);
    if (subActionFlag & SUB_ACTION_MONKEY_BARS) {
        setAnimation(prevAnimID, false, FRAME_RESTART, prevAnimSpeed, prevAnimFrame);
    } else {
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        transitIdle(true);
    }
    return true;
}

void Player::revertMegaGrowing(fx32 animationFrame)
{
    powerupSwitchStep = SWITCH_MEGA_REVERTS;
    transitionFlag |= TRANSITION_MEGA_SHRINK;
    setAnimation(ANIM_SCALE_UP, false, FRAME_RESTART, -FX32(1), (u32)animationFrame >> 12);
    powerupTargetScale = powerupParams[previousPowerup].constants->scale;
    powerupScaleStep = MATH_ABS(powerupScaleStep);
    if (powerupScaleStep == 0)
        powerupScaleStep = FX32(1);
    if (Game::playerStarmanTimer[linkedPlayerID] <= 60)
        disableInvincibility();
    else
        enableInvincibility(BGM_MUTEKI);
    currentPowerup = previousPowerup;
    runtimePowerup = currentPowerup;
    SND::stopSFX(switchMegaSFXs[characterID]);
}

bool Player::updatePowerupSwitch()
{
    if (powerupSwitchTimer == 0) {
        renderShell = isShell();
        const PowerupParam& param = powerupParams[currentPowerup];
        switchBodyAnimations(modelID, param.modelID);
        modelID = param.modelID;
        model.modelState = modelID;
        textureID = param.textureID;
        modelScale = param.constants->scale;
        powerupScaleOffset = 0;
        powerupSwitchStep = SWITCH_ENDS;
        applyModelScale();
        return true;
    }

    powerupSwitchTimer--;
    bool old = (updatePowerupScaleAnimation() & 1) != 0;
    switch (currentPowerup) {
    case POWERUP_FIRE:
        if (previousPowerup == POWERUP_SHELL)
            renderShell = old;
        textureID = !old;
        break;
    case POWERUP_SHELL:
        if (previousPowerup == POWERUP_FIRE)
            textureID = old;
        renderShell = !old;
        break;
    default:
        if (previousPowerup == POWERUP_FIRE)
            textureID = old;
        else if (previousPowerup == POWERUP_SHELL)
            renderShell = old;
        break;
    }
    return true;
}

void Player::preparePowerupSwitch()
{
    powerupSwitchStep = SWITCH_SIZES;
    disableTransitParticles();
    powerupSwitchTimer = SWITCH_TIME;
    switchPowerupModel();
    fetchPowerupParams();
    startPowerupTimer();
    if (subActionFlag & SUB_ACTION_MONKEY_BARS) {
        switch (currentPowerup) {
        case POWERUP_MINI:
            switch (previousPowerup) {
            case POWERUP_SMALL:
                position.y += HANDS_SMALL_MINI;
                break;
            case POWERUP_SUPER:
            case POWERUP_FIRE:
            case POWERUP_SHELL:
                position.y += HANDS_SUPER_MINI;
                break;
            }
            break;
        case POWERUP_SMALL:
            switch (previousPowerup) {
            case POWERUP_SUPER:
            case POWERUP_FIRE:
            case POWERUP_SHELL:
                position.y += HANDS_SUPER_SMALL;
                break;
            case POWERUP_MINI:
                position.y -= HANDS_SMALL_MINI;
                break;
            }
            break;
        case POWERUP_SUPER:
        case POWERUP_FIRE:
        case POWERUP_SHELL:
            switch (previousPowerup) {
            case POWERUP_SMALL:
                position.y -= HANDS_SUPER_SMALL;
                break;
            case POWERUP_MINI:
                position.y -= HANDS_SUPER_MINI;
                break;
            }
            break;
        }
    }

    if (currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_MINI) {
        switchBodyAnimations(modelID, PlayerModel::MODEL_SMALL);
        modelID = PlayerModel::MODEL_SMALL;
    } else {
        switchBodyAnimations(modelID, PlayerModel::MODEL_LARGE);
        modelID = PlayerModel::MODEL_LARGE;
    }
    model.modelState = modelID;
    modelHeight = FX32(1);
    modelWidth = modelHeight;

    switch (currentPowerup) {
    case POWERUP_SMALL:
        powerupScaleAnimType = previousPowerup == POWERUP_MINI ? SCALE_MINI_TO_SMALL : SCALE_SUPER_TO_SMALL;
        break;
    case POWERUP_MINI:
        powerupScaleAnimType = previousPowerup == POWERUP_SMALL ? SCALE_SMALL_TO_MINI : SCALE_SUPER_TO_MINI;
        break;
    case POWERUP_SUPER:
    case POWERUP_FIRE:
    case POWERUP_SHELL:
        if (previousPowerup == POWERUP_SMALL)
            powerupScaleAnimType = SCALE_SMALL_TO_SUPER;
        else if (previousPowerup == POWERUP_MINI)
            powerupScaleAnimType = SCALE_MINI_TO_SUPER;
        else
            powerupScaleAnimType = SCALE_SUPER_TO_SUPER;
        break;
    }
    updatePowerupScaleAnimation();
    cameraMode = CAMERA_CATCHES_UP_Y;
}

// Returns the picture, 0 to 6; in the odd ones it still looks as before.
u32 Player::updatePowerupScaleAnimation()
{
    u32 frame;
    if (powerupSwitchTimer < SWITCH_FRAME_TIME)
        frame = 6;
    else if (powerupSwitchTimer < SWITCH_FRAME_TIME * 2)
        frame = 5;
    else if (powerupSwitchTimer < SWITCH_FRAME_TIME * 3)
        frame = 4;
    else if (powerupSwitchTimer < SWITCH_FRAME_TIME * 4)
        frame = 3;
    else if (powerupSwitchTimer < SWITCH_FRAME_TIME * 5)
        frame = 2;
    else if (powerupSwitchTimer < SWITCH_FRAME_TIME * 6)
        frame = 1;
    else
        frame = 0;

    fx32 width = currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_MINI ? FX32(1) : FX32(2);
    modelScale = FX32(1);
    scale.x = FX_Mul(width, MODEL_SIZE);
    scale.y = FX_Mul(powerupShrinkAnimationHeights[powerupScaleAnimType][frame], MODEL_SIZE);
    scale.z = scale.x;
    if (subActionFlag & SUB_ACTION_MONKEY_BARS)
        powerupScaleOffset = powerupShrinkAnimationOffsets[powerupScaleAnimType][frame];
    else
        powerupScaleOffset = 0;
    return frame;
}

inline bool Player::isMegaBlocked() const
{
    CollisionMgr::Result result = collisionMgr.collisionResult;
    return result & CollisionMgr::CEILING_ANY
        || (result & CollisionMgr::WALL_ANY_LEFT && result & CollisionMgr::WALL_ANY_RIGHT);
}

bool Player::updateMegaGrowing()
{
    if (isMegaBlocked()) {
        revertMegaGrowing(model.getFullAnimationFrame());
        return true;
    }
    modelScale += powerupScaleStep;
    if (modelScale > powerupTargetScale)
        modelScale = powerupTargetScale;
    applyModelScale();
    if (!isBodyAnimationCompleted()) {
        updateAnimation();
        return true;
    }

    setupCollisionMgr(SHAPE_AT_ONCE);
    CollisionMgr::ignoreBlocks = true;      // it breaks them
    collisionMgr.updatePlayer(*this);
    CollisionMgr::ignoreBlocks = false;
    if (isMegaBlocked()) {
        revertMegaGrowing(model.getFullAnimationFrame());
        return true;
    }
    StageEntity::getCollectablePoints(4, linkedPlayerID);
    Game::setMegaTimer(linkedPlayerID, MEGA_DURATION);
    enableInvincibility(BGM_HUGE);
    powerupApplied();
    switchMainState(NULL, NULL);
    transitIdle(true);
    specialCollider.config.rect.halfWidth = FX32(18);
    specialCollider.config.rect.halfHeight = FX32(52.5);
    specialCollider.config.rect.x = 0;
    specialCollider.config.rect.y = FX32(52.5);
    CollisionMgr::hitTilesInside(specialCollider,
                                 (CollisionMgr::SensorFlags)(CollisionMgr::SENSOR_BREAK_SOUND
                                     | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_QUESTION_BLOCKS
                                     | CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_PUSH_PIPES_DOWN),
                                 direction, linkedPlayerID, actorType);
    return true;
}

void Player::growToMega()
{
    prevAnimID = animID;
    prevAnimSpeed = getBodyAnimationSpeed();
    prevAnimFrame = getBodyAnimationFrame();
    if (isMegaBlocked()) {
        revertMegaGrowing(0);
        return;
    }
    powerupSwitchStep = SWITCH_MEGA_GROWS;
    renderShell = false;
    releaseHeldActor();
    fetchPowerupParams();
    setAnimation(ANIM_SCALE_UP, false, FRAME_RESTART, FX32(1), 0);
    updateLayerPosition();
    velH = 0;
    targetVelH = 0;
    rotation.x = 0;
    velocity.y = 0;
    powerupSwitchTimer = 0;
    powerupTargetScale = powerupParams[runtimePowerup].constants->scale;
    powerupScaleStep = (powerupTargetScale - modelScale) / MEGA_GROW_TIME;
    spawnMegaGrowParticles();
    Game::setMegaDestructionScore(linkedPlayerID, 0);
    Game::playerStarmanTimer[linkedPlayerID] = 0;
    disableStarmanState();
}

bool Player::updatePowerupApplied()
{
    if (powerupSwitchTimer != 0) {
        powerupSwitchTimer--;
    } else {
        powerupApplied();
        unhurtableTimer = 8;
    }
    return true;
}

bool Player::updateMegaShrinking()
{
    if (powerupSwitchTimer != 0)
        powerupSwitchTimer--;
    modelScale += powerupScaleStep;
    if (powerupScaleStep < 0) {
        if (modelScale < powerupParams[runtimePowerup].constants->scale) {
            modelScale = powerupParams[runtimePowerup].constants->scale;
            megaShrunk();
        }
    } else if (powerupScaleStep > 0) {
        if (modelScale > powerupParams[runtimePowerup].constants->scale) {
            modelScale = powerupParams[runtimePowerup].constants->scale;
            megaShrunk();
        }
    } else {
        megaShrunk();
    }
    applyModelScale();
    setupCollisionMgr(SHAPE_FAST);
    tryUpdateCollision(true);
    return true;
}

void Player::megaShrunk()
{
    powerupSwitchStep++;
    transitionFlag &= ~TRANSITION_MEGA_SHRINK;
    fetchPowerupParams();
    setupCollisionMgr(SHAPE_FAST);
    tryUpdateCollision(true);
}

void Player::switchFromMega()
{
    powerupSwitchStep = SWITCH_MEGA_SHRINKS;
    disableTransitParticles();
    transitionFlag |= TRANSITION_MEGA_SHRINK;
    switchPowerupModel();
    powerupScaleStep = (powerupParams[runtimePowerup].constants->scale - modelScale) / MEGA_SHRINK_TIME;
    constants = powerupParams[currentPowerup].constants;
    powerupSwitchTimer = MEGA_SHRINK_TIME;
}

bool Player::updatePowerupGain()
{
    unkBA8 = 7;
    previousPowerup = currentPowerup;
    if (runtimePowerup != POWERUP_STAR_LOST)
        currentPowerup = runtimePowerup;
    playPowerupSound();
    if (runtimePowerup == POWERUP_MEGA) {
        growToMega();
        return true;
    }
    if (runtimePowerup == POWERUP_STAR_LOST) {
        powerupSwitchStep = SWITCH_ENDS;
        runtimePowerup = currentPowerup;
        powerupSwitchTimer = STAR_LOST_TIME;
        Effects::spawn(Effects::EFFECT_DROPPED_STAR, position, linkedPlayerID);
    } else if (previousPowerup == POWERUP_MEGA) {
        switchFromMega();
    } else if (previousPowerup == POWERUP_SHELL) {
        if (actionFlag & ACTION_IN_SHELL)
            switchMainState(&Player::idleState, NULL);
        preparePowerupSwitch();
    } else {
        preparePowerupSwitch();
    }
    if (runtimePowerup == POWERUP_MINI) {
        fx32 limit = getJumpVelocity();
        if (velocity.y > limit)
            velocity.y = limit;
        tryReleaseHeldActor();
        Save::mainSave.miniMushroomUnlocked = true;
    }
    return (Game::flags & Game::FLAG_SINGLE_PLAYER) != 0;
}

void Player::disableTransitParticles()
{
    if (!(physicsFlag & PHYSICS_ELECTROCUTED))
        Particle::Handler::disable();
}

void Player::powerupApplied()
{
    powerupSwitchStep = SWITCH_NONE;
    unfreezeStage();
    physicsFlag &= ~PHYSICS_ELECTROCUTED;
    transitionFlag &= ~TRANSITION_MEGA_SHRINK;
    setupCollisionMgr(SHAPE_AT_ONCE);
    tryUpdateCollision(true);
}

void Player::switchBodyAnimations(u32 sourceModel, u32 targetModel)
{
    if (sourceModel != targetModel)
        model.switchBodyAnimations(sourceModel, targetModel);
}

void Player::switchPowerupModel()
{
    switchBodyAnimations(modelID, powerupParams[runtimePowerup].modelID);
}

void Player::playPowerupSound()
{
    s32 sfx;
    if (forceShrinkMegaSound) {
        forceShrinkMegaSound = false;
        sfx = SFX_CHANGE_NORMAL;
    } else if (runtimePowerup == POWERUP_MEGA) {
        sfx = switchMegaSFXs[characterID];
    } else if (runtimePowerup == POWERUP_MINI) {
        return;                             // it has been played with its timer
    } else if (runtimePowerup == POWERUP_SMALL) {
        sfx = SFX_CHANGE_SMALL;
    } else if (runtimePowerup == POWERUP_SUPER) {
        if (previousPowerup == POWERUP_SMALL || previousPowerup == POWERUP_MINI)
            sfx = SFX_CHANGE_SUPER;
        else
            sfx = SFX_CHANGE_SMALL;
    } else {
        sfx = SFX_CHANGE_SUPER;
    }
    playSFXUnique(sfx, &position);
}
