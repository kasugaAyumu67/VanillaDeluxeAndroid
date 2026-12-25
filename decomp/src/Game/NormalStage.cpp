// ov054
#include "Game/NormalStage.hpp"
#include "Actors/Door.hpp"
#include "Entity/Actor.hpp"
#include "Game/Entrance.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Game/StageActor.hpp"
#include "Game/StageCamera.hpp"
#include "Game/StageData.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageZoom.hpp"
#include "Game/VBlank.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/UI.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/Pendulum.hpp"
#include "Physics/Platform.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Save.hpp"

fx32 NormalStage::openingZoom;
fx32 NormalStage::entranceZoom;
u8 NormalStage::entrances[2];

#define OBJECT_MEGA_METER 0xA0
#define OBJECT_STAGE_LAYOUT 0x12F
#define OBJECT_STAGE_CAMERA 0x13C
#define OBJECT_ANONYMOUS_ACTOR 0x145

#define FILE_COUNTER_LAYOUT 0x788
#define FILE_COUNTER_PALETTE 0xC0080787
#define FILE_OBJECT_PALETTES 0xC002069D

#define SPAWN_AT_ENTRANCES 0xFF         // the ones where the stage starts
#define OPENING_ZOOM FX32(0.5)          // the picture begins close to the player
#define ZOOM_FRAMES 0x40
#define PLAYERS_APART FX32(16)          // when both come in at the same place
#define SPAWN_MINI_PHYSICS_SHIFT 16     // in the player's settings, with the PlayerSpawnType above
#define FULL_WIDTH FX32(256)
#define HURRY_UP_SECONDS 100
#define FIRST_FREE_TILE 0xE00
#define STAR_COIN_START_ANGLE 0xE434

// The last areas of all have no clock.
#define FIRST_AREA_WITHOUT_CLOCK 0xB0
#define LAST_AREA_WITHOUT_CLOCK 0xB3

namespace {

enum OamFiles {                         // entries of OAM::fileEntries
    OAM_BOTTOM_SCREEN = 0,
    OAM_COUNTERS = 7,
    OAM_COMMON = 9,
    OAM_MESSAGES = 10,
    OAM_MARIO_MESSAGES = 12,
    OAM_LUIGI_MESSAGES = 13,
    OAM_COMMON_2 = 16
};

struct AreaSettings {                   // what a scene was told, as Stage::makeSceneSettings() packs it
    u8 unk0;
    u8 entrance;
    u16 areaID;
};

}

void NormalStage::closeArea()
{
    StageScene::onCloseArea();
    Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, false);
    FS::Cache::Internal::clear(FS::Cache::fileCache1, CACHE_SIZE);
    if (Stage::status & Stage::STATUS_LEAVING)
        FS::Cache::Internal::clear(FS::Cache::fileCache0, CACHE_SIZE);
    Game::setDefaultVBlank();
    if (Game::mapFlags & Game::MAP_STAGE_COMPLETED)
        Save::setLevelStarCoins(Save::mainSave.currentWorld, Save::mainSave.currentWorldmapNode, Stage::starCoins);
}

void NormalStage::unloadFiles()
{
    Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, false);
    FS::Cache::clear();
}

void NormalStage::openArea(StageScene* scene)
{
    FS::Cache::activeFileCache = 1;
    AreaSettings settings = *(AreaSettings*)&scene->settings;
    s32 areaID = settings.areaID;
    if (!Stage::levelStarting) {
        if (areaID != Stage::loadedAreaID) {
            s32 area;
            Stage::splitAreaID(areaID, NULL, NULL, &area);
            Stage::loadedAreaID = areaID;
            Stage::loadedArea = area;
            Stage::loadCurrentArea();
            Stage::startChallengeMode(areaID);
        }
        Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, true);

        entrances[1] = settings.entrance;
        entrances[0] = entrances[1];
        Stage::selectToggle = 0;
        if (entrances[0] == SPAWN_AT_ENTRANCES) {
            if (Game::getStageCheckpoint()) {
                entrances[0] = Stage::stageBlocks.header->entrances[1];
                Game::checkpointCollected = true;
            }
            else {
                entrances[0] = Stage::stageBlocks.header->entrances[0];
                if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE)) {
                    Game::resetStageCheckpoint();
                    Game::checkpointCollected = false;
                }
            }
            entrances[1] = Stage::stageBlocks.header->entrances[1];
            openingZoom = OPENING_ZOOM;
            entranceZoom = Entrance::getEntranceZoom(entrances[Game::localPlayerID]);
        }
        else {
            entranceZoom = Entrance::getEntranceZoom(entrances[Game::localPlayerID]);
            openingZoom = entranceZoom;
        }
        Entrance::setSpawnEntrance(entrances[0], 0);
        Entrance::setSpawnEntrance(entrances[1], 1);
        Entrance::overrideSpawnPosition(0, 0, 0);
        Entrance::overrideSpawnPosition(1, 0, 0);
        SND::loadStageSounds();
    }
    Stage::endingLift[0] = 0;
    Stage::endingLift[1] = 0;
    Stage::restartEvents(Stage::levelStarting);

    UI::bncl = StageScene::counterLayout;
    Stage::actorFreezeFlag = 1 << ACTOR_PLAYER | 1 << ACTOR_STAGE_ENTITY;
    Stage::actorHideFlag = 0;
    StageLayout::updateEnabled = true;
    StageLayout::renderEnabled = true;
    Stage::globalCollisionTrigger = 0;
    if (Stage::levelStarting && Stage::stageBlocks.header->timer != 0)
        Stage::timeLeft = Stage::stageBlocks.header->timer << 12;
    Stage::clockStops = Stage::CLOCK_OPENING;
    if (areaID >= FIRST_AREA_WITHOUT_CLOCK && areaID <= LAST_AREA_WITHOUT_CLOCK)
        Stage::clockStops |= Stage::CLOCK_NOT_USED;
    Stage::endFlags = 0;
    Stage::clearedAtAreaOpen1 = 0;
    StageScene::menuLine = 0;
    Stage::paused = false;
    Stage::busyFlags = Stage::BUSY_OPENING;
    Stage::clearedAtAreaOpen2 = 0;
    Stage::openedWithAllObjects = false;
    scene->dropsKeys[0] = false;
    scene->dropsKeys[1] = false;
    scene->menuScale = 0;
    scene->counterY = 0;
    scene->starCoinScale.x = FX32(1);
    scene->starCoinScale.y = FX32(1);
    scene->starCoinAngle = STAR_COIN_START_ANGLE;
    StageScene::starCoinSwings = false;
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        Stage::openedWithAllObjects = true;

    if (Entrance::spawnEntrance[Game::localPlayerID]->flags & ENTRANCE_SUB_SCREEN) {
#ifdef NSMB_PC
        GX_SetDispSelect(true);     // there is one screen: the level stays on it
#else
        GX_SetDispSelect(false);
#endif
        Entrance::transitionFlags[Game::localPlayerID] |= TRANSITION_SUB_SCREEN;
    }
    else {
        GX_SetDispSelect(true);
        Entrance::transitionFlags[Game::localPlayerID] &= ~TRANSITION_SUB_SCREEN;
    }
    scene->bottomScreen.create();
    u16 backdrop = 0;
    GXS_LoadBGPltt(&backdrop, 0, sizeof(backdrop));

    Stage::anonymousActor = Actor::spawnActor(OBJECT_ANONYMOUS_ACTOR, 0, NULL, NULL, NULL, NULL);
    ActiveCollider::initSystem();
    Platform::listTail = NULL;
    Platform::listHead = NULL;
    Pendulum::listTail = NULL;
    Pendulum::listHead = NULL;

    OAM::setFilesUnloaded();
    OAM::curTileOffset = OAM::prevTileOffset;
    Stage::restoreTextureState();
    scene->particles.init(Particle::Handler::COURSE);
    Stage::loadAreaObjectResources();
    Door::loadModels();
    FS::loadOBJPalette(FILE_COUNTER_PALETTE, 0, false);
    FS::loadOBJExtPalette(FILE_OBJECT_PALETTES, 0xC00, true);
    Stage::loadBackgroundPalettes(Entrance::spawnEntrance[Game::localPlayerID]->viewID);
    Projectiles::init();
    Fireballs::init();

    if (Stage::hasSetting(STAGE_START_AS_MINI)) {
        Game::setPlayerPowerup(0, POWERUP_MINI);
        Game::setPlayerPowerup(1, POWERUP_MINI);
    }
    Stage::spawnPositions[0] = Entrance::accessEntrance(entrances[0], 0);
    if (entrances[0] == entrances[1]) {
        Stage::spawnPositions[1] = Stage::spawnPositions[0];
        Stage::spawnPositions[1].x = Stage::spawnPositions[0].x - PLAYERS_APART;
    }
    else {
        Stage::spawnPositions[1] = Entrance::accessEntrance(entrances[1], 1);
    }
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Stage::cameraFocus[i] = Stage::spawnPositions[i];
        Stage::cameraSpeed[i] = Vec3(0, 0, 0);
    }
    Stage::stageLayout = (StageLayout*)Object::spawnObject(OBJECT_STAGE_LAYOUT, scene, 0, OBJECT_OTHER);

    Stage::requests &= ~Stage::STAGE_WRAPS_AT_FULL_WIDTH;
    Game::WrapType wrapType = Game::WRAP_NONE;
    if (Stage::hasSetting(STAGE_WRAP_AROUND)) {
        fx32 mask = Stage::viewSides[Game::localPlayerID].right - 1;
        if (mask == FULL_WIDTH - 1)
            Stage::requests |= Stage::STAGE_WRAPS_AT_FULL_WIDTH;
        Game::wrapX = mask;
        wrapType = Game::WRAP_SCROLLING;
        if (mask == FULL_WIDTH - 1) {
            mask = 0;
            wrapType = Game::WRAP_STATIC;
        }
        Game::scrollingWrapX = mask;
    }
    Game::wrapType = wrapType;
    StageActor::initWrapFunctions(wrapType);
    ActiveCollider::initFunctions(wrapType);
    PlatformMgr::initFunctions(wrapType);
    CollisionMgr::setupColliderInterworking(wrapType);

    StageCamera::setViewLighting(Entrance::spawnEntrance[Game::localPlayerID]->viewID);
    u32 spawnMask = Game::getPlayerSpawnMask();
    u32 miniPhysics = Stage::hasSetting(STAGE_MINI_PHYSICS);
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Game::setPlayer(NULL, i);
        if (spawnMask & 1 << i) {
            u8 spawnType = Entrance::getEntranceSpawnType(entrances[i]);
            Game::spawnPlayer(i, Game::getPlayerCharacter(i),
                              (miniPhysics & 0xF) << SPAWN_MINI_PHYSICS_SHIFT | spawnType << 24,
                              &Stage::spawnPositions[i], NULL);
        }
    }
    GFX::camera = (StageCamera*)Object::spawnObject(OBJECT_STAGE_CAMERA, scene, 0, OBJECT_OTHER);
    Stage::setupObjects();
    CollisionMgr::onOpenArea();

    Game::fader.setupSceneFading(Fader::FADE_MASK, false, false);
    if (Entrance::transitionFlags[0] & TRANSITION_FROM_MAIN_SCREEN) {
        Entrance::transitionFlags[0] &= ~TRANSITION_FROM_MAIN_SCREEN;
        Game::fader.fadeMaskShape[0] = FadeMask::SLIDE_UP;
        Game::fader.fadeMaskShape[1] = FadeMask::SLIDE_UP;
    }
    else if (Entrance::transitionFlags[0] & TRANSITION_FROM_SUB_SCREEN) {
        Entrance::transitionFlags[0] &= ~TRANSITION_FROM_SUB_SCREEN;
        Game::fader.fadeMaskShape[0] = FadeMask::SLIDE_DOWN;
        Game::fader.fadeMaskShape[1] = FadeMask::SLIDE_DOWN;
    }
    else {
        Game::fader.fadeMaskShape[0] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(0));
        Game::fader.fadeMaskShape[1] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(1));
    }
    Stage::resetZoom(openingZoom);
    if (openingZoom != entranceZoom) {
        for (u8 i = 0; i < Game::PLAYER_MAX; i++)
            Stage::setZoom(entranceZoom, ZOOM_FRAMES, i, 1);
    }
    Stage::stageLayout->resetScroll();
    ViewShaker::create();
    GFX::resetToonTable();
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            player->updateFirstLiquidCollision();
    }
    u8 character = Game::getPlayerCharacter(Game::localPlayerID);
    Actor::spawnActor(OBJECT_STAGE_FX, StageFX::getSettings(StageFX::START, character, Stage::levelStarting),
                      NULL, NULL, NULL, NULL);
    if (Stage::getSecondsLeft() <= HURRY_UP_SECONDS)
        SND::setTempoRatio(TEMPO_HURRY_UP);

    u8 node = Save::mainSave.currentWorldmapNode;
    StageScene::canLeave = false;
    if (Save::mainSave.nodeFlags[Save::mainSave.currentWorld][node] & MainSave::NODE_COMPLETED) {
        if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE))
            StageScene::canLeave = true;
    }
    StageScene::menuForced = false;
    StageScene::textBox.setDefaultBox();
    StageScene::textBox.loadSingleplayerDialogOptions();
    StageScene::textBox.setStandardBox();
    StageScene::shownText = -1;
    Object::spawnObject(OBJECT_MEGA_METER, scene, 0, OBJECT_OTHER);
    scene->oldBottomScreenTheme = Save::mainSave.bottomScreenTheme;
    scene->shownStarCoins = Save::getStarCoinAmount();
    scene->starCoinTimer = 0;
    Stage::levelStarting = false;
    Game::setStageVBlank();
}

void NormalStage::openStage(u32 settings)
{
    AreaSettings area = *(AreaSettings*)&settings;
    FS::Cache::activeFileCache = 1;
    s32 areaID = Stage::prepareStage(area.areaID);
    if (areaID != Stage::loadedAreaID) {
        s32 number;
        Stage::splitAreaID(areaID, NULL, NULL, &number);
        Stage::loadedAreaID = areaID;
        Stage::loadedArea = number;
        Stage::loadCurrentArea();
    }
    Stage::startChallengeMode(areaID);
    SND::Internal::setLuigiSounds(Game::getPlayerCharacter(Game::localPlayerID));
    if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE))
        SND::loadCommonStageMusic();
    else
        SND::loadCommonToadHouseMusic();
    Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, true);

    entrances[1] = area.entrance;
    entrances[0] = entrances[1];
    Stage::selectToggle = 0;
    if (entrances[0] == SPAWN_AT_ENTRANCES) {
        if (Game::getStageCheckpoint()) {
            entrances[0] = Stage::stageBlocks.header->entrances[1];
            Game::checkpointCollected = true;
        }
        else {
            entrances[0] = Stage::stageBlocks.header->entrances[0];
            if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE)) {
                Game::resetStageCheckpoint();
                Game::checkpointCollected = false;
            }
        }
        entrances[1] = Stage::stageBlocks.header->entrances[1];
        if (Game::mapFlags & Game::MAP_TOAD_HOUSE) {
            openingZoom = FX32(1);
            entranceZoom = FX32(1);
        }
        else {
            openingZoom = OPENING_ZOOM;
            entranceZoom = Entrance::getEntranceZoom(entrances[Game::localPlayerID]);
        }
    }
    else {
        entranceZoom = Entrance::getEntranceZoom(entrances[Game::localPlayerID]);
        openingZoom = entranceZoom;
    }
    Entrance::setSpawnEntrance(entrances[0], 0);
    Entrance::setSpawnEntrance(entrances[1], 1);
    Entrance::overrideSpawnPosition(0, 0, 0);
    Entrance::overrideSpawnPosition(1, 0, 0);
    SND::loadStageSounds();
}

void NormalStage::loadFiles()
{
    Stage::setupGraphics();
    for (s32 i = 0; i < 4; i++)
        FS::Cache::loadFile(Stage::backgroundPalettes[i], true);
    for (s32 i = 0; i < 4; i++)
        FS::Cache::loadFile(Stage::objectPalettes[i], true);
    if (Game::getPlayerCharacter(Game::localPlayerID) == MARIO)
        OAM::loadFiles(OAM_MARIO_MESSAGES);
    else
        OAM::loadFiles(OAM_LUIGI_MESSAGES);

    OAM::setFilesUnloaded();
    OAM::curTileOffset = FIRST_FREE_TILE;
    OAM::loadFilesToVRAM(OAM_BOTTOM_SCREEN);
    OAM::loadFilesToVRAM(OAM_COUNTERS);
    OAM::loadFilesToVRAM(OAM_COMMON);
    OAM::loadFilesToVRAM(OAM_MESSAGES);
    if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE))
        OAM::loadFilesToVRAM(OAM_COMMON_2);
    Stage::loadCommonObjectResources();
    OAM::prevTileOffset = OAM::curTileOffset;
    StageLayout::loadCommonTiles();
    StageLayout::setupDisplay();
    StageScene::counterLayout = (BNCL*)FS::Cache::loadFile(FILE_COUNTER_LAYOUT, false);
    StageScene::texts = FS::Cache::loadFile(Font::getScriptFileID(Font::SCRIPT_GAME), false);
    BottomScreen::loadForStage();
    BottomScreen::loadSwappedPalettes();
}
