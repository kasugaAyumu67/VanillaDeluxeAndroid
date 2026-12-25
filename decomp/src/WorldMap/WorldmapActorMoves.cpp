// ov008
#include "Game/Game.hpp"
#include "Game/StageData.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldmapActor.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// The states in which the player stands, walks, and goes into stages and out of them.

enum {
    SFX_PIPE_WALK = 0x13,
    SFX_ARRIVES = 0x16,
    SFX_JUMP = 0x17,
    SFX_PIPE = 0x18,
    SFX_TOWER_OPENS = 0x1D
};

#define JUMP_SPEED FX32(1.0 / 256)
#define SCALE_SPEED FX32(1.0 / 64)      // while the player goes into a building or comes out
#define PIPE_END_FRAMES 30
#define KEY_DELAY 16

const u32 WorldmapActor::dustParticles[2] = { 0x15, 0x16 };
const u32 WorldmapActor::jumpParticles[2] = { 0xD, 0xE };

const u32 WorldmapActor::directionKeys[4] = { PAD_KEY_DOWN, PAD_KEY_RIGHT, PAD_KEY_UP, PAD_KEY_LEFT };

const fx32 WorldmapActor::playerScales[7] = {
    FX32(1), FX32(1.5), FX32(1.5), FX32(8), FX32(0.625), FX32(1.5), FX32(1.5)
};

const u32 WorldmapActor::stepSounds[8] = { 0x12, 0x14, 0x12, 0x12, 0x15, 0x12, 0x12, 0x12 };

inline void WorldmapActor::scalePlayer(fx32 scale)
{
    playerScale.x = scale;
    playerScale.y = scale;
    playerScale.z = scale;
}

inline void WorldmapActor::updateBuildingScale()
{
    if (step->flags & WorldmapStep::STEP_ENTERS) {
        if (buildingScale != 0)
            buildingScale -= SCALE_SPEED;
    } else if (step->flags & WorldmapStep::STEP_LEAVES) {
        if (buildingScale < FX32(1))
            buildingScale += SCALE_SPEED;
    }
    scalePlayer(FX_Mul(playerScales[Game::getPlayerPowerup(0)], buildingScale));
}

inline void WorldmapActor::openTower(s32 tower, u32 flag)
{
    u32 animation = TOWER_ANIM_OPENS;
    if (towerFlags[tower] & TOWER_IS_RUIN)
        animation = TOWER_ANIM_RUIN_OPENS;
    towers[tower].init(animation, FrameCtrl::ONCE, FX32(1), 0);
    towerFlags[tower] |= flag;
}

inline void WorldmapActor::emitJump()
{
    Particle::Handler::createParticle(jumpParticles[playerMini], playerPosition);
}

// ---------------------------------------------------------------- into a stage

void WorldmapActor::updateEnterStage()
{
    if (--timer == 0)
        setState(STATE_GO_TO_STAGE);
}

void WorldmapActor::beginEnterStage()
{
    playerModel().setAnimation(WorldmapPlayerModel::ANIM_ENTER, false);
    timer = 20;
}

enum { ENTER_WAIT, ENTER_WALK, ENTER_WAIT_2 };

void WorldmapActor::updateEnterBuilding()
{
    switch (phase) {
    case ENTER_WAIT:
        if (--timer == 0) {
            SND::playSFX(SFX_JUMP, NULL);
            emitJump();
            playerModel().setAnimation(WorldmapPlayerModel::ANIM_WALK, false);
            phase = ENTER_WALK;
        }
        break;
    case ENTER_WALK: {
        updateBuildingScale();
        if (!walkPlayer(0))
            break;
        u8 tower = step->flags & WorldmapStep::TOWER_MASK;
        openTower(tower, TOWER_OPENED);
        createTowerParticle(tower);
        SND::playSFX(SFX_TOWER_OPENS, NULL);
        timer = 20;
        WorldMap::playerVisible = false;
        phase = ENTER_WAIT_2;
        break;
    }
    case ENTER_WAIT_2:
        if (--timer == 0)
            WorldMap::entersStage = true;
        break;
    }
}

inline void WorldmapActor::initWay(u8 path)
{
    playerWay.init(WorldMap::paths[path].animation, FrameCtrl::ONCE, FX32(1), 0);
    if (playerBackwards) {
        playerFrame = FX32(playerWay.frameController.getFrameCount());
        playerTargetFrame = 0;
    } else {
        playerFrame = 0;
        playerTargetFrame = FX32(playerWay.frameController.getFrameCount());
    }
}

void WorldmapActor::beginEnterBuilding()
{
    playerBackwards = false;
    step = WorldMap::routes[route];
    initWay(step->path);
    buildingScale = FX32(1);
    playerModel().setAnimation(WorldmapPlayerModel::ANIM_IDLE, false);
    playerModel().model.setAnimationSpeed(playerAnimationSpeed);
    dustEmitters[0] = 0;
    lastY[0] = playerPosition.y + 2 * JUMP_SPEED;
    playerJumps = true;
    playerDirection = DIRECTION_OF_WAY;
    timer = 30;
    stateValue = 0;
    phase = ENTER_WAIT;
}

// ---------------------------------------------------------------- out of a building

enum { LEAVE_WAIT, LEAVE_WALK, LEAVE_DONE };

void WorldmapActor::updateLeaveBuilding()
{
    switch (phase) {
    case LEAVE_WAIT: {
        if (!WorldMap::playerCanAct)
            break;
        bool opens = false;
        if (!(WorldMap::events & WorldMap::EVENT_TOWER_DESTROYED))
            opens = true;
        if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_NEXT_WORLD) {
            if (!(WorldMap::events & WorldMap::EVENT_NEXT_WORLD))
                opens = true;
        } else
            opens = true;
        if (opens)
            openTower(step->flags & WorldmapStep::TOWER_MASK, TOWER_OPENED);
        WorldMap::playerVisible = true;
        phase = LEAVE_WALK;
        break;
    }
    case LEAVE_WALK: {
        updateBuildingScale();
        if (!walkPlayer(0))
            break;
        u32 nextWorld = WorldMap::getNextWorld(Save::mainSave.currentWorld);
        step++;
        bool goesOn = WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_NEXT_WORLD
            && WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED
            && (WorldMap::events & WorldMap::EVENT_TOWER_DESTROYED
                || !(Save::mainSave.worldFlags[nextWorld] & MainSave::WORLD_UNLOCKED));
        if (goesOn && step->path != WorldmapStep::END) {
            startStep();
            phase = LEAVE_WALK;
            emitJump();
            break;
        }
        if (step->path != WorldmapStep::END) {
            SND::playSFX(SFX_ARRIVES, NULL);
            emitJump();
        }
        stopPlayer();
        if (goesOn)
            WorldMap::goToNextWorld();
        else {
            trySaveDialog();
            setState(STATE_STAND);
        }
        phase = LEAVE_DONE;
        break;
    }
    }
}

void WorldmapActor::beginLeaveBuilding()
{
    step = WorldMap::routes[route];
    startStep();
    buildingScale = FX32(1) - playerWay.frameController.getFrameCount() * SCALE_SPEED;
    if (buildingScale < 0)
        buildingScale = 0;
    playerModel().setAnimation(WorldmapPlayerModel::ANIM_WALK, false);
    playerModel().model.setAnimationSpeed(playerAnimationSpeed);
    phase = LEAVE_WAIT;
}

void WorldmapActor::startStep()
{
    if (step->flags & WorldmapStep::STEP_BACKWARDS)
        playerBackwards = true;
    else
        playerBackwards = false;
    initWay(step->path);
    dustEmitters[0] = 0;
    lastY[0] = playerPosition.y + 2 * JUMP_SPEED;
    playerJumps = true;
    playerDirection = DIRECTION_OF_WAY;
    stateValue = 0;
}

// ---------------------------------------------------------------- from node to node

void WorldmapActor::stopPlayer()
{
    playerFrame = playerTargetFrame;
    playerModel().setAnimation(WorldmapPlayerModel::ANIM_IDLE, false);
    playerFlags = 0;
    scalePlayer(playerScales[Game::getPlayerPowerup(0)]);
}

bool WorldmapActor::walkPlayer(u32 effects)
{
    fx32 step = playerPosition.y - lastY[0];
    lastY[0] = playerPosition.y;
    if (stateValue == 0) {
        playerFlags &= ~PLAYER_FROZEN;
        if (playerJumps == true) {
            if (playerID == MARIO)
                playerFlags |= PLAYER_FROZEN;
            if (MATH_ABS(step) < JUMP_SPEED) {
                if (effects & WALK_LANDS)
                    emitJump();
                playerJumps = false;
            }
        } else {
            if (step > JUMP_SPEED) {
                if (effects & WALK_JUMPS)
                    emitJump();
                playerJumps = true;
                SND::playSFX(SFX_JUMP, NULL);
            } else
                dustEmitters[0] = Particle::Handler::runEmitter(dustEmitters[0], dustParticles[playerMini], playerPosition,
                    NULL, NULL, NULL, NULL);
            if (playerModel().model.animationPassing(7) || playerModel().model.animationPassing(38))
                SND::playSFX(stepSounds[Save::mainSave.currentWorld], NULL);
        }
    }

    if (playerFrame > playerTargetFrame) {
        playerFrame -= FX32(1);
        return playerFrame <= playerTargetFrame;
    }
    playerFrame += FX32(1);
    return playerFrame >= playerTargetFrame;
}

inline fx32 WorldmapActor::getPipeEnd() const
{
    return FX32(playerWay.frameController.getFrameCount() - PIPE_END_FRAMES);
}

void WorldmapActor::updateWalk()
{
    if (stateValue != 0) {
        if (playerFrame > FX32(PIPE_END_FRAMES) && playerFrame < getPipeEnd())
            SND::playSFXContinuous(SFX_PIPE_WALK, NULL);
        if (playerFrame > playerTargetFrame) {
            if (playerFrame == FX32(PIPE_END_FRAMES))
                SND::playSFX(SFX_PIPE, NULL);
        } else if (playerFrame == getPipeEnd())
            SND::playSFX(SFX_PIPE, NULL);
    }
    if (!walkPlayer(WALK_JUMPS | WALK_LANDS))
        return;

    s32 ways = 0;
    if (state == STATE_WALK && WorldMap::nodes[node].flags & WorldmapNode::NODE_WALK_THROUGH) {
        for (const WorldmapLink* next = WorldMap::nodes[node].links; next->node != WorldmapLink::END; next++) {
            if (next->node == (u8)Save::mainSave.currentWorldmapNode)
                continue;
            if (WorldMap::isPathOpen(next->path) || WorldMap::paths[next->path].flags & WorldmapPath::PATH_HAS_SIGN) {
                link = next;
                ways++;
            }
        }
    }
    if (ways == 1) {
        beginWalk();
        return;
    }

    SND::playSFX(SFX_ARRIVES, NULL);
    stopPlayer();
    setState(STATE_STAND);
    Save::mainSave.currentWorldmapNode = node;
    setCurrentNodeType(node);
    findActorAtPlayer();
    WorldMap::events &= ~WorldMap::EVENT_PLAYER_WALKS;
    Stage::startChallengeMode(WorldMap::nodes[Save::mainSave.currentWorldmapNode].stage);
}

void WorldmapActor::beginWalk()
{
    u8 path;
    WorldMap::events |= WorldMap::EVENT_PLAYER_WALKS;
    if (state == STATE_WALK) {
        node = link->node;
        path = link->path;
        if (link->flags & WorldmapLink::LINK_BACKWARDS)
            playerBackwards = true;
        else
            playerBackwards = false;
    } else {
        node = WorldMap::wayBackNode;
        playerBackwards = WorldMap::wayBackBackwards;
        path = WorldMap::wayBackPath;
    }
    initWay(path);
    WorldMap::wayBackNode = Save::mainSave.currentWorldmapNode;
    WorldMap::wayBackBackwards = playerBackwards ^ 1;
    WorldMap::wayBackPath = path;
    stateValue = 0;

    fx32 speed = playerAnimationSpeed;
    if (WorldMap::paths[path].flags & WorldmapPath::PATH_IS_PIPE) {
        playerModel().setAnimation(WorldmapPlayerModel::ANIM_PIPE, false);
        playerFlags = PLAYER_IN_PIPE;
        playerWay.setFrame(0);
        playerScale.x = pipeScale;
        playerScale.z = pipeScale;
        playerBackwards = false;
        SND::playSFX(SFX_PIPE, NULL);
        stateValue = 1;
    } else {
        playerModel().setAnimation(WorldmapPlayerModel::ANIM_WALK, false);
        playerFlags = 0;
    }
    playerModel().model.setAnimationSpeed(speed);
    dustEmitters[0] = 0;
    lastY[0] = playerPosition.y;
    playerJumps = false;
    playerDirection = DIRECTION_OF_WAY;
}

void WorldmapActor::updateGoToStage()
{
    if (--timer == 0)
        WorldMap::entersStage = true;
}

void WorldmapActor::beginGoToStage()
{
    timer = 20;
}

// ---------------------------------------------------------------- standing

inline void WorldmapActor::askForStarCoins(bool affordable, u8 direction)
{
    WorldMap::playerCanAct = false;
    signAffordable = affordable;
    playerDirection = direction;
    setState(STATE_SIGN_DIALOG);
}

void WorldmapActor::updateStand()
{
    u32 world = Save::mainSave.currentWorld;
    if (!WorldMap::playerCanAct)
        return;
    WorldMap::playerIdle = true;
#ifdef NSMB_PC
    PC_autosave();
#endif
    if (startsMusic) {
        startsMusic = false;
        treesWait = false;
        SND::playBGM(WorldMap::getMusic(world), false);
    }
    if (WorldMap::nextWorld != -1)
        return;
    if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_START) {
        WorldMap::showPauseMenu();
        return;
    }
    if (tryEnterStage())
        return;
    if (Input::getPressedKeys(Input::localConsoleID) & (PAD_BUTTON_L | PAD_BUTTON_R)) {
        WorldMap::playerCanAct = false;
        setState(STATE_LOOK_AROUND);
        WorldMap::cameraTargetX = playerPosition.x;
        if (WorldMap::cameraTargetX < WorldMap::getLeftLimit(world))
            WorldMap::cameraTargetX = WorldMap::getLeftLimit(world);
        else if (WorldMap::cameraTargetX > WorldMap::getRightLimit(world))
            WorldMap::cameraTargetX = WorldMap::getRightLimit(world);
        return;
    }

    u32 keys = Input::getHeldKeys(Input::localConsoleID) & PAD_PLUS_KEY_MASK;
    if (keys == 0 && !(Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A)) {
        keyDelay = KEY_DELAY;
        return;
    }
    if (keyDelay != 0) {
        keyDelay--;
        keys = Input::getPressedKeys(Input::localConsoleID) & PAD_PLUS_KEY_MASK;
    }
    if (keys & PAD_KEY_RIGHT)
        playerDirection = DIRECTION_RIGHT;
    else if (keys & PAD_KEY_LEFT)
        playerDirection = DIRECTION_LEFT;
    else if (keys & PAD_KEY_UP)
        playerDirection = DIRECTION_UP;
    else if (keys & PAD_KEY_DOWN)
        playerDirection = DIRECTION_DOWN;

    const WorldmapLink* way = WorldMap::nodes[Save::mainSave.currentWorldmapNode].links;
    for (; way->node != WorldmapLink::END; way++) {
        u8 direction = way->flags & WorldmapLink::DIRECTION_MASK;
        bool chosen = false;
        if (way->flags & WorldmapLink::LINK_A_BUTTON) {
            if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A)
                chosen = true;
        } else if (keys == directionKeys[direction])
            chosen = true;
        if (!chosen)
            continue;

        u8 path = way->path;
        if (WorldMap::isPathOpen(path)) {
            link = way;
            keyDelay = KEY_DELAY;
            WorldMap::playerCanAct = false;
            setState(STATE_WALK);
            return;
        }
        if (!(WorldMap::paths[path].flags & WorldmapPath::PATH_HAS_SIGN))
            continue;
        signCost = WorldMap::paths[path].cost;
        if ((u32)signCost > Save::getStarCoinAmount()) {
            askForStarCoins(false, direction);
            continue;
        }
        for (s32 i = 0; i < WORLDMAP_SIGNS; i++) {
            if (path == WorldMap::signs[i].id) {
                sign = i;
                signPath = path;
                unlockedNode = way->node;
                askForStarCoins(true, direction);
                break;
            }
        }
    }
}

void WorldmapActor::beginStand()
{
    WorldMap::playerVisible = true;
}
