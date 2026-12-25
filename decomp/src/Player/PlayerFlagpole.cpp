// ov010
#include "Actors/GoalFlag.hpp"
#include "Game/Stage.hpp"
#include "Game/StageZoom.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SNDInternal.hpp"

// The end of a level: down the pole, the pose, the walk to the castle and the fireworks.

#define GOAL_WALK_SPEED FX32(1.5)

const Player::FireworkParam Player::fireworkSet1[1] = {
    { FX32(73), -FX32(54), 26 }
};

const Player::FireworkParam Player::fireworkSet2[2] = {
    { FX32(61), -FX32(40), 26 },
    { FX32(168), -FX32(40), 26 }
};

const Player::FireworkParam Player::fireworkSet3[3] = {
    { FX32(61), -FX32(40), 20 },
    { FX32(205), -FX32(28), 10 },
    { FX32(132), -FX32(67), 20 }
};

const Player::FireworkParam Player::fireworkSet4[4] = {
    { FX32(61), -FX32(40), 20 },
    { FX32(158), -FX32(75), 20 },
    { FX32(107), -FX32(75), 20 },
    { FX32(205), -FX32(28), 10 }
};

const Player::FireworkParam Player::fireworkSet5[5] = {
    { FX32(61), -FX32(40), 18 },
    { FX32(177), -FX32(61), 12 },
    { FX32(216), -FX32(32), 10 },
    { FX32(100), -FX32(61), 18 },
    { FX32(138), -FX32(40), 18 }
};

const Player::FireworkParam Player::fireworkSet6[6] = {
    { FX32(61), -FX32(40), 16 },
    { FX32(154), -FX32(61), 16 },
    { FX32(185), -FX32(40), 16 },
    { FX32(92), -FX32(61), 16 },
    { FX32(123), -FX32(40), 16 },
    { FX32(185), -FX32(40), 10 }
};

const Player::FireworkParam Player::fireworkSet7[7] = {
    { FX32(61), -FX32(40), 16 },
    { FX32(138), -FX32(78), 12 },
    { FX32(69), -FX32(78), 16 },
    { FX32(175), -FX32(51), 12 },
    { FX32(99), -FX32(51), 16 },
    { FX32(213), -FX32(32), 12 },
    { FX32(138), -FX32(30), 16 }
};

const Player::FireworkParam Player::fireworkSet8[8] = {
    { FX32(61), -FX32(40), 16 },
    { FX32(177), -FX32(54), 12 },
    { FX32(71), -FX32(80), 16 },
    { FX32(216), -FX32(33), 12 },
    { FX32(138), -FX32(75), 16 },
    { FX32(138), -FX32(30), 16 },
    { FX32(100), -FX32(55), 16 },
    { FX32(216), -FX32(33), 12 }
};

const Player::FireworkParam Player::fireworkSet9[9] = {
    { FX32(61), -FX32(40), 14 },
    { FX32(183), -FX32(61), 10 },
    { FX32(91), -FX32(61), 14 },
    { FX32(162), -FX32(30), 14 },
    { FX32(44), -FX32(73), 14 },
    { FX32(183), -FX32(61), 10 },
    { FX32(111), -FX32(30), 14 },
    { FX32(137), -FX32(61), 14 },
    { FX32(212), -FX32(34), 10 }
};

bool Player::flagpoleTransitState(void* arg)
{
    enum {
        MEGA_FALLS = 1,
        MEGA_WALKS,
        GRABS_POLE,
        SLIDES_DOWN,
        TURNS_ON_POLE,
        WAITS_ON_POLE,
        JUMPS_OFF,
        LANDS,
        FACES_CAMERA,                           // nothing goes to this one
        STANDS,
        REMOVES_CAP,
        PUTS_CAP_ON,
        MEGA_SHRINKS,
        WAITS_TO_WALK,
        WALKS_TO_CASTLE,
        WAITS_FOR_MUSIC,
        SHOOTS_FIREWORKS,
        MEGA_POSES
    };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        if (isMega()) {
            transitionStateStep = MEGA_FALLS;
            if (!(collisionFlag & TOUCHES_GROUND) && animID != ANIM_MEGA_JUMP_2)
                setAnimation(ANIM_MEGA_JUMP_2, true, FRAME_RESTART, FX32(1), 0);
        } else {
            transitionStateStep = GRABS_POLE;
            goalBeginPoleGrab();
        }
        beginTransition();
        Stage::clearZoomRequests(linkedPlayerID);
        direction = RIGHT;
        signalFlagpoleWait();
        stopBGM(32);
        Stage::endFlags |= Stage::END_SHOWS_LOSE;
        diffuse.set(GFX::diffuseColor);
        ambient.set(GFX::ambientColor);
        disableStarmanState();
        updateJumpFallGravity();
        targetVelV = -FX32(4);
        if (velH < 0) {
            velH = 0;
            targetVelH = 0;
        }
        GoalFlag::spawn();
        return true;

    case STEP_END:
        powerupScaleOffset = 0;
        return true;
    }

    Math::tick(transitionTimer);
    activeCollider.layerID = LAYER_ANY;
    activeCollider.link();
    activeCollider.collisionState &= ~ActiveCollider::DISABLED;

    switch (transitionStateStep) {
    case MEGA_FALLS:
        turnToDirection(false);
        updateVelocityClamped();
        applyVelocity();
        if (position.x >= Stage::megaGoalX) {
            position.x = Stage::megaGoalX;
            velH = 0;
            targetVelH = 0;
        }
        if (collisionMgr.updatePlayerGroundCollision() & CollisionMgr::GROUND_ANY) {
            Stage::endFlags |= Stage::END_WALKS_PLAYER_0 << linkedPlayerID;
            if (position.x < Stage::megaGoalX) {
                transitionStateStep++;
                cutsceneBeginWalk(false);
                velH = GOAL_WALK_SPEED;
                targetVelH = GOAL_WALK_SPEED;
            } else {
                goalMegaClear();
            }
        }
        break;

    case MEGA_WALKS:
        cutsceneUpdateWalk(false);
        if (position.x >= Stage::megaGoalX) {
            goalMegaClear();
            position.x = Stage::megaGoalX;
            velH = 0;
            targetVelH = 0;
        }
        break;

    case GRABS_POLE:
        if (goalPoleGrabCompleted()) {
            transitionStateStep++;
            actionFlag |= ACTION_FLAGPOLE_SLIDE;
            goalBeginPoleSlide();
        }
        break;

    case SLIDES_DOWN:
        if (goalPoleSlideCompleted()) {
            transitionStateStep++;
            rotation.y++;
            goalBeginPoleWait();
        }
        break;

    case TURNS_ON_POLE:
        if (goalPoleTurn())
            transitionStateStep++;
        break;

    case WAITS_ON_POLE:
        if (transitStepCompleted()) {
            transitionStateStep++;
            goalBeginPoleJump();
            velH = GOAL_WALK_SPEED;
            targetVelH = GOAL_WALK_SPEED;
            fireworksToSpawn = playGoalFanfare();
            transitionTimer = 360;
            Stage::endFlags |= Stage::END_WALKS_PLAYER_0 << linkedPlayerID;
        }
        break;

    case JUMPS_OFF:
        if (cutsceneUpdateJump()) {
            transitionStateStep++;
            goalBeginJumpLand();
        }
        break;

    case LANDS:
        if (goalJumpLandCompleted()) {
            transitionStateStep = STANDS;
            transitStepTimer = 22;
            if (!isMega()) {
                Stage::zoomCenter = Stage::ZOOM_AROUND_POINT;
                Stage::zoomCenterX = position.x - FX32(128);
                Stage::zoomCenterY = -position.y;
                Stage::setZoom(FX32(0.75), 27, linkedPlayerID, 0);
            }
        }
        break;

    case FACES_CAMERA:
        goalFaceCamera();
        if (transitStepCompleted()) {
            transitionStateStep++;
            transitStepTimer = 14;
        }
        break;

    case STANDS:
        goalFaceCamera();
        if (transitStepCompleted()) {
            transitionStateStep++;
            goalBeginRemoveCap();
            Stage::endFlags |= Stage::END_SHOWS_CLEAR;
        }
        break;

    case REMOVES_CAP:
        goalFaceCamera();
        if (goalUpdateRemoveCap()) {
            transitionStateStep++;
            setBodyAnimationSpeed(FX32(1));
            Stage::endFlags |= Stage::END_COUNTS_TIME;
        }
        break;

    case PUTS_CAP_ON:
        if (goalUpdatePutCap()) {
            transitionStateStep = WAITS_TO_WALK;
            transitStepTimer = 0;
        }
        break;

    case MEGA_SHRINKS:
        if (!updatePowerupState()) {
            transitionStateStep++;
            transitStepTimer = 30;
        }
        break;

    case WAITS_TO_WALK:
        if (transitStepCompleted()) {
            transitionStateStep++;
            Stage::endFlags |= Stage::END_CAMERA_STOPS | Stage::END_MESSAGE_LEAVES;
            cutsceneBeginWalk(currentPowerup == POWERUP_SHELL);
            velH = GOAL_WALK_SPEED;
            targetVelH = GOAL_WALK_SPEED;
            position.z = -FX32(128);
            Stage::setZoom(FX32(1), 32, linkedPlayerID, 0);
            transitStepTimer = 60;
            shellIsHeard = true;
            fireworkTimer = 80;
        }
        break;

    case WALKS_TO_CASTLE:
        // Up the step at its door.
        if (transitStepCompleted())
            Math::lerpFx32(powerupScaleOffset, currentPowerup == POWERUP_SMALL ? FX32(3) : FX32(2), FX32(0.0625), FX32(1),
                           FX32(0.0625));
        if (Math::tick(fireworkTimer) == 0)
            shellIsHeard = false;
        if (cutsceneUpdateWalk(currentPowerup == POWERUP_SHELL)) {
            GoalFlag::playerInCastle = true;
            powerupScaleOffset = FX32(2);
            if (!(Stage::endFlags & Stage::END_COUNTS_TIME)) {
                transitionStateStep++;
                transitStepTimer = 28;
            }
        }
        break;

    case WAITS_FOR_MUSIC:
        if (transitionTimer == 0) {
            transitionStateStep++;
            fireworkCount = fireworksToSpawn;
            fireworkTimer = 0;
            transitStepTimer = fireworksToSpawn != 0 ? 60 : 20;
        }
        break;

    case SHOOTS_FIREWORKS:
        if (Math::tick(fireworkTimer) == 0) {
            if (fireworksToSpawn != 0) {
                fireworksToSpawn--;
                goalSpawnFireworks();
                fireworkTimer = 28;
            } else if (transitStepCompleted()) {
                Stage::endFlags |= Stage::END_OVER;
            }
        }
        break;

    case MEGA_POSES:
        if (goalMegaClearCompleted()) {
            transitionStateStep = MEGA_SHRINKS;
            forceShrinkMegaSound = true;
            transitMegaShrink();
        }
        break;
    }
    updateAnimation();
    return true;
}

void Player::goalMegaClear()
{
    transitionStateStep = 18;                   // MEGA_POSES
    goalBeginMegaClear();
    Stage::endFlags |= Stage::END_WALKS_PLAYER_0 << linkedPlayerID;
    fireworksToSpawn = playGoalFanfare();
    transitionTimer = 360;
}

void Player::goalSpawnFireworks()
{
    s32 playerID = linkedPlayerID;
    const FireworkParam* place;
    switch (fireworkCount) {
    case 1:
        place = fireworkSet1;
        break;
    case 2:
        place = &fireworkSet2[1 - fireworksToSpawn];
        break;
    case 3:
        place = &fireworkSet3[2 - fireworksToSpawn];
        break;
    case 4:
        place = &fireworkSet4[3 - fireworksToSpawn];
        break;
    case 5:
        place = &fireworkSet5[4 - fireworksToSpawn];
        break;
    case 6:
        place = &fireworkSet6[5 - fireworksToSpawn];
        break;
    case 7:
        place = &fireworkSet7[6 - fireworksToSpawn];
        break;
    case 8:
        place = &fireworkSet8[7 - fireworksToSpawn];
        break;
    case 9:
        place = &fireworkSet9[8 - fireworksToSpawn];
        break;
    }

    fx32 distance = place->radius * (Net::getRandom() & 0x7FFF) >> 15 << 12;
    s16 angle = Net::getRandom();
    spawnFireworkParticles(Vec3(Stage::cameraX[playerID] + place->x + FX_Mul(FX_Cos(angle), distance),
                                place->y - Stage::cameraY[playerID] + FX_Mul(FX_Sin(angle), distance), 0));
    playSFXUnique(SFX_FIREWORK, &position);
    Game::addPlayerScore(playerID, 4000);
}

// Returns how many fireworks there are: when the last two digits of the seconds left are the same, one for each it
// says.
u32 Player::playGoalFanfare()
{
    s32 seconds = Stage::getSecondsLeft();
    switch (seconds % 100) {
    case 11:
    case 22:
    case 33:
    case 44:
    case 55:
    case 66:
    case 77:
    case 88:
    case 99:
        Game::playTransitionMusic(BGM_GOAL_FANFARE2);
        return seconds % 10;
    }
    Game::playTransitionMusic(BGM_COURSE_CLEAR);
    return 0;
}
