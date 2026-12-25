// ov052
#include "VS/VSStage.hpp"
#include "Entity/Actor.hpp"
#include "Game/Entrance.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Game/Projectile.hpp"
#include "Game/StageActor.hpp"
#include "Game/StageCamera.hpp"
#include "Game/StageData.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageZoom.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/UI.hpp"
#include "Minigame/Program.hpp"
#include "Net/Net.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/Pendulum.hpp"
#include "Physics/Platform.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#endif

BOOL VSStage::filesLoaded;

#define OBJECT_STAGE_LAYOUT 0x12F
#define OBJECT_VS_STATUS 0x130
#define OBJECT_STAGE_CAMERA 0x13C
#define OBJECT_ANONYMOUS_ACTOR 0x145

#define FILE_PARTICLES 0x6CD
#define FILE_COUNTER_LAYOUT 0xC00E0797
#define FILE_COUNTER_PALETTES 0xC01B
#define FILE_OBJECT_PALETTES 0xC002069D

#define SPAWN_AT_ENTRANCES 0xFF         // the ones where the stage starts
#define OPENING_ZOOM FX32(0.5)          // the picture begins close to the player
#define ZOOM_FRAMES 0x40
#define PLAYERS_APART FX32(16)          // when both come in at the same place
#define SPAWN_MINI_PHYSICS 0x10000      // of the player's settings, with the PlayerSpawnType above
#define FULL_WIDTH FX32(256)
#define HURRY_UP_SECONDS 100
#define FIRST_FREE_TILE 0xE00

namespace {

// The overlays with objects that stages of this mode have.
enum {
    OVERLAY_STAGE_HEAP = 53,
    OVERLAY_BATTLE_STARS = 20,
    OVERLAY_PIPE_ENEMIES = 22,
    OVERLAY_PIRANHA_PLANTS = 32,
    OVERLAY_BULLETS = 42                // Bullet Bills and Bob-ombs
};

enum OamFiles {                         // entries of OAM::fileEntries
    OAM_BOTTOM_SCREEN = 0,
    OAM_VS_COUNTERS = 8,
    OAM_COMMON = 9,
    OAM_VS_MESSAGES = 11,
    OAM_MARIO_MESSAGES = 14,            // that he starts, wins and loses
    OAM_LUIGI_MESSAGES = 15,
    OAM_COMMON_2 = 16
};

struct AreaSettings {                   // what the scene was told, as Stage::makeSceneSettings() packs it
    u8 unk0;
    u8 entrance;
    u16 areaID;
};

}

void VSStage::unloadFiles()
{
    FS::Cache::Internal::clear(FS::Cache::fileCache0, CACHE_SIZE);
    FS::Archive::unmount(FS::Archive::ARCHIVE_2D);
    FS::Archive::unmount(FS::Archive::ARCHIVE_ENEMY);
    void* particles = Minigame::getGameParticleFile();
    if (particles != NULL)
        FS::unloadFile(particles);
    FS::Archive::unmount(FS::Archive::ARCHIVE_MENU_TITLE);
    destroyArchiveHeap();
    FS::Overlay::untrack(OVERLAY_PIPE_ENEMIES);
    FS::Overlay::untrack(OVERLAY_PIRANHA_PLANTS);
    FS::Overlay::untrack(OVERLAY_BULLETS);
    FS::Overlay::untrack(OVERLAY_BATTLE_STARS);
    FS::Overlay::untrack(OVERLAY_STAGE_HEAP);
    FS::setReadModeSafe();
}

void VSStage::closeArea()
{
    StageScene::onCloseArea();
    Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, false);
    FS::Cache::Internal::clear(FS::Cache::fileCache1, CACHE_SIZE);
    SND::setTempoRatio(TEMPO_NORMAL);
}

void VSStage::openArea(StageScene* scene)
{
    FS::Cache::activeFileCache = 1;
    AreaSettings settings = *(AreaSettings*)&scene->settings;
    s32 areaID = settings.areaID;
    Stage::clearBattleStarPoints();
    StageLayout::setupDisplay();
    if (Stage::levelStarting)
        areaID = Stage::prepareStage(areaID);
    if (areaID != Stage::loadedAreaID) {
        s32 area;
        Stage::splitAreaID(areaID, NULL, NULL, &area);
        Stage::loadedAreaID = areaID;
        Stage::loadedArea = area;
        Stage::loadCurrentArea();
    }
    Game::stageObjectBankOverlayProc(Stage::stageBlocks.objectBanks, true);

    // Where each player comes in.
    u8 entrances[Game::PLAYER_MAX];
    entrances[1] = settings.entrance;
    entrances[0] = entrances[1];
    Stage::selectToggle = 0;
    u32 localID = Game::localPlayerID;
    fx32 zoom, targetZoom;
    if (entrances[0] == SPAWN_AT_ENTRANCES) {
        if (Game::getPlayerCharacter(0) == MARIO) {
            entrances[0] = Stage::stageBlocks.header->entrances[0];
            entrances[1] = Stage::stageBlocks.header->entrances[1];
        }
        else {
            entrances[0] = Stage::stageBlocks.header->entrances[1];
            entrances[1] = Stage::stageBlocks.header->entrances[0];
        }
        zoom = OPENING_ZOOM;
        targetZoom = Entrance::getEntranceZoom(entrances[localID]);
    }
    else {
        targetZoom = Entrance::getEntranceZoom(entrances[localID]);
        zoom = targetZoom;
    }
    Entrance::setSpawnEntrance(entrances[0], 0);
    Entrance::setSpawnEntrance(entrances[1], 1);
    Entrance::overrideSpawnPosition(0, 0, 0);
    Entrance::overrideSpawnPosition(1, 0, 0);
    Stage::endingLift[0] = 0;
    Stage::endingLift[1] = 0;
    SND::resetState();
    Stage::restartEvents(Stage::levelStarting);

    UI::bncl = StageScene::counterLayout;
    Stage::actorFreezeFlag = Stage::FREEZE_ACTORS;
    Stage::actorHideFlag = 0;
    StageLayout::updateEnabled = true;
    StageLayout::renderEnabled = true;
    Stage::globalCollisionTrigger = 0;
    if (Stage::levelStarting && Stage::stageBlocks.header->timer != 0)
        Stage::timeLeft = Stage::stageBlocks.header->timer << 12;
    Stage::clockStops = Stage::CLOCK_OPENING;
    if (Game::isVS())
        Stage::clockStops |= Stage::CLOCK_VS;
    StageScene::menuLine = 0;
    Stage::clearedAtAreaOpen1 = 0;
    Stage::paused = false;
    Stage::busyFlags = Stage::BUSY_OPENING;
    Stage::clearedAtAreaOpen2 = 0;
    Stage::endFlags = 0;
    Stage::openedWithAllObjects = false;
    scene->dropsKeys[0] = false;
    scene->dropsKeys[1] = false;
    scene->menuScale = 0;
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        Stage::openedWithAllObjects = true;

    if (Entrance::spawnEntrance[localID]->flags & ENTRANCE_SUB_SCREEN) {
        GX_SetDispSelect(false);
        Entrance::transitionFlags[localID] |= TRANSITION_SUB_SCREEN;
    }
    else {
        GX_SetDispSelect(true);
        Entrance::transitionFlags[localID] &= ~TRANSITION_SUB_SCREEN;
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
    Stage::loadAreaObjectResources();
    FS::loadFileLZ77(FILE_COUNTER_PALETTES, (void*)(GX_PLTT + 0x200));
    FS::loadOBJExtPalette(FILE_OBJECT_PALETTES, 0xC00, true);
    Stage::loadBackgroundPalettes(Entrance::spawnEntrance[localID]->viewID);
    Projectiles::init();
    scene->particles.init(Particle::Handler::COURSE);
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
        fx32 mask = Stage::viewSides[localID].right - 1;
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
    u32 miniPhysics = Stage::hasSetting(STAGE_MINI_PHYSICS) ? SPAWN_MINI_PHYSICS : 0;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Game::setPlayer(NULL, i);
        if (spawnMask & 1 << i) {
            u8 spawnType = Entrance::getEntranceSpawnType(entrances[i]);
            Game::spawnPlayer(i, Game::getPlayerCharacter(i), miniPhysics | spawnType << 24, &Stage::spawnPositions[i], NULL);
        }
    }
    GFX::camera = (StageCamera*)Object::spawnObject(OBJECT_STAGE_CAMERA, scene, 0, OBJECT_OTHER);
    Stage::setupObjects();
    CollisionMgr::onOpenArea();

    Game::fader.setupSceneFading(Fader::FADE_MASK, false, false);
    Game::fader.fadeMaskShape[0] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(0));
    Game::fader.fadeMaskShape[1] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(1));
    Stage::resetZoom(zoom);
    if (zoom != targetZoom) {
        for (u8 i = 0; i < Game::PLAYER_MAX; i++)
            Stage::setZoom(targetZoom, ZOOM_FRAMES, i, 1);
    }
    Stage::stageLayout->resetScroll();
    ViewShaker::create();
    GFX::resetToonTable();
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            player->updateFirstLiquidCollision();
    }
    Actor::spawnActor(OBJECT_STAGE_FX,
                      StageFX::getSettings(StageFX::START, Game::getPlayerCharacter(localID), Stage::levelStarting),
                      NULL, NULL, NULL, NULL);
    if (Stage::getSecondsLeft() <= HURRY_UP_SECONDS)
        SND::setTempoRatio(TEMPO_HURRY_UP);

    StageScene::canLeave = false;
    StageScene::menuForced = false;
    StageScene::textBox.setDefaultBox();
    StageScene::textBox.loadMultiplayerDialogOptions();
    StageScene::textBox.setStandardBox();
    StageScene::shownText = -1;
    scene->clearsFiles = false;
    Object::spawnObject(OBJECT_VS_STATUS, scene, 0, OBJECT_OTHER);
    Stage::levelStarting = false;
}

void VSStage::loadFiles()
{
    Game::mapFlags = 0;
    Stage::setupGraphics();
    FS::Overlay::load(OVERLAY_PIPE_ENEMIES);
    FS::Overlay::load(OVERLAY_PIRANHA_PLANTS);
    FS::Overlay::load(OVERLAY_BULLETS);
    FS::Overlay::load(OVERLAY_BATTLE_STARS);
    FS::Overlay::load(OVERLAY_STAGE_HEAP);

    FS::Archive::mountBack(FS::Archive::ARCHIVE_MENU_TITLE, NULL);
    createArchiveHeap();
    FS::Archive::mountBack(FS::Archive::ARCHIVE_2D, getArchiveHeap());
    FS::Archive::mountBack(FS::Archive::ARCHIVE_ENEMY, getArchiveHeap());
    for (s32 i = 0; i < 4; i++)
        FS::Cache::loadFile(Stage::backgroundPalettes[i], true);
    for (s32 i = 0; i < 4; i++)
        FS::Cache::loadFile(Stage::objectPalettes[i], true);
    if (vsCharacters[Net::localAid] == MARIO)
        OAM::loadFiles(OAM_MARIO_MESSAGES);
    else
        OAM::loadFiles(OAM_LUIGI_MESSAGES);

    Game::setPlayerCount(2);
    Game::setPlayerSpawnMask(3);
    OAM::setFilesUnloaded();
    OAM::curTileOffset = FIRST_FREE_TILE;
    OAM::loadFilesToVRAM(OAM_BOTTOM_SCREEN);
    OAM::loadFilesToVRAM(OAM_VS_COUNTERS);
    OAM::loadFilesToVRAM(OAM_COMMON);
    OAM::loadFilesToVRAM(OAM_COMMON_2);
#ifdef NSMB_PC
    PC_setupHeadPictures();
#endif
    OAM::loadFilesToVRAM(OAM_VS_MESSAGES);
    Stage::loadCommonObjectResources();
    OAM::prevTileOffset = OAM::curTileOffset;
    StageLayout::loadCommonTiles();
    Minigame::setGameParticleFile((SPLArcHdr*)FS::loadExtFile(FILE_PARTICLES));
    StageScene::counterLayout = (BNCL*)FS::Cache::loadFile(FILE_COUNTER_LAYOUT, false);
    StageScene::texts = FS::Cache::loadFile(Font::getScriptFileID(Font::SCRIPT_VS), false);
}
