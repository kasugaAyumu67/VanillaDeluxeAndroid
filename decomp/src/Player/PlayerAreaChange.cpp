// ov010
#include "Player/Player.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageCamera.hpp"
#include "Game/StageData.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageZoom.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/GFX.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"

// From one place of the stage to another: the picture closes, the player is put at the entrance and the picture opens
// again. How it comes out is up to the entrance's type.

const s16 Player::entranceSpawnInvincibleCooldown[22] = {
    -1, -1, -1, 35, 35, 35, 35, -1, -1, -1, -1, -1, -1, -1, -1, -1, 35, 35, 35, 35, -1, -1
};

inline void closePicture(s32 playerID)
{
    Game::fader.fadingState[playerID] |= Fader::START_OUT | Fader::FADING_OUT;
}

inline void openPicture(s32 playerID)
{
    Game::fader.fadingState[playerID] |= Fader::START_IN | Fader::FADING_IN;
}

inline bool isPictureClosing(s32 playerID)
{
    return (Game::fader.fadingState[playerID] & Fader::FADING_OUT) != 0;
}

inline bool isPictureOpening(s32 playerID)
{
    return (Game::fader.fadingState[playerID] & Fader::FADING_IN) != 0;
}

// The stage's scene changes the place meanwhile, without another area.
bool Player::areaTransitState(void* arg)
{
    enum { CLOSES = 1, CHANGES, WAITS_FOR_CHANGE, OPENS };

    s8 playerID = linkedPlayerID;
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        Game::fader.fadingTarget[playerID] &= ~Fader::MAIN_SCREEN;
        Game::fader.fadingTarget[playerID] |= Fader::SUB_SCREEN;
        closePicture(playerID);
        break;

    case STEP_END:
        break;

    case CLOSES:
        if (!isPictureClosing(playerID))
            transitionStateStep++;
        break;

    case CHANGES:
        Entrance::inPlaceChange[playerID] = Entrance::IN_PLACE_DONE;
        beginEntranceTransition((EntranceType)Entrance::spawnEntrance[playerID]->type);
        transitionStateStep++;
        break;

    case WAITS_FOR_CHANGE:
        if (Entrance::inPlaceChange[playerID] == Entrance::IN_PLACE_NONE
            || Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_DEBUG) {
            transitionStateStep++;
            openPicture(playerID);
        }
        break;

    case OPENS:
        if (!isPictureOpening(playerID)) {
            Game::fader.fadingTarget[playerID] |= Fader::MAIN_SCREEN;
            Game::fader.fadingTarget[playerID] &= ~Fader::SUB_SCREEN;
            transitEntranceSpawn((EntranceType)Entrance::spawnEntrance[playerID]->type);
        }
        break;
    }
    return true;
}

bool Player::viewTransitState(void* arg)
{
    enum { CLOSES = 1, MOVES, OPENS, WAITS_FOR_PICTURE };

    s8 playerID = linkedPlayerID;
    bool local = isLocal();
    u8& shape = Game::fader.fadeMaskShape[playerID];
    u8& transition = Entrance::transitionFlags[playerID];

    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        comesBack = false;
        if (arg != NULL)
            comesBack = true;
        else if (transition & TRANSITION_CIRCLE_FADE)
            shape = FadeMask::FADE_CIRCLE;
        else if (transition & TRANSITION_FROM_MAIN_SCREEN)
            shape = FadeMask::SLIDE_DOWN;
        else if (transition & TRANSITION_FROM_SUB_SCREEN)
            shape = FadeMask::SLIDE_UP;
        else
            shape = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(playerID));
        transition &= ~(TRANSITION_FROM_MAIN_SCREEN | TRANSITION_FROM_SUB_SCREEN);
        closePicture(playerID);
        Stage::closingPictures |= 1 << playerID;

        u32 music = Entrance::getSpawnMusic(playerID);
        if (local && Stage::getSecondsLeft() != 0 && music < Stage::NO_AREA_MUSIC && music != (u32)SND::bgmSeqID)
            SND::stopStageBGM(30);
        Stage::endEventTimers();
        break;
    }

    case STEP_END:
        break;

    case CLOSES:
        if (!isPictureClosing(playerID))
            transitionStateStep++;
        break;

    case MOVES:
        if (comesBack) {
            emptyTransitFunc();
            defeatedFlag = false;
            hitsTiles = true;
            actionFlag = 0;
            subActionFlag = 0;
            Stage::cameraFrozen[linkedPlayerID] = false;
            velH = 0;
            targetVelH = 0;
            velocity = Vec3(0, 0, 0);
            u32 blend = 0;
            switchMainState(&Player::idleState, &blend);
            currentPowerup = POWERUP_SMALL;
            previousPowerup = currentPowerup;
            runtimePowerup = previousPowerup;
            model.switchBodyAnimations(modelID, powerupParams[runtimePowerup].modelID);
            setHeadAnimation(0);
            reset();
            damageCooldown = 35;
            setPosition2D(Entrance::accessSpawnEntrance(playerID));
            subActionFlag |= SUB_ACTION_INVISIBLE;
        } else {
            Vec3 place = Entrance::accessEntrance(Entrance::spawnEntranceID[playerID], playerID);
            position.x = place.x;
            position.y = place.y;
            u8 type = Entrance::spawnEntrance[playerID]->type;
            if (type != ENTRANCE_DOOR && type != ENTRANCE_SILENT_INVISIBLE_DOOR && type != ENTRANCE_INVISIBLE_DOOR) {
                subActionFlag &= ~SUB_ACTION_INVISIBLE;
                visibleFlag = true;
            }
        }

        viewID = Entrance::spawnEntrance[playerID]->viewID;
        if (local) {
            Stage::loadBackgroundPalettes(viewID);
            StageCamera::setPlayerLighting(playerID);
        }
        Stage::resetPlayerZoom(Entrance::getEntranceZoom(Entrance::spawnEntranceID[playerID]), playerID);
        SND::requestsPaused[playerID] = false;
        purgeInactiveActors();
        beginEntrancePose((EntranceType)Entrance::spawnEntrance[playerID]->type);
        beginEntranceTransition((EntranceType)Entrance::spawnEntrance[playerID]->type);
        cameraMode = CAMERA_FOLLOWS;
        Stage::cameraFocus[playerID] = position;
        Stage::stageLayout->enterView(Stage::cameraFocus[playerID], playerID, false);
        transitionStateStep++;
        if (!Game::isVS())
            SND::loadStageSounds();
        if (!(transition & TRANSITION_CIRCLE_FADE))
            signalUnlocked();
        break;

    case OPENS:
        Stage::respawnObjects(playerID);
        Stage::stageLayout->resetScroll();
        transitionStateStep++;
        // What came down goes on upward, and the other way around.
        if (transition & TRANSITION_CIRCLE_FADE)
            shape = FadeMask::FADE_CIRCLE;
        else if (shape == FadeMask::SLIDE_DOWN)
            shape = FadeMask::SLIDE_UP;
        else if (shape == FadeMask::SLIDE_UP)
            shape = FadeMask::SLIDE_DOWN;
        else
            shape = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(playerID));
        if (Entrance::spawnEntrance[playerID]->flags & ENTRANCE_SUB_SCREEN)
            transition |= TRANSITION_SUB_SCREEN;
        else
            transition &= ~TRANSITION_SUB_SCREEN;
        openPicture(playerID);
        transition &= ~TRANSITION_CIRCLE_FADE;
        Stage::closingPictures &= ~(1 << playerID);

        if (local) {
            bool matchOver = Game::isVS()
                && (physicsFlag & PHYSICS_MATCH_WON || transitionFlag & PlayerBase::TRANSITION_MATCH_LOST);
            if (!matchOver && Stage::getSecondsLeft() != 0) {
                SND::Internal::fadeSeqVolume(127, 1);
                if (!comesBack)
                    SND::playStageBGM(Entrance::getSpawnMusic(playerID));
            }
            GX_SetDispSelect(!(Entrance::spawnEntrance[playerID]->flags & ENTRANCE_SUB_SCREEN));
        }
        break;

    case WAITS_FOR_PICTURE:
        if (unk7B6 == 1) {                          // nothing sets it
            transitEntranceSpawn((EntranceType)Entrance::spawnEntrance[playerID]->type);
        } else if (!(Game::isVS() && transitionFlag & PlayerBase::TRANSITION_MATCH_LOST)
                   && !isPictureOpening(playerID)) {
            shape = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(playerID));
            if (comesBack)
                spawnVSPipe();
            else
                transitEntranceSpawn((EntranceType)Entrance::spawnEntrance[playerID]->type);
        }
        break;
    }
    return true;
}

// What was in the part that the player has left. In Mario vs. Luigi there is only one.
void Player::purgeInactiveActors()
{
    if (Game::isVS())
        return;
    Base* object = ProcessManager::getNextObjectByType(OBJECT_ACTOR, NULL);
    while (object != NULL) {
        StageEntity* entity = (StageEntity*)object;
        if (entity->actorType == ACTOR_STAGE_ENTITY && !entity->isInActiveView())
            entity->destroy(entity->permanentDestroy);
        object = ProcessManager::getNextObjectByType(OBJECT_ACTOR, object);
    }
}

void Player::beginEntranceTransition(EntranceType type)
{
    static void (Player::*const functions[ENTRANCE_TYPE_COUNT])() = {
        NULL,
        NULL,
        &Player::beginExitStandardDoorTransition,
        &Player::beginExitPipeUpTransition,
        &Player::beginExitPipeDownTransition,
        &Player::beginExitPipeLeftTransition,
        &Player::beginExitPipeRightTransition,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        &Player::beginVSPipeTransition,
        &Player::beginExitMiniDoorTransition,
        &Player::beginExitBossDoorTransition,
        &Player::beginExitPipeUpTransition,
        &Player::beginExitPipeDownTransition,
        &Player::beginExitPipeLeftTransition,
        &Player::beginExitPipeRightTransition,
        &Player::beginJumpTransition,
        &Player::beginVineTransition
    };

    rotation.y = getDirectionalRotation(direction);
    diffuse.set(GFX::diffuseColor);
    ambient.set(GFX::ambientColor);
    if (functions[type] != NULL) {
        (this->*functions[type])();
        s16 cooldown = entranceSpawnInvincibleCooldown[type];
        if (cooldown >= 0)
            damageCooldown = cooldown;
    }
}

void Player::transitEntranceSpawn(EntranceType type)
{
    static void (Player::*const functions[ENTRANCE_TYPE_COUNT])() = {
        &Player::spawnDefault,
        &Player::spawnDefault,
        &Player::spawnDoor,
        &Player::spawnPipeUp,
        &Player::spawnPipeDown,
        &Player::spawnPipeLeft,
        &Player::spawnPipeRight,
        &Player::spawnFalling,
        &Player::spawnDefault,
        &Player::spawnDefault,
        &Player::spawnDefault,
        &Player::spawnDefault,
        &Player::spawnDoor,
        &Player::spawnVSPipe,
        &Player::spawnDoor14,
        &Player::spawnDoor15,
        &Player::spawnMiniPipeUp,
        &Player::spawnMiniPipeDown,
        &Player::spawnMiniPipeLeft,
        &Player::spawnMiniPipeRight,
        &Player::spawnJumping,
        &Player::spawnVine
    };

    (this->*functions[type])();
}

void Player::beginEntrancePose(EntranceType type)
{
    switch (type) {
    case ENTRANCE_PIPE_LEFT:
    case ENTRANCE_PIPE_RIGHT:
    case ENTRANCE_MINI_PIPE_LEFT:
    case ENTRANCE_MINI_PIPE_RIGHT:
        if (isShell()) {
            setAnimation(ANIM_SHELL_IN, false, FRAME_RESTART, FX32(1), 0);
            powerupScaleOffset = FX32(1);
        } else {
            setAnimation(ANIM_LOW_WALK, false, FRAME_RESTART, FX32(1), 0);
        }
        break;

    case ENTRANCE_DOOR:
    case ENTRANCE_SILENT_INVISIBLE_DOOR:
    case ENTRANCE_INVISIBLE_DOOR:
        // It comes out of the dark.
        setAnimation(ANIM_DOOR_WALK, false, FRAME_RESTART, FX32(1), 0);
        diffuse.set(0);
        ambient.set(0);
        break;

    default:
        setAnimation(ANIM_WAIT, false, FRAME_RESTART, FX32(1), 0);
        break;
    }
}

// On to where the entrance leads: the world map, another part of the stage or another area.
void Player::transitEntranceWarp(EntranceType type)
{
    u8 node = Entrance::spawnEntrance[linkedPlayerID]->targetWorldmapNode;
    if (node != 0) {
        if (node != 0xFF)
            Save::mainSave.currentWorldmapNode = node - 1;
        Stage::exitLevel(Stage::EXIT_NONE);
    } else if (Entrance::targetAreaID == Stage::loadedAreaID) {
        Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        switchTransitionState(&Player::viewTransitState, NULL);
    } else if (Entrance::targetAreaID == 0xFF) {
        Entrance::targetAreaID = Stage::loadedAreaID;
        switchTransitionState(&Player::areaTransitState, NULL);
    } else {
        Entrance::switchArea();
        updateLocked = true;
    }
}
