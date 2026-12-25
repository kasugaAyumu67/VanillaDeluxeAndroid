// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"
#ifdef NSMB_PC
#include "PC/Port.hpp"
#include "PC/Values.hpp"
#endif

#define NODE_CARRYING 8             // the arms keep the animation for carrying from this joint on

#define STOMPED_TIME 180            // how long it stays flat

#define LOOK_UP_MAX 0x2000
#define LOOK_DOWN_MAX 0x1000

const u32 Player::jumpSFXs[8] = {
    SFX_JUMP, SFX_JUMP + 1, SFX_JUMP + 1, SFX_JUMP + 3, SFX_JUMP + 2, SFX_JUMP + 1, SFX_JUMP + 1, SFX_JUMP + 1
};

void Player::playJumpSFX()
{
#ifdef NSMB_PC
    if (PC_shared.values[PC_OWN_JUMP] != 0 && characterID == 0 && currentPowerup != POWERUP_MEGA) {
        playSFXUnique(SFX_JUMP + 2, &position);
        return;
    }
#endif
    playSFXUnique(jumpSFXs[currentPowerup], &position);
}

void Player::resetUnusedAngles()
{
    unk914.x = 0;
    unk914.y = 0;
    unk914.z = 0;
    unk920.x = 0;
    unk920.y = 0;
    unk920.z = 0;
}

// While it carries something the arms have an animation of their own.
bool Player::updateCarryPartialAnimation()
{
    bool ownArms = false;
    if (subActionFlag & SUB_ACTION_CARRYING) {
        switch (animID) {
        case ANIM_WALK:
        case ANIM_RUN:
        case ANIM_DASH:
        case ANIM_DASH_2:
        case ANIM_CROUCH:
        case ANIM_JUMP:
        case ANIM_JUMP_2:
        case ANIM_JUMP_END:
        case ANIM_STOOP:
            ownArms = true;
            break;

        case ANIM_CARRY_WAIT:
            ownArms = actionFlag & ACTION_LOCK_CARRIED_ACTOR;
            break;
        }
    }
    if (ownArms) {
        model.startPartialAnimation(NODE_CARRYING);
        model.updatePartialAnimation();
    } else {
        model.endPartialAnimation();
    }
    return true;
}

s32 Player::onUpdate()
{
    if (updateLocked) {
        resetVisibility();
        return 1;
    }

    if (subActionFlag & SUB_ACTION_RELEASE_KEYS)
        PlayerBase::releaseKeys();
    else
        fetchKeys();
    if (physicsFlag & PHYSICS_IGNORE_HORIZONTAL_KEYS)
        PlayerBase::releaseHorizontalKeys();
    updateActionTimers();
    activeCollider.unlink();
    unk774 = 0;
    if (unkAF4 != 0) {
        if (unkAF4 < 0) {
            if (!getLeftKeyHeld())
                unkAF4 = 0;
        } else {
            if (!getRightKeyHeld())
                unkAF4 = 0;
        }
    }
    holdingItemFlag = false;
    actionFlag &= ~(ACTION_CROUCH_MOVEMENT | ACTION_NO_GROUND);
    subActionFlag &= ~SUB_ACTION_RUNNING;
    updateStompAnimation();

    if (updateTransitionState(NULL)) {
        resetVisibility();
    } else {
        if (velocity.y <= FX32(2))
            physicsFlag &= ~PHYSICS_WATER_OUT;
        if (updatePowerupState()) {
            // It changes its size and does nothing else.
            setupCollisionMgr(SHAPE_SLOW);
            CollisionMgr::ignoreBlocks = true;
            collisionMgr.updatePlayer(*this);
            CollisionMgr::ignoreBlocks = false;
            visibleFlag = true;
            sidesPushed = 0;
        } else {
            setJumpTables(settings >> 16 & 0xF);
            if (constrainedMovement != CONSTRAINED_CANNON) {
                Game::playerMiniShockedTimer[linkedPlayerID] = 0;
                Math::tick(unkB78);
                Math::tick(unhurtableTimer);
                if (!Math::tick(damageCooldown))
                    transitionFlag &= ~TRANSITION_NO_BLINKING;
                Math::tick(noItemTimer);
                Math::tick(consecutiveJumpTimer);
                Math::tick(unkBAB);
                Math::tick(groundPoundRotateTimer);
                Math::tick(unkBB9);
                Math::tick(jumpDuration);
                Math::tick(wallSlideLeftTimer);
                Math::tick(wallSlideRightTimer);
                Math::tick(poleGrabTimer);
                Math::tick(jumpLockHorizontalTimer);
                Math::tick(wallSlideLockTimer);
                Math::tick(megaParticlesTimer);
                Math::tick(unkB88);
                Math::tick(fireballImmunityTimer);
                Math::tick(slideTimer);
                Math::tick(ignoreDeformingTimer);
                Math::tick(waterBrakeTimer);
            }
            updatePowerupTimers();
            updateOneUpParticles();
            updateMainLogic();
            if (!transitioningFlag) {
                physicsFlag &= ~PHYSICS_SLIPPING;
                updateMainState(NULL);
                setupCollisionMgr(SHAPE_FAST);
                updatePhysics();
                updateMetaState();
                if (constrainedMovement != CONSTRAINED_DAMAGED)
                    updatePhysicsLayer();
                if (!(activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)) && damageCooldown == 0)
                    physicsFlag &= ~PHYSICS_ENTRANCE_OUT;
            }
        }
    }

    if (!Game::isVS())
        updateLookAtHeadRotation();
    updateCarryPartialAnimation();
    spinState.enable = false;
    if (subActionFlag & SUB_ACTION_RELEASE_KEYS || physicsFlag & PHYSICS_IGNORE_HORIZONTAL_KEYS)
        fetchKeys();
    Game::playerJumpPressedRingBuffer[linkedPlayerID][jumpKeysTimer] = getJumpKeyPressed();
    Game::playerJumpHeldRingBuffer[linkedPlayerID][jumpKeysTimer] = getJumpKeyHeld();
    jumpKeysTimer++;
    if (jumpKeysTimer >= 4)
        jumpKeysTimer = 0;

    // What others tell it for one frame.
    actionFlag &= ~(ACTION_DAMAGED | ACTION_CLIPPED | ACTION_PUSHED_RIGHT | ACTION_PUSHED_LEFT);
    subActionFlag &= ~(SUB_ACTION_RELEASE_KEYS | SUB_ACTION_TURNTABLE | SUB_ACTION_SPIN_BLOCK | SUB_ACTION_PUSHING_PLAYER
                       | SUB_ACTION_PLAYER_PUSHES_BACK | SUB_ACTION_ON_PIPE_CANNON);
    physicsFlag &= ~(PHYSICS_CLIMBABLE_ACTOR | PHYSICS_LAKITU_CLOUD);
    transitionFlag &= ~TRANSITION_IN_SNOW;
    sidesPushed = 0;
    progressBarObject.update();
    return 1;
}

inline void Player::turnHead(s16 angle)
{
    if (Math::lerp(lookAtRotation, angle, 4, 0x2000, 0x800) == 0 && lookAtRotation == 0)
        lookAtActive = false;
}

void Player::updateLookAtHeadRotation()
{
    if (Game::isPlayerLookingAtTarget()) {
        s32 angle = 0;
        switch (animID) {
        case ANIM_WAIT:
        case ANIM_RUN:
        case ANIM_DASH:
        case ANIM_DASH_2:
        case ANIM_BOSS_WAIT:
        case ANIM_BOSS_SURPRISE: {
            const fx32* node = model.nodeTransforms.face.m[3];
            Vec3 face(node[0], node[1], node[2]);
            lookAtActive = true;
            bool isBehind = (direction == LEFT && face.x <= Game::playerLookAtPosition.x)
                            || (direction == RIGHT && face.x >= Game::playerLookAtPosition.x);
            if (!isBehind) {
                fx32 distance = Game::playerLookAtPosition.x - face.x;
                angle = Math::atan2(-(Game::playerLookAtPosition.y - face.y), MATH_ABS(distance));
                if (angle < -LOOK_UP_MAX)
                    angle = -LOOK_UP_MAX;
                else if (angle > LOOK_DOWN_MAX)
                    angle = LOOK_DOWN_MAX;
            }
            break;
        }
        }
        if (!(transitionFlag & TRANSITION_LOOK_AT_BOSS) || angle != 0)
            turnHead(angle);
        Game::setPlayerLookingAtTarget(false);
    } else if (lookAtActive && !(transitionFlag & TRANSITION_LOOK_AT_BOSS)) {
        turnHead(0);
    }
}

void Player::updateActionTimers()
{
    if (getRunKeysHeld() && !getRunKeysPressed())
        runKeyTimer = 10;
    else if (runKeyTimer != 0)
        runKeyTimer--;

    Math::tick(carryKeyTimer);
    if (getActionKeysPressed())
        carryKeyTimer = 8;

    if (getCrouchKeyHeldEx()) {
        if (groundPoundFlag) {
            groundPoundTimer++;
            if (groundPoundTimer > 4)
                groundPoundTimer = 4;
        }
    } else {
        groundPoundTimer = 0;
        groundPoundFlag = false;
    }
}

// The other player jumped on it: it gets flat and comes up again.
void Player::updateStompAnimation()
{
    Math::tick(stompTimer);
    switch (stompState) {
    case 0:
        if (Math::lerpFx32(stompScale, FX32(1), FX32(0.5), FX32(1), FX32(0.0625)) == 0)
            stompState++;
        break;

    case 1:
        break;

    case 2:
        if (Math::lerpFx32(stompScale, FX32(0.25), FX32(0.5), FX32(1), FX32(0.0625)) == 0) {
            stompState++;
            stompTimer = STOMPED_TIME;
        }
        break;

    default:
        if (stompTimer == 0)
            stompState = 0;
        break;
    }
}
