// ov008
#include "Game/Game.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Particle.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Std.hpp"
#include "Player/PlayerBase.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldmapActor.hpp"

// How the map is put together from the world's files and the save file, and what has changed since the player left it.

enum {
    FILE_SIGN_ANIMATION = 0x620,
    FILE_SIGN = 0x621,
    FILE_SIGN_PATTERN = 0x622,
    FILE_DISCS = 0x624,
    FILE_DISC_PATTERN = 0x625,
    FILE_CURSOR = 0x629,
    FILE_BLUE_HOUSE = 0x62F,
    FILE_BRIDGE_ANIMATION = 0x674,
    FILE_BRIDGE = 0x675,
    FILE_FINAL_CASTLE_ANIMATION = 0x67B,
    FILE_FINAL_CASTLE = 0x67C,
    FILE_TEXT_WINDOW = 0x681
};

enum {
    POLYGON_ID_MAP = 3,
    POLYGON_ID_CLOSED_PATH = 4,
    POLYGON_ID_TEXT_WINDOW = 14
};

#define BRIDGE_WORLD 7
#define BRIDGE_NODE 6
#define BLUE_HOUSE_NODE 17              // of the first world
#define BLUE_HOUSE_PATH 21

#define SCORE_FOR_ACTOR 50000           // brings back one that was beaten
#define SIGN_TILT -0xE38                // towards the camera

#define NODE_BUILDINGS \
    (WorldmapNode::NODE_IS_TOWER | WorldmapNode::NODE_IS_CASTLE | WorldmapNode::NODE_IS_TOWER_2 \
        | WorldmapNode::NODE_IS_FINAL_CASTLE)

const s32 WorldmapActor::weatherParticles[8] = { -1, -1, -1, 9, 0x11, -1, -1, 0x13 };

const s32 WorldmapActor::emitterParticles[8][2] = {
    { -1, -1 },
    { 0xF, -1 },
    { -1, -1 },
    { 8, -1 },
    { 0x10, -1 },
    { -1, -1 },
    { -1, -1 },
    { 0x12, 7 }
};

const u32 WorldmapActor::houseFiles[4] = {
    WorldMap::FILE_RED_HOUSE, WorldMap::FILE_GREEN_HOUSE, WorldMap::FILE_YELLOW_HOUSE, WorldMap::FILE_HOUSE_BASE
};

const char WorldmapActor::pathNodeFormat[] = "move%02d";
const char WorldmapActor::leftArrowName[] = "mat_move00";
const char WorldmapActor::leftArrowNameA[] = "mat_move0A";
const char WorldmapActor::rightArrowName[] = "mat_move010";
const char WorldmapActor::rightArrowNameB[] = "mat_move0B";

const char* const WorldmapActor::arrowNames[2][2] = {
    { leftArrowName, leftArrowNameA },
    { rightArrowName, rightArrowNameB }
};

const ActorProfile WorldmapActor::profile = { WorldmapActor::construct, 0x13F, 0x125, NULL };

static inline bool isBuildingDone()
{
    return WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & NODE_BUILDINGS
        && WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED && !Game::secretExit;
}

void WorldmapActor::onCleanupResources()
{
}

s32 WorldmapActor::onDestroy()
{
    return true;
}

bool WorldmapActor::onPrepareResources()
{
    u32 world = Save::mainSave.currentWorld;
    s32 mapFile = WorldMap::getModelFile(world, WorldMap::FILE_MAP);
    s32 waysFile = WorldMap::getModelFile(world, WorldMap::FILE_MAP_MOVES);
    mapJointsFile = WorldMap::getModelFile(world, WorldMap::FILE_UNUSED);
    mapTexturesFile = WorldMap::getModelFile(world, WorldMap::FILE_MAP_TEXTURES);
    mapPatternsFile = WorldMap::getModelFile(world, WorldMap::FILE_MAP_PATTERNS);
    treesFile = WorldMap::getModelFile(world, WorldMap::FILE_TREES);
    treesAnimationFile = WorldMap::getModelFile(world, WorldMap::FILE_TREES_ANIMATION);
    treesPatternsFile = WorldMap::getModelFile(world, WorldMap::FILE_TREES_PATTERNS);
    towerFile = WorldMap::getModelFile(world, WorldMap::FILE_TOWER);
    s32 towerAnimationFile = WorldMap::getModelFile(world, WorldMap::FILE_TOWER_ANIMATION);
    castleFile = WorldMap::getModelFile(world, WorldMap::FILE_CASTLE);
    s32 castleAnimationFile = WorldMap::getModelFile(world, WorldMap::FILE_CASTLE_ANIMATION);

    if (!map.create(FS::Cache::getFile(mapFile), 0, 0))
        return false;
    if (mapJointsFile != 0 && !mapJoints.createCtrl(&map.renderObj, FS::Cache::getFile(mapJointsFile), 0, NULL))
        return false;
    if (mapTexturesFile != 0 && !mapTextures.createCtrl(&map.renderObj, FS::Cache::getFile(mapTexturesFile), 0, NULL))
        return false;
    if (mapPatternsFile != 0
        && !mapPatterns.createCtrl(&map.renderObj, FS::Cache::getFile(mapPatternsFile), 0, map.texture))
        return false;

    for (s32 i = 0; i < 2; i++) {
        if (!playerModels[i].create(i, Game::getPlayerPowerup(0), WorldmapPlayerModel::ANIM_WALK))
            return false;
    }
    void* modelFile = FS::Cache::getFile(FILE_CURSOR);
    if (!playerWay.create(modelFile, FS::Cache::getFile(waysFile), 0, 0, 0))
        return false;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        u8 type = WorldMap::spawns[i].type;
        actorTypes[i] = type;
        if (!actorModels[i].create(type))
            return false;
        modelFile = FS::Cache::getFile(FILE_CURSOR);
        if (!actorWays[i].create(modelFile, FS::Cache::getFile(waysFile), 0, 0, 0))
            return false;
    }

    if (treesFile != 0) {
        if (!trees.create(FS::Cache::getFile(treesFile), 0, 0))
            return false;
        if (treesAnimationFile != 0
            && !treesAnimation.createCtrl(&trees.renderObj, FS::Cache::getFile(treesAnimationFile), 0, NULL))
            return false;
        if (treesPatternsFile != 0
            && !treesPatterns.createCtrl(&trees.renderObj, FS::Cache::getFile(treesPatternsFile), 0, trees.texture))
            return false;
    }

    if (towerFile != 0) {
        for (s32 i = TOWER_1; i <= TOWER_2; i++) {
            modelFile = FS::Cache::getFile(towerFile);
            if (!towers[i].create(modelFile, FS::Cache::getFile(towerAnimationFile), 0, 0, 0))
                return false;
        }
    }
    if (castleFile != 0) {
        for (s32 i = CASTLE; i <= FINAL_CASTLE; i++) {
            if (i == FINAL_CASTLE && world == BRIDGE_WORLD) {
                modelFile = FS::Cache::getFile(FILE_FINAL_CASTLE);
                if (!towers[i].create(modelFile, FS::Cache::getFile(FILE_FINAL_CASTLE_ANIMATION), 0, 0, 0))
                    return false;
            } else {
                modelFile = FS::Cache::getFile(castleFile);
                if (!towers[i].create(modelFile, FS::Cache::getFile(castleAnimationFile), 0, 0, 0))
                    return false;
            }
        }
    }

    for (s32 i = 0; i < DISC_MODELS; i++) {
        if (!discs[i].create(FS::Cache::getFile(FILE_DISCS), 0, 0))
            return false;
        if (!discPatterns[i].createCtrl(&discs[i].renderObj, FS::Cache::getFile(FILE_DISC_PATTERN), i,
            discs[i].texture))
            return false;
    }
    for (s32 i = 0; i < WORLDMAP_SIGNS; i++) {
        if (!signs[i].create(FS::Cache::getFile(FILE_SIGN), 0, 0))
            return false;
        if (!signAnimations[i].createCtrl(&signs[i].renderObj, FS::Cache::getFile(FILE_SIGN_ANIMATION), 0, NULL))
            return false;
        if (!signPatterns[i].createCtrl(&signs[i].renderObj, FS::Cache::getFile(FILE_SIGN_PATTERN), 0,
            signs[i].texture))
            return false;
    }
    for (s32 i = 0; i < 4; i++) {
        if (!houses[i].create(FS::Cache::getFile(WorldMap::getModelFile(world, houseFiles[i])), 0, 0))
            return false;
    }
    if (world == 0 && !houses[MODEL_BLUE_HOUSE].create(FS::Cache::getFile(FILE_BLUE_HOUSE), 0, 0))
        return false;
    if (!textWindow.create(FS::Cache::getFile(FILE_TEXT_WINDOW), 0, 0))
        return false;

    bridgeFlags = 0;
    if (world == BRIDGE_WORLD) {
        modelFile = FS::Cache::getFile(FILE_BRIDGE);
        if (!bridge.create(modelFile, FS::Cache::getFile(FILE_BRIDGE_ANIMATION), 0, 0, 0))
            return false;
        bridgeFlags = BRIDGE_EXISTS;
    }
    return true;
}

inline void WorldmapActor::initScene(u32 world)
{
    position.x = 0;
    position.y = 0;
    position.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    unk20E0 = 1;
    scroll.x = FX32(4.25);
    scroll.y = FX32(0.125);
    scroll.z = FX32(16);
    cameraMove.x = FX32(0.125);
    cameraMove.y = FX32(8);
    cameraMove.z = FX32(1);
    textWindowScale.x = 0x190;
    textWindowScale.y = 0x190;
    textWindowScale.z = 0x120;
    pathsUnlock = false;
    housesGo = false;
    houseComes = false;
    saveReasons = 0;
    WorldMap::cameraTargetX = 0;
    cameraZ = 0;
    for (s32 i = 0; i < 2; i++) {
        worldEmitters[i] = 0;
        worldParticles[i] = emitterParticles[world][i];
    }
    for (s32 torch = 0; torch < 2; torch++) {
        for (s32 i = 0; i < 3; i++)
            torchEmitters[torch][i] = 0;
    }
    playerDirection = DIRECTION_DOWN;
    startsMusic = true;
    treesDance = false;
    treesWait = false;
    unk2224 = 0;
    unk22F7 = 0;
    arrows = 0;
    arrowOffset.x = FX32(1);
    arrowOffset.y = FX32(1);
    arrowAngle = 0;
}

inline void WorldmapActor::initLeavesBuilding()
{
    leavesBuilding = false;
    u16 flags = WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags;
    if (!(flags & NODE_BUILDINGS) || !(WorldMap::events & WorldMap::EVENT_FROM_STAGE))
        return;
    leavesBuilding = true;
    WorldMap::playerVisible = false;
    if (flags & WorldmapNode::NODE_IS_TOWER)
        route = ROUTE_TOWER;
    else if (flags & WorldmapNode::NODE_IS_CASTLE)
        route = ROUTE_CASTLE;
    else if (flags & WorldmapNode::NODE_IS_TOWER_2)
        route = ROUTE_TOWER_2;
    else if (flags & WorldmapNode::NODE_IS_FINAL_CASTLE)
        route = ROUTE_FINAL_CASTLE;
}

inline void WorldmapActor::initMap()
{
    NNS_G3dMdlSetMdlPolygonIDAll(textWindow.data, POLYGON_ID_TEXT_WINDOW);
    if (mapPatternsFile != 0)
        mapPatterns.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    pathModel = &map;
    NNS_G3dMdlSetMdlPolygonIDAll(map.data, POLYGON_ID_MAP);
    openPathID = POLYGON_ID_MAP;
    closedPathID = POLYGON_ID_CLOSED_PATH;
    changingPathID = POLYGON_ID_MAP;
    mapID = POLYGON_ID_MAP;
    map.setOwner(this);
    map.setCommandCallback(pathCallback, NULL, NNS_G3D_SBC_MAT, NNS_G3D_SBC_CALLBACK_TIMING_A);
}

inline void WorldmapActor::initPlayer()
{
    playerID = Game::luigiMode;
    playerModel().setAnimation(WorldmapPlayerModel::ANIM_IDLE, false);
    fx32 size = playerScales[Game::getPlayerPowerup(0)];
    playerScale.x = size;
    playerScale.y = size;
    playerScale.z = size;
    playerMini = false;
    if (Game::getPlayerPowerup(0) == POWERUP_MINI)
        playerMini = true;

    playerWay.init(WorldMap::paths[WorldMap::nodes[Save::mainSave.currentWorldmapNode].links[0].path].animation,
        FrameCtrl::ONCE, FX32(1), 0);
    playerWay.setSkipped(true);
    playerBackwards = false;
    playerFrame = 0;
    if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].links[0].flags & WorldmapLink::LINK_BACKWARDS)
        playerFrame = FX32(playerWay.frameController.getFrameCount());
    playerAnimationSpeed = 0x2E20;
    playerFlags = 0;
    keyDelay = 16;
    pipeScale = FX32(0.6875);
}

inline void WorldmapActor::respawnActors()
{
    s32 count = 0;
    s32 score = Save::mainSave.tempScore;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (score >= SCORE_FOR_ACTOR) {
            score -= SCORE_FOR_ACTOR;
            count++;
        }
    }
    Save::mainSave.tempScore = score % SCORE_FOR_ACTOR;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        u32 world = Save::mainSave.actorRespawnWorld;
        if (Save::mainSave.wmActors[world][i].node != MainSave::WorldmapActor::NONE || count == 0)
            continue;
        count--;
        u32 respawnNode = chooseRespawnNode();
        if (respawnNode != MainSave::WorldmapActor::NONE)
            Save::mainSave.wmActors[world][i].node = respawnNode;
    }
}

inline void WorldmapActor::initActors(u32 world)
{
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        u8 actorNode = Save::mainSave.wmActors[world][i].node;
        u8 type = WorldMap::spawns[i].type;
        if (actorNode == MainSave::WorldmapActor::NONE) {
            actorBackwards[i] = -1;
            continue;
        }
        actorModels[i].setAnimation(WorldmapEntityModel::ANIM_IDLE);
        actorWays[i].init(WorldMap::paths[WorldMap::nodes[actorNode].links[0].path].animation,
            FrameCtrl::ONCE, FX32(1), 0);
        actorWays[i].setSkipped(true);
        actorBackwards[i] = false;
        actorFrames[i] = 0;
        if (WorldMap::nodes[actorNode].links[0].flags & WorldmapLink::LINK_BACKWARDS)
            actorFrames[i] = FX32(actorWays[i].frameController.getFrameCount());
        actorTargetFrames[i] = actorFrames[i];
        actorWalking[i] = false;
        Vec3 offset = WorldMap::getActorOffset(type);
        actorOffsets[i].x = offset.x;
        actorOffsets[i].y = offset.y;
        actorOffsets[i].z = offset.z;
        actorWanders[i].x = 0;
        actorWanders[i].y = 0;
        actorWanders[i].z = 0;
        if (type == MainSave::WorldmapActor::HAMMER_BRO) {
            wanderSpeeds[i] = FX32(0.75);
            actorYaws[i] = 0x4000;
            actorYawSpeeds[i] = 0;
        } else {
            actorYaws[i] = 0;
            actorYawSpeeds[i] = 0x2000;
        }
    }
    Save::mainSave.actorRespawnWorld = Save::mainSave.currentWorld;
    unk1E9C.x = 0;
    unk1E9C.y = 0;
    unk1E9C.z = 0;
}

// Those that begin at the arrow.
inline void WorldmapActor::openFirstPaths(u32 world)
{
    for (s32 i = 0; i < 4; i++) {
        u8 path = WorldMap::points[0].paths[0][i];
        if (path == 0)
            break;
        u8& flags = Save::mainSave.pathFlags[world][path];
        if (!(flags & MainSave::PATH_ACTIVATED))
            flags |= MainSave::PATH_ACTIVATED | MainSave::PATH_UNLOCKED;
    }
}

inline void WorldmapActor::initToadHouse(u32 world, s32 house)
{
    s32 houseNode = WorldMap::houses[house].id;
    if (WorldMap::nodes[houseNode].type == NODE_BLUE_TOAD_HOUSE) {
        if (Save::mainSave.completion & MainSave::STORY_COMPLETED) {
            houseFlags[house] = HOUSE_BASE | HOUSE_BLUE;
            Save::mainSave.nodeFlags[0][BLUE_HOUSE_NODE] |= MainSave::NODE_COMPLETED | MainSave::LEVEL_DONE;
            Save::mainSave.pathFlags[0][BLUE_HOUSE_PATH] |= MainSave::PATH_ACTIVATED | MainSave::PATH_UNLOCKED;
        }
        return;
    }
    u8& flags = Save::mainSave.nodeFlags[world][(u8)houseNode];
    if (Save::mainSave.completion & MainSave::STANDARD_LEVELS_COMPLETED || !(flags & MainSave::NODE_COMPLETED))
        houseFlags[house] = HOUSE_SHOWN | HOUSE_BASE;
    else if (flags & MainSave::LEVEL_DONE)
        houseFlags[house] = HOUSE_BASE;
    else {
        flags |= MainSave::TOAD_HOUSE_DONE;
        houseFlags[house] = HOUSE_SHOWN | HOUSE_BASE | HOUSE_CHANGES;
        housesGo = true;
    }
}

// One comes after a stage when the last two digits of the time are the same.
inline void WorldmapActor::initArrowHouse(u32 world, s32 house)
{
    arrowHouse = 0;
    if (Save::mainSave.worldFlags[world] & MainSave::TOAD_HOUSE) {
        if (WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED && node == 0) {
            houseFlags[house] = HOUSE_SHOWN | HOUSE_BASE | HOUSE_CHANGES | HOUSE_LEAVES;
            housesGo = true;
            Save::mainSave.worldFlags[world] &= ~MainSave::TOAD_HOUSE;
        } else
            houseFlags[house] = HOUSE_SHOWN | HOUSE_BASE | HOUSE_LEAVES | HOUSE_AT_ARROW;
        return;
    }
    if (!(WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED)
        || !(WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_HAS_STAR_COINS))
        return;
    s32 lastDigits = Stage::secondsLeftAtEnd % 100;
    for (s32 digit = 1; digit < 10; digit++) {
        if (digit * 11 != lastDigits)
            continue;
        s32 color = MODEL_YELLOW_HOUSE;
        if (digit < 4)
            color = MODEL_RED_HOUSE;
        else if (digit < 7)
            color = MODEL_GREEN_HOUSE;
        Save::mainSave.worldFlags[world] |= MainSave::TOAD_HOUSE;
        Save::mainSave.nodeFlags[world][0] = color;
        houseFlags[house] = HOUSE_SHOWN | HOUSE_BASE | HOUSE_CHANGES;
        houseScale.x = 0;
        houseScale.y = 0;
        houseScale.z = 0;
        houseComes = true;
        break;
    }
}

inline void WorldmapActor::initHouses(u32 world)
{
    for (s32 i = 0; i < WORLDMAP_HOUSES; i++)
        houseFlags[i] = 0;
    houseScale.x = FX32(1);
    houseScale.y = FX32(1);
    houseScale.z = FX32(1);
    for (s32 i = 0; i < WORLDMAP_HOUSES && WorldMap::houses[i].id != -1; i++) {
        if (WorldMap::houses[i].id != 0)
            initToadHouse(world, i);
        else
            initArrowHouse(world, i);
        housePositions[i].x = WorldMap::houses[i].position.x;
        housePositions[i].y = WorldMap::houses[i].position.y;
        housePositions[i].z = WorldMap::houses[i].position.z;
    }
}

inline s32 WorldmapActor::getTower(u8 nodeType) const
{
    switch (nodeType) {
    case NODE_TOWER:
        if (towerFile != 0)
            return TOWER_1;
        break;
    case NODE_TOWER_2:
        if (towerFile != 0)
            return TOWER_2;
        break;
    case NODE_CASTLE:
        if (castleFile != 0)
            return CASTLE;
        break;
    case NODE_FINAL_CASTLE:
        if (castleFile != 0)
            return FINAL_CASTLE;
        break;
    }
    return -1;
}

inline void WorldmapActor::initTowers(u32 world)
{
    towerFalls = false;
    towerIsDown = true;
    for (s32 i = 0; i < WORLDMAP_TOWERS; i++)
        towerFlags[i] = 0;
    for (s32 i = 0; i < WORLDMAP_TOWERS; i++) {
        s32 towerNode = WorldMap::towers[i].id;
        if (towerNode == -1)
            break;
        s32 tower = getTower(WorldMap::nodes[towerNode].type);
        if (tower == -1)
            continue;
        towerFlags[tower] = TOWER_SHOWN;
        towerPositions[tower].x = WorldMap::towers[i].position.x;
        towerPositions[tower].y = WorldMap::towers[i].position.y;
        towerPositions[tower].z = WorldMap::towers[i].position.z;
        u8 flags = Save::mainSave.nodeFlags[world][(u8)towerNode];
        if (!(flags & MainSave::NODE_COMPLETED))
            continue;
        if (flags & MainSave::STANDARD_EXIT) {
            towers[tower].init(TOWER_ANIM_RUIN, FrameCtrl::LOOPING, FX32(1), 0);
            towerFlags[tower] |= TOWER_IS_RUIN | TOWER_FALLEN;
        } else if (isBuildingDone()) {
            towers[tower].init(TOWER_ANIM_FALLS, FrameCtrl::ONCE, FX32(1), 0);
            towerFlags[tower] |= TOWER_IS_RUIN | TOWER_MAKES_SOUND | TOWER_FALLS;
            towerFalls = true;
            towerIsDown = false;
            WorldMap::events |= WorldMap::EVENT_TOWER_DESTROYED;
            saveReasons |= SAVE_TOWER_FELL;
        }
    }
}

// The world's music has all its voices once the bridge is there.
inline void WorldmapActor::initBridge()
{
    if (bridgeFlags == 0)
        return;
    bridgePosition.x = FX32(316);
    bridgePosition.y = 0;
    bridgePosition.z = 0;
    bridge.init(0, FrameCtrl::ONCE, FX32(1), 0);
    if (Save::mainSave.nodeFlags[BRIDGE_WORLD][BRIDGE_NODE] & MainSave::LEVEL_DONE)
        bridge.frameController.currentFrame = FX32(bridge.frameController.getFrameCount());
    bool isThere = false;
    if (Save::mainSave.nodeFlags[BRIDGE_WORLD][BRIDGE_NODE] & MainSave::NODE_COMPLETED) {
        isThere = true;
        bridgeFlags |= BRIDGE_SHOWN;
    }
    SND::Internal::setWorld8AllTracks(isThere);
}

inline void WorldmapActor::noteNewStage(u32 world)
{
    newStageDone = false;
    for (s32 i = 0; i < WorldMap::nodeCount; i++) {
        u8& flags = Save::mainSave.nodeFlags[world][(u8)i];
        if (flags & MainSave::NODE_COMPLETED && !(flags & MainSave::LEVEL_DONE)) {
            flags |= MainSave::LEVEL_DONE;
            newStageDone = true;
        }
    }
}

// Those behind the exit the player took. A sign's path has to be paid for.
inline void WorldmapActor::openPaths(u32 world)
{
    u8 from = Save::mainSave.currentWorldmapNode;
    if (!(WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED)
        || !(Save::mainSave.nodeFlags[world][from] & MainSave::NODE_COMPLETED))
        return;
    for (s32 i = 0; i < 4; i++) {
        u8 path = WorldMap::points[from].paths[Game::secretExit][i];
        if (path == 0)
            break;
        u8& flags = Save::mainSave.pathFlags[world][path];
        if (!(WorldMap::paths[path].flags & WorldmapPath::PATH_HAS_SIGN) && !(flags & MainSave::PATH_ACTIVATED)) {
            flags |= MainSave::PATH_ACTIVATED;
            pathsUnlock = true;
        }
    }
    if (pathsUnlock)
        unlockedNode = WorldMap::points[from].nextNodes[Game::secretExit];
}

static inline void clearName(NNSG3dResName& name)
{
    for (s32 i = 0; i < 16; i++)
        name.name[i] = 0;
}

inline void WorldmapActor::initPaths(u32 world)
{
    for (s32 i = 0; i < PATH_COUNT; i++)
        pathNodes[i] = -1;
    for (s32 i = 0; i < WorldMap::pathCount; i++) {
        NNSG3dResName name;
        clearName(name);
        OS_SPrintf(name.name, pathNodeFormat, i);
        pathNodes[i] = pathModel->getNodeIndex(&name);
        if (pathNodes[i] < 0)
            continue;
        u8& flags = Save::mainSave.pathFlags[world][(u8)i];
        if (flags & MainSave::PATH_UNLOCKED) {
            pathAlphas[i] = PATH_ALPHA_OPEN;
            continue;
        }
        if (WorldMap::paths[(u8)i].flags & WorldmapPath::PATH_SECRET)
            pathAlphas[i] = 0;
        else
            pathAlphas[i] = PATH_ALPHA_CLOSED;
        if (flags & MainSave::PATH_ACTIVATED) {
            flags |= MainSave::PATH_UNLOCKING;
            pathsUnlock = true;
        }
    }
}

inline void WorldmapActor::initArrows()
{
    for (s32 i = 0; i < 2; i++) {
        arrowMaterials[i] = -1;
        for (s32 k = 0; k < 2; k++) {
            NNSG3dResName name;
            clearName(name);
            strcpy(name.name, arrowNames[i][k]);
            s32 material = pathModel->getMaterialIndex(&name);
            if (material >= 0) {
                arrowMaterials[i] = material;
                break;
            }
        }
    }
}

inline void WorldmapActor::initSigns(u32 world)
{
    for (s32 i = 0; i < WORLDMAP_SIGNS; i++)
        signShown[i] = false;
    for (s32 i = 0; i < WORLDMAP_SIGNS; i++) {
        s32 path = WorldMap::signs[i].id;
        if (path == 0)
            break;
        if (Save::mainSave.pathFlags[world][(u8)path] & MainSave::PATH_ACTIVATED)
            continue;
        signShown[i] = true;
        signPositions[i].x = WorldMap::signs[i].position.x;
        signPositions[i].y = WorldMap::signs[i].position.y;
        signPositions[i].z = WorldMap::signs[i].position.z;
        signRotations[i].x = SIGN_TILT;
        signRotations[i].y = 0;
        signRotations[i].z = 0;
        signAnimations[i].init(0, FrameCtrl::ONCE, FX32(1), 0);
        signPatterns[i].init(0, FrameCtrl::ONCE, FX32(1), 0);
        signPatterns[i].setFrame(0);
    }
}

inline void WorldmapActor::chooseFirstState()
{
    if (tryAllCoinsSpent() || tryBowserJr() || tryHousesGo() || tryUnlockPaths(0) || tryActorsWalk() || tryHouseComes())
        return;
    if (!trySaveDialog())
        treesDance = true;
    if (!tryLeaveBuilding())
        setState(STATE_STAND);
}

s32 WorldmapActor::onCreate()
{
    u32 world = Save::mainSave.currentWorld;
    if (!prepareResourcesSafe(0, Memory::gameHeapPtr))
        return false;
    node = Save::mainSave.currentWorldmapNode;
    initScene(world);
    initLeavesBuilding();
    if (weatherParticles[world] != -1)
        Particle::Handler::createParticle(weatherParticles[world], position);
    if (Game::mapFlags & Game::MAP_OFFERS_SAVE)
        saveReasons = SAVE_OFFERED;
    initMap();
    initPlayer();
    respawnActors();
    initActors(world);
    openFirstPaths(world);
    initHouses(world);
    initTowers(world);
    if (WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED && !Game::secretExit)
        Save::mainSave.nodeFlags[world][node] |= MainSave::STANDARD_EXIT;
    initBridge();
    updateDiscs(false);
    noteNewStage(world);
    setCurrentNodeType(node);
    openPaths(world);
    initPaths(world);
    initArrows();
    initSigns(world);
    chooseFirstState();

    if (!treesDance) {
        unk2210 = 0;
        if (treesAnimationFile != 0)
            treesAnimation.init(0, FrameCtrl::ONCE, FX32(1), 0);
        if (treesPatternsFile != 0)
            treesPatterns.init(0, FrameCtrl::ONCE, FX32(1), 0);
    } else
        treesWait = true;
    Game::mapFlags = 0;
    Game::secretExit = 0;
    return true;
}

WorldmapActor::~WorldmapActor()
{
}

WorldmapActor::WorldmapActor()
{
}

Object* WorldmapActor::construct()
{
    return new WorldmapActor;
}
