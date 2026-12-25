// ov008
#include "WorldMap/WorldmapActor.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/View.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMapScene.hpp"
#include "WorldMap/WorldmapBowserJr.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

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

enum { MODEL_FILES = WorldMap::FILE_RED_HOUSE + 1 };
enum { PARTICLE_NODE_OPENS = 0x19, PARTICLE_NODE_SPARKLES = 0x1A };
enum { SFX_ENTER_STAGE = 0x2C, SFX_NODE_OPENS = 0x32 };

const u32 WorldmapActor::towerParticles[WORLDMAP_TOWERS] = { 0x14, 0x14, 0xC, 0xC };

WorldmapActor::StateFunction WorldmapActor::beginFunctions[STATE_COUNT] = {
    &WorldmapActor::beginStand,
    &WorldmapActor::beginGoToStage,
    &WorldmapActor::beginWalk,
    &WorldmapActor::beginWalk,
    &WorldmapActor::beginLeaveBuilding,
    &WorldmapActor::beginEnterBuilding,
    &WorldmapActor::beginEnterStage,
    &WorldmapActor::beginActorsWalk,
    &WorldmapActor::beginActorBeaten,
    &WorldmapActor::beginUnlockPaths,
    &WorldmapActor::beginHousesGo,
    &WorldmapActor::beginHouseComes,
    &WorldmapActor::beginLookAround,
    &WorldmapActor::beginLookBack,
    &WorldmapActor::beginBowserJr,
    &WorldmapActor::beginNextWorld,
    &WorldmapActor::beginOpenSign,
    &WorldmapActor::beginSignDialog,
    &WorldmapActor::beginBridgeRises,
    &WorldmapActor::beginAllCoinsSpent
};

WorldmapActor::StateFunction WorldmapActor::updateFunctions[STATE_COUNT] = {
    &WorldmapActor::updateStand,
    &WorldmapActor::updateGoToStage,
    &WorldmapActor::updateWalk,
    &WorldmapActor::updateWalk,
    &WorldmapActor::updateLeaveBuilding,
    &WorldmapActor::updateEnterBuilding,
    &WorldmapActor::updateEnterStage,
    &WorldmapActor::updateActorsWalk,
    &WorldmapActor::updateActorBeaten,
    &WorldmapActor::updateUnlockPaths,
    &WorldmapActor::updateHousesGo,
    &WorldmapActor::updateHouseComes,
    &WorldmapActor::updateLookAround,
    &WorldmapActor::updateLookBack,
    &WorldmapActor::updateBowserJr,
    &WorldmapActor::updateNextWorld,
    &WorldmapActor::updateOpenSign,
    &WorldmapActor::updateSignDialog,
    &WorldmapActor::updateBridgeRises,
    &WorldmapActor::updateAllCoinsSpent
};

void WorldmapActor::createTowerParticle(s32 tower)
{
    Vec3 place(towerPositions[tower].x, towerPositions[tower].y, towerPositions[tower].z);
    if (tower == FINAL_CASTLE) {
        place.z -= FX32(45);
        fx32 radius = FX32(47);
        Particle::Handler::createParticleRadius(towerParticles[tower], place, &radius);
    } else
        Particle::Handler::createParticle(towerParticles[tower], place);
}

bool WorldmapActor::loadFiles()
{
    u32 world = Save::mainSave.currentWorld;
    for (s32 file = 0; file < MODEL_FILES; file++) {
        if (WorldMap::getModelFile(world, file) != 0)
            FS::Cache::loadFile(WorldMap::getModelFile(world, file), false);
    }
    FS::Cache::loadFile(FILE_CURSOR, false);
    FS::Cache::loadFile(FILE_DISCS, false);
    FS::Cache::loadFile(FILE_DISC_PATTERN, false);
    FS::Cache::loadFile(FILE_SIGN, false);
    FS::Cache::loadFile(FILE_SIGN_ANIMATION, false);
    FS::Cache::loadFile(FILE_SIGN_PATTERN, false);
    FS::Cache::loadFile(FILE_TEXT_WINDOW, false);
    if (world == 0)
        FS::Cache::loadFile(FILE_BLUE_HOUSE, false);
    else if (world == 7) {
        FS::Cache::loadFile(FILE_BRIDGE, false);
        FS::Cache::loadFile(FILE_BRIDGE_ANIMATION, false);
        FS::Cache::loadFile(FILE_FINAL_CASTLE, false);
        FS::Cache::loadFile(FILE_FINAL_CASTLE_ANIMATION, false);
    }
    return true;
}

// The house that came to the arrow gives what its color says.
void WorldmapActor::setCurrentNodeType(s32 node)
{
    u8 type = WorldMap::nodes[node].type;
    u32 world = Save::mainSave.currentWorld;
    if (node == 0 && Save::mainSave.worldFlags[world] & MainSave::TOAD_HOUSE) {
        type = NODE_RED_TOAD_HOUSE;
        switch (Save::mainSave.nodeFlags[world][0]) {
        case 0:
            break;
        case 1:
            type = NODE_GREEN_TOAD_HOUSE;
            break;
        case 2:
            type = NODE_YELLOW_TOAD_HOUSE;
            break;
        }
    }
    Game::currentWorldNode = type;
}

void WorldmapActor::renderTextWindow(fx32 scale)
{
    const PerspView* camera = (const PerspView*)GFX::camera;
    Vec3 place(0, 0, -FX32(16));
    Vec3 size(FX_Mul(textWindowScale.x, scale), FX_Mul(textWindowScale.y, scale), FX32(1));

    Game::modelMatrix = GFX::cameraRotation;
    MTX_MultVec43(&place, &Game::modelMatrix, &place);
    VEC_Add(&place, &camera->position, &place);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, camera->rotation.x, camera->rotation.y, camera->rotation.z);
    NNS_G3dMdlSetMdlAlphaAll(textWindow.data, textWindowScale.z >> 4);
    textWindow.draw(Game::modelMatrix, &size);
}

// Every path is a node of the map's model.
void WorldmapActor::setPathAlpha(NNSG3dRS* rs)
{
    s32 node = NNS_G3dRSGetCurrentVisNodeID(rs);
    s32 material = NNS_G3dRSGetCurrentMatID(rs);
    for (s32 path = 0; path < WorldMap::pathCount; path++) {
        if (node != pathNodes[path])
            continue;
        NNS_G3dMdlSetMdlAlpha(pathModel->data, material, pathAlphas[path]);
        if (pathAlphas[path] == PATH_ALPHA_OPEN)
            NNS_G3dMdlSetMdlPolygonIDAll(pathModel->data, openPathID);
        else if (pathAlphas[path] == PATH_ALPHA_CLOSED)
            NNS_G3dMdlSetMdlPolygonIDAll(pathModel->data, closedPathID);
        else
            NNS_G3dMdlSetMdlPolygonIDAll(pathModel->data, changingPathID);
        return;
    }
    NNS_G3dMdlSetMdlPolygonIDAll(pathModel->data, mapID);
}

void WorldmapActor::pathCallback(NNSG3dRS* rs)
{
    ((WorldmapActor*)rs->pRenderObj->ptrUser)->setPathAlpha(rs);
}

inline u8 WorldmapActor::getStageDisc(s32 node)
{
    for (const WorldmapLink* link = WorldMap::nodes[node].links; link->node != WorldmapLink::END; link++) {
        if (WorldMap::isPathOpen(link->path))
            return DISC_OPEN;
    }
    return DISC_CLOSED;
}

void WorldmapActor::emitSparkles()
{
    s32 count = 0;
    for (s32 i = 0; i < WorldMap::nodeCount; i++) {
        const WorldmapNode& node = WorldMap::nodes[i];
        if (node.type == NODE_BLUE_TOAD_HOUSE || node.type == NODE_ARROW || WorldMap::isNodeDone((u8)i))
            continue;
        u8 disc = getStageDisc(i);
        if (discStates[i] == DISC_OPEN || disc != DISC_OPEN || !(node.flags & WorldmapNode::NODE_SHOWN))
            continue;
        u32& emitter = sparkleEmitters[count++][0];
        emitter = Particle::Handler::runEmitter(emitter, PARTICLE_NODE_SPARKLES, WorldMap::getNodePosition(i),
            NULL, NULL, NULL, NULL);
        if (count >= 2)
            return;
    }
}

inline void WorldmapActor::showNodeOpens(s32 node)
{
    Particle::Handler::createParticle(PARTICLE_NODE_OPENS, WorldMap::getNodePosition(node));
    SND::playSFX(SFX_NODE_OPENS, NULL);
}

// With the story over, Toad houses stay open.
void WorldmapActor::updateDiscs(BOOL effects)
{
    for (s32 i = 0; i < WorldMap::nodeCount; i++) {
        const WorldmapNode& node = WorldMap::nodes[i];
        if (node.type == NODE_BLUE_TOAD_HOUSE) {
            discStates[i] = WorldMap::isNodeDone((u8)i) ? DISC_DONE : DISC_HIDDEN;
        } else if (node.type == NODE_ARROW) {
            if (houseFlags[arrowHouse] & HOUSE_AT_ARROW) {
                discStates[i] = DISC_OPEN;
                if (houseComes) {
                    houseComes = false;
                    showNodeOpens(i);
                }
            } else
                discStates[i] = DISC_ARROW;
        } else if (WorldMap::isNodeDone((u8)i)) {
            if (!(Save::mainSave.completion & MainSave::STANDARD_LEVELS_COMPLETED) && isToadHouse(node.type))
                discStates[i] = DISC_CLOSED;
            else
                discStates[i] = DISC_DONE;
        } else {
            u8 disc = getStageDisc(i);
            if (disc == DISC_OPEN && Save::mainSave.completion & MainSave::STANDARD_LEVELS_COMPLETED
                && isToadHouse(node.type))
                disc = DISC_DONE;
            if (effects && discStates[i] != DISC_OPEN && disc == DISC_OPEN && node.flags & WorldmapNode::NODE_SHOWN)
                showNodeOpens(i);
            discStates[i] = disc;
        }
    }
}

bool WorldmapActor::tryEnterStage()
{
    if (!(Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A))
        return false;
    u8 type = WorldMap::nodes[node].type;
    if (type == NODE_ARROW) {
        if (!(houseFlags[arrowHouse] & HOUSE_AT_ARROW))
            return false;
    } else {
        if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].stage == WORLDMAP_NO_STAGE)
            return false;
        if (WorldMap::isNodeDone(node) && !(Save::mainSave.completion & MainSave::STANDARD_LEVELS_COMPLETED)
            && isToadHouse(type))
            return false;
    }

    if (isToadHouse(type) || type == NODE_ARROW || type == NODE_BLUE_TOAD_HOUSE)
        Game::mapFlags |= Game::MAP_TOAD_HOUSE;
    playerDirection = DIRECTION_UP;
    setState(STATE_ENTER_BUILDING);
    if (type == NODE_TOWER)
        route = ROUTE_TOWER;
    else if (type == NODE_CASTLE)
        route = ROUTE_CASTLE;
    else if (type == NODE_TOWER_2)
        route = ROUTE_TOWER_2;
    else if (type == NODE_FINAL_CASTLE)
        route = ROUTE_FINAL_CASTLE;
    else {
        playerDirection = DIRECTION_DOWN;
        WorldMap::playerCanAct = false;
        setState(STATE_ENTER_STAGE);
    }
    SND::playSFX(SFX_ENTER_STAGE, NULL);
    return true;
}

void WorldmapActor::findActorAtPlayer()
{
    u8 type = MainSave::WorldmapActor::NONE;
    u8 node = Save::mainSave.currentWorldmapNode;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (node == Save::mainSave.wmActors[Save::mainSave.currentWorld][i].node)
            type = WorldMap::spawns[i].type;
    }
    WorldMap::actorAtPlayer = type;
    WorldMap::playerCanAct = true;
}

bool WorldmapActor::tryAllCoinsSpent()
{
    u32 completion = Save::mainSave.completion;
    if (completion & MainSave::TRIGGER_ALL_STAR_COINS_SPENT && !(completion & MainSave::ALL_STAR_COINS_SPENT)) {
        WorldMap::cameraTargetX = WorldMap::getNodeX(Save::mainSave.currentWorldmapNode);
        setState(STATE_ALL_COINS_SPENT);
        return true;
    }
    return false;
}

bool WorldmapActor::tryLeaveBuilding()
{
    if (!leavesBuilding)
        return false;
    leavesBuilding = false;
    setState(STATE_LEAVE_BUILDING);
    return true;
}

bool WorldmapActor::tryActorsWalk()
{
    if (!(WorldMap::worldFlags & WorldInfo::WORLD_ACTORS_MOVE))
        return false;
    setState(STATE_ACTORS_WALK);
    return true;
}

bool WorldmapActor::trySaveDialog()
{
    if (saveReasons != 0) {
        saveReasons = 0;
#ifdef NSMB_PC
        if (PC_value(PC_AUTOSAVE)) {
            PC_saveDue = true;
            return false;
        }
#endif
        WorldMap::showSaveDialog();
    }
    return false;
}

bool WorldmapActor::tryHouseComes()
{
    if (!houseComes)
        return false;
    WorldMap::cameraTargetX = playerPosition.x;
    setState(STATE_HOUSE_COMES);
    return true;
}

bool WorldmapActor::tryHousesGo()
{
    if (!housesGo)
        return false;
    housesGo = false;
    setState(STATE_HOUSES_GO);
    return true;
}

bool WorldmapActor::tryUnlockPaths(fx32 cameraX)
{
    if (!pathsUnlock)
        return false;
    pathsUnlock = false;
    if (cameraX != 0)
        WorldMap::cameraTargetX = cameraX;
    else
        WorldMap::cameraTargetX = WorldMap::getNodeX(Save::mainSave.currentWorldmapNode);
    setState(STATE_UNLOCK_PATHS);
    return true;
}

// True the first time after a stage of this kind.
inline bool WorldmapActor::noteNew(u16& worldFlags, u16 nodeFlag, u16 seen, u16 done)
{
    if (!(WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & nodeFlag) || worldFlags & seen)
        return false;
    worldFlags |= done;
    return true;
}

bool WorldmapActor::tryBowserJr()
{
    u32 world = Save::mainSave.currentWorld;
    u16& worldFlags = Save::mainSave.worldFlags[world];
    bool comes = false;
    if (!(worldFlags & MainSave::BOWSER_JR_START)) {
        worldFlags |= MainSave::BOWSER_JR_START;
        route = ROUTE_START;
        comes = true;
    } else if (WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED && !Game::secretExit) {
        if (noteNew(worldFlags, WorldmapNode::NODE_IS_TOWER, MainSave::BOWSER_JR_TOWER,
                MainSave::BOWSER_JR_TOWER | MainSave::TOWER_FINISHED)) {
            route = ROUTE_TOWER;
            comes = true;
        } else if (noteNew(worldFlags, WorldmapNode::NODE_IS_CASTLE, MainSave::BOWSER_JR_FORTRESS,
                MainSave::BOWSER_JR_FORTRESS | MainSave::FORTRESS_FINISHED)) {
            route = ROUTE_CASTLE;
            comes = true;
        } else if (noteNew(worldFlags, WorldmapNode::NODE_IS_TOWER_2, MainSave::BOWSER_JR_TOWER2,
                MainSave::BOWSER_JR_TOWER2 | MainSave::TOWER2_FINISHED)) {
            route = ROUTE_TOWER_2;
            comes = true;
        } else if (noteNew(worldFlags, WorldmapNode::NODE_IS_FINAL_CASTLE, MainSave::MARIO_EXIT,
                MainSave::MARIO_EXIT | MainSave::FINAL_CASTLE_FINISHED)) {
            route = ROUTE_FINAL_CASTLE;
            comes = true;
        }
    }
    if (comes) {
        if (spawnActor(WorldmapBowserJr::OBJECT_ID, route, NULL, NULL, NULL, NULL) == NULL)
            return false;
        if (!towerFalls)
            WorldMap::events |= WorldMap::EVENT_BOWSER_JR;
        towerFalls = false;
        spawnActor(WorldmapBowserJr::OBJECT_ID, route | WorldmapBowserJr::SETTING_PEACH, NULL, NULL, NULL, NULL);
        setState(STATE_BOWSER_JR);
        return true;
    }

    if (WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED && !Game::secretExit) {
        if (noteNew(worldFlags, WorldmapNode::NODE_IS_TOWER, MainSave::TOWER_FINISHED, MainSave::TOWER_FINISHED))
            saveReasons = SAVE_TOWER_DONE;
        else if (noteNew(worldFlags, WorldmapNode::NODE_IS_CASTLE, MainSave::FORTRESS_FINISHED,
            MainSave::FORTRESS_FINISHED))
            saveReasons = SAVE_TOWER_DONE;
        else if (noteNew(worldFlags, WorldmapNode::NODE_IS_TOWER_2, MainSave::TOWER2_FINISHED,
            MainSave::TOWER2_FINISHED))
            saveReasons = SAVE_TOWER_DONE;
        else if (noteNew(worldFlags, WorldmapNode::NODE_IS_FINAL_CASTLE, MainSave::FINAL_CASTLE_FINISHED,
                MainSave::FINAL_CASTLE_FINISHED))
            saveReasons = SAVE_TOWER_DONE;
    }

    if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_NEXT_WORLD
        && WorldMap::events & WorldMap::EVENT_STAGE_COMPLETED) {
        u32 nextWorld = WorldMap::getNextWorld(world);
        if (!(WorldMap::events & WorldMap::EVENT_TOWER_DESTROYED)
            && Save::mainSave.worldFlags[nextWorld] & MainSave::WORLD_UNLOCKED)
            return false;
        Game::worldMapSettings = nextWorld | WorldMapScene::SETTING_NEXT_WORLD | WorldMapScene::SETTING_OFFERS_SAVE;
        WorldMap::events |= WorldMap::EVENT_NEXT_WORLD;
        setState(STATE_NEXT_WORLD);
        return true;
    }
    return false;
}

void WorldmapActor::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*updateFunction)();
}

void WorldmapActor::setState(s32 newState)
{
    state = newState;
    updateFunction = updateFunctions[newState];
    stateChanged = true;
    WorldMap::playerIdle = false;
}
