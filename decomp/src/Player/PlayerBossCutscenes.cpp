// ov010
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SNDInternal.hpp"

// Transitions before and after the fight with a boss. The boss's scene and the player go on together by
// Stage::endFlags.

#define CUTSCENE_WALK_SPEED FX32(2)

inline void Player::cutsceneBeginStanding(u32 animation, bool doBlend)
{
    collisionMgr.updateBottomSensor(false);
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        setAnimation(animation, doBlend, FRAME_RESTART, FX32(1), 0);
    else
        setAnimation(ANIM_JUMP_2, false, FRAME_RESTART, FX32(1), 0);
    velH = 0;
    velocity.x = 0;
    velocity.z = 0;
    if (velocity.y > 0)
        velocity.y = 0;
    accelV = -FX32(0.34375);
    targetVelV = -FX32(4);
    beginTransition();
    Stage::endFlags |= Stage::END_LOOK_DISABLED | Stage::END_SHOWS_LOSE;
}

// The way to the switch or the key, the victory pose, and then the way on; Bowser's castles have Peach call or kiss it.
bool Player::bossVictoryTransitState(void* arg)
{
    enum {
        WALKS_TO_SWITCH = 1,
        TURNS_TO_CAMERA,
        POSES,
        WAITS_FOR_POINTS,

        TURNS_TO_WAY_ON,
        WAITS_TO_WALK,
        WALKS,
        STANDS,
        CALLS_PEACH,
        STARES_AT_PEACH,
        REACTS_TO_PEACH,
        CHASES_PEACH,
        JUMPS_AFTER_PEACH,

        WAITS_FOR_PEACH,            // from here on: after the final boss
        LOOKS_UP_TO_PEACH,
        REMOVES_CAP,
        HOLDS_CAP,
        IS_KISSED,
        WAS_KISSED
    };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        velocity = Vec3(0, 0, 0);
        rotation.x = 0;
        transitStepTimer = 0;
        diffuse.set(GFX::diffuseColor);
        ambient.set(GFX::ambientColor);
        if (currentPowerup == POWERUP_MEGA) {
            forceShrinkMegaSound = true;
            transitMegaShrink();
        } else if (currentPowerup == POWERUP_MINI && transitionFlag & TRANSITION_FINAL_BOSS) {
            forceShrinkMegaSound = true;
            requestPowerupSwitch(POWERUP_SMALL);
        }
        return true;

    case STEP_END:
        return true;

    case WALKS_TO_SWITCH: {
        transitTurn();
        bool there = bossWalkToSwitch();
        if (!updatePowerupState() && there)
            transitionStateStep++;
        setupCollisionMgr(SHAPE_FAST);
        break;
    }

    case TURNS_TO_CAMERA:
        if (transitTurn()) {
            transitionStateStep++;
            bossBeginVictoryPose();
            if (transitionFlag & TRANSITION_FINAL_BOSS) {
                Game::playTransitionMusic(BGM_FINAL_CLEAR);
                setBodyAnimationSpeed(0);
                transitStepTimer = 200;
            } else {
                Game::playTransitionMusic(BGM_BOSS_CLEAR);
                transitStepTimer = 0;
            }
            Stage::endFlags |= Stage::END_COUNTS_TIME;
        }
        break;

    case POSES:
        if (transitStepCompleted()) {
            setBodyAnimationSpeed(FX32(1));
            if (isBodyAnimationCompleted())
                transitionStateStep++;
        }
        break;

    case WAITS_FOR_POINTS:
        if (!(Stage::endFlags & Stage::END_COUNTS_TIME)) {
            if (transitionFlag & TRANSITION_FINAL_BOSS)
                transitionStateStep = WAITS_FOR_PEACH;
            else
                transitionStateStep++;
            Stage::endFlags |= Stage::END_PLAYER_POSED;
        }
        break;

    case TURNS_TO_WAY_ON:
        if (Stage::endFlags & Stage::END_PLAYER_TURNS) {
            if (animID != ANIM_WAIT)
                setAnimation(ANIM_WAIT, true, FRAME_RESTART, FX32(0.5), 0);
            if (smoothRotationY(getDirectionalRotation(RIGHT), 4) == 0)
                transitionStateStep++;
        }
        break;

    case WAITS_TO_WALK:
        if (Stage::endFlags & Stage::END_PLAYER_WALKS) {
            transitionStateStep++;
            cutsceneBeginWalk(false);
            velH = CUTSCENE_WALK_SPEED;
            targetVelH = CUTSCENE_WALK_SPEED;
        }
        break;

    case WALKS:
        cutsceneUpdateWalk(false);
        if (!(Stage::endFlags & Stage::END_PLAYER_WALKS)) {
            transitionStateStep++;
            cutsceneBeginIdlePose();
        }
        break;

    case STANDS:
        if (Stage::endFlags & Stage::END_PEACH_IS_SEEN) {
            transitionStateStep++;
            bossBeginCallPeach();
        } else if (Stage::endFlags & Stage::END_PLAYER_WALKS) {
            transitionStateStep = CHASES_PEACH;
            direction = RIGHT;
            velocity = Vec3(0, 0, 0);
            velH = CUTSCENE_WALK_SPEED;
            targetVelH = CUTSCENE_WALK_SPEED;
            accelH = FX32(0.0546875);
            accelV = -FX32(0.34375);
            targetVelV = -FX32(4);
        }
        break;

    case CALLS_PEACH:
        if (isBodyAnimationCompleted()) {
            transitionStateStep++;
            bossBeginStarePeach();
        }
        break;

    case STARES_AT_PEACH:
        if (!(Stage::endFlags & Stage::END_PEACH_IS_SEEN)) {
            transitionStateStep++;
            bossBeginReactPeach();
        }
        break;

    case REACTS_TO_PEACH:
        if (Stage::endFlags & Stage::END_PLAYER_WALKS || isBodyAnimationCompleted()) {
            transitionStateStep++;
            bossBeginChasePeach();
        }
        break;

    case CHASES_PEACH:
        bossUpdateChasePeach();
        if (Stage::endFlags & Stage::END_PLAYER_JUMPS) {
            transitionStateStep++;
            transitJump(FX32(5));
        }
        break;

    case JUMPS_AFTER_PEACH:
        transitUpdateJump(true);
        break;

    case WAITS_FOR_PEACH:
        if (Stage::endFlags & Stage::END_PEACH_COMES) {
            transitionStateStep++;
            bossBeginWaitPeach();
        }
        break;

    case LOOKS_UP_TO_PEACH:
        smoothRotationY(getDirectionalRotation(LEFT), 4);
        if (!(Stage::endFlags & Stage::END_PEACH_COMES)) {
            transitionStateStep++;
            bossBeginRemoveCap();
        }
        break;

    case REMOVES_CAP:
        smoothRotationY(0, 4);
        bossUpdateRemoveCap();
        if (isBodyAnimationPassing(119)) {
            transitionStateStep++;
            setBodyAnimationSpeed(0);
        }
        break;

    case HOLDS_CAP:
        smoothRotationY(0, 4);
        bossUpdateRemoveCap();
        if (Stage::endFlags & Stage::END_PEACH_KISSES) {
            setBodyAnimationSpeed(FX32(1));
            if (isBodyAnimationCompleted()) {
                transitionStateStep++;
                bossBeginPeachKiss();
            }
        }
        break;

    case IS_KISSED:
        bossPeachKissCompleted();
        if (Stage::endFlags & Stage::END_PEACH_HAS_KISSED) {
            transitionStateStep++;
            bossBeginPeachKissed();
        }
        break;

    case WAS_KISSED:
        bossPeachKissedCompleted();
        break;
    }
    updateAnimation();
    return true;
}

// While the boss is defeated.
bool Player::bossDefeatTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        cutsceneBeginStanding(ANIM_WAIT, false);
        return true;
    case STEP_END:
        return true;
    }

    if (transitionFlag & TRANSITION_FINAL_BOSS)
        bossWalkToSwitch();
    if (transitionStateStep == 1) {
        if (cutsceneUpdateJump()) {
            transitionStateStep++;
            setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
            direction = RIGHT;
        }
    } else {
        direction = position.x > Game::playerLookAtPosition.x ? LEFT : RIGHT;
        smoothRotationY(getDirectionalRotation(direction), 4);
        if (physicsFlag & PHYSICS_BOSS_DEFEATED) {
            switchTransitionState(&Player::bossVictoryTransitState, NULL);
            return true;
        }
    }
    updateAnimation();
    return true;
}

// Before the fight with Bowser Jr. in a castle: he surprises the player.
bool Player::bossCutsceneTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        cutsceneBeginStanding(ANIM_BOSS_WAIT, true);
        return true;
    case STEP_END:
        return true;
    }

    if (transitionStateStep == 1) {
        if (cutsceneUpdateJump()) {
            transitionStateStep++;
            setAnimation(ANIM_BOSS_WAIT, true, FRAME_RESTART, FX32(1), 0);
            direction = RIGHT;
        }
    } else {
        turnToDirection(false);
        if (animID == ANIM_BOSS_SURPRISE) {
            if (isBodyAnimationCompleted())
                setAnimation(ANIM_BOSS_WAIT, true, FRAME_RESTART, FX32(1), 0);
        } else if (Game::isPlayerInCutscene()) {
            Game::setPlayerInCutscene(false);
            setAnimation(ANIM_BOSS_SURPRISE, true, FRAME_RESTART, FX32(1), 0);
        }
    }
    updateAnimation();
    return true;
}

bool Player::cutsceneTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        cutsceneBeginStanding(ANIM_WAIT, false);
        return true;
    case STEP_END:
        return true;
    }

    if (transitionStateStep == 1) {
        if (cutsceneUpdateJump()) {
            transitionStateStep++;
            setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
            direction = RIGHT;
        }
    } else {
        turnToDirection(false);
        if (physicsFlag & PHYSICS_BOSS_DEFEATED) {
            switchTransitionState(&Player::bossVictoryTransitState, NULL);
            return true;
        }
    }
    updateAnimation();
    return true;
}

// After the fight with Bowser Jr., who runs away: the player poses and looks after him.
bool Player::bowserJrVictoryTransitState(void* arg)
{
    enum {
        TURNS_TO_CAMERA = 1,
        POSES,
        SHRINKS,
        WAITS_TO_BE_SMALL,
        WAITS_FOR_POINTS,
        STANDS,
        LOOKS_FOR_HIM,
        IS_SURPRISED,
        LOOKS_AFTER_HIM
    };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        velocity = Vec3(0, 0, 0);
        rotation.x = 0;
        transitStepTimer = 0;
        diffuse.set(GFX::diffuseColor);
        ambient.set(GFX::ambientColor);
        return true;

    case STEP_END:
        return true;

    case TURNS_TO_CAMERA:
        if (transitTurn()) {
            transitionStateStep++;
            bowserJrBeginVictoryPose();
            Game::playTransitionMusic(BGM_BOSS_CLEAR);
        }
        break;

    case POSES:
        if (isBodyAnimationCompleted()) {
            transitionStateStep++;
            setBodyAnimationSpeed(FX32(1));
            Stage::endFlags |= Stage::END_COUNTS_TIME;
        }
        break;

    case SHRINKS:
        transitionStateStep++;
        if (currentPowerup == POWERUP_MEGA) {
            forceShrinkMegaSound = true;
            transitMegaShrink();
        }
        break;

    case WAITS_TO_BE_SMALL:
        if (!updatePowerupState())
            transitionStateStep++;
        break;

    case WAITS_FOR_POINTS:
        if (!(Stage::endFlags & Stage::END_COUNTS_TIME)) {
            transitionStateStep++;
            setAnimation(ANIM_BOSS_WAIT, true, FRAME_RESTART, FX32(1), 0);
            transitStepTimer = 30;
        }
        break;

    case STANDS:
        if (transitStepCompleted()) {
            transitionStateStep++;
            Stage::endFlags |= Stage::END_PLAYER_POSED;
            transitStepTimer = 60;
        }
        break;

    case LOOKS_FOR_HIM:
        if (transitStepCompleted()) {
            transitionStateStep++;
            setAnimation(ANIM_BOSS_SURPRISE, true, FRAME_RESTART, FX32(1), 0);
            transitionFlag |= TRANSITION_LOOK_AT_BOSS;
            direction = position.x > Game::playerLookAtPosition.x ? LEFT : RIGHT;
        }
        break;

    case IS_SURPRISED:
        turnToDirection(false);
        if (isBodyAnimationCompleted()) {
            transitionStateStep++;
            setAnimation(ANIM_BOSS_WAIT, true, FRAME_RESTART, FX32(1), 0);
        }
        break;

    case LOOKS_AFTER_HIM: {
        u8 side = position.x > Game::playerLookAtPosition.x ? LEFT : RIGHT;
        if (direction != side && side == RIGHT) {
            transitionStateStep++;
            direction = side;
            setAnimation(ANIM_BOSS_SURPRISE, true, FRAME_CUSTOM, FX32(1), 10);
        }
        break;
    }

    default:                        // he is on the other side: it turns to him
        if (animID == ANIM_BOSS_SURPRISE && isBodyAnimationCompleted())
            setAnimation(ANIM_BOSS_WAIT, true, FRAME_RESTART, FX32(1), 0);
        if (rotation.y != 0x5000) {
            if (rotation.y > 0x5000) {
                rotation.y -= 0x800;
                if (rotation.y < 0x5000)
                    rotation.y = 0x5000;
            } else {
                rotation.y -= 0x800;
            }
        }
        break;
    }
    updateAnimation();
    return true;
}
