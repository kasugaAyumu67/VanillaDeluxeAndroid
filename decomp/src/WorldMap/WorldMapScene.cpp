// ov008
#include "WorldMap/WorldMapScene.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Game/OptionsMenu.hpp"
#include "Game/StageData.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/SubScroll.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"
#include "WorldMap/Display.hpp"
#include "WorldMap/WorldMapPictures.hpp"
#include "WorldMap/WorldOverview.hpp"
#include "WorldMap/WorldmapActor.hpp"
#include "WorldMap/WorldmapBowserJr.hpp"
#include "WorldMap/WorldmapEntityModel.hpp"
#include "WorldMap/WorldmapPlayerModel.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#define HUD_PIECE(piece, draws) do { PCHud hudPiece(piece); draws; } while (0)
#else
#define HUD_PIECE(piece, draws) draws
#endif

TextBox WorldMapScene::textBox;

#define SFX_COUNT_DOWN 0xED

#define ACTOR_WORLD_MAP 0x13F
#define OBJECT_WORLD_MAP_HUD 0x141
#define OBJECT_WORLD_MAP_CAMERA 0x142

#define FILE_LOWER_SCREEN_TILES 0x73B
#define FILE_LOWER_SCREEN_PALETTE 0x73C
#define FILE_LOWER_SCREEN_FRAME 0x76F
#define FILE_OBJ_PALETTE 0x780
#define FILE_LAYOUT 0x781

#define LOWER_SCREEN_LIFT 4                     // pixels
#define COUNTER_FLAGS OAM::CounterFlags(OAM::UPDATE_SHADOW | OAM::NO_LEADING_ZEROS)
#define STAR_COIN_COUNT_FRAMES 4
#define STAR_COIN_REST_ANGLE 0xE434
#define STAR_COIN_SWING_SPEED 0xCCC

// Objects of the main screen's layout.
#define PLACE_FRAME 0
#define PLACE_WORLD 1
#define PLACE_NODE 2
#define PLACE_STAR_COIN_COUNTER 6
#define PLACE_INVENTORY 7
#define PLACE_STAR_COIN 10
#define PLACE_CHALLENGE_MODE 11
#define PLACE_NO_STAR_COINS 12

const ObjectProfile WorldMapScene::profile = { WorldMapScene::construct, 9, 0x126 };

const u8 WorldMapScene::lastMenuLines[2] = { LINE_COUNT - 2, LINE_COUNT - 1 };

const WorldMapScene::WorldWay WorldMapScene::worldWays[9] = {
    { 0, 1, MainSave::WORLD_PATH_12 },
    { 1, 2, MainSave::WORLD_PATH_23 },
    { 1, 3, MainSave::WORLD_PATH_24 },
    { 2, 4, MainSave::WORLD_PATH_35 },
    { 3, 4, MainSave::WORLD_PATH_45 },
    { 4, 5, MainSave::WORLD_PATH_56 },
    { 4, 6, MainSave::WORLD_PATH_57 },
    { 5, 7, MainSave::WORLD_PATH_68 },
    { 6, 7, MainSave::WORLD_PATH_78 }
};

const s32 WorldMapScene::startAreas[4] = { 0xB1, 0xB0, 0xB2, 0xB1 };

const u32 WorldMapScene::themeFiles[5] = { 0x76A, 0x76C, 0x76B, 0x76D, 0x76E };

const u8 WorldMapScene::fogTable[32] = {
    0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60,
    64, 68, 72, 76, 80, 84, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124
};

const u32 WorldMapScene::starCoinObjects[3] = { 3, 4, 5 };

const GXOamAttr* const WorldMapScene::nodePictures[24] = {
    WorldMapPictures::arrow, WorldMapPictures::one, WorldMapPictures::two, WorldMapPictures::three,
    WorldMapPictures::four, WorldMapPictures::five, WorldMapPictures::six, WorldMapPictures::seven,
    WorldMapPictures::eight, WorldMapPictures::letterA, WorldMapPictures::letterB, WorldMapPictures::letterC,
    WorldMapPictures::ghostHouse, WorldMapPictures::tower, WorldMapPictures::castle, WorldMapPictures::pipe,
    WorldMapPictures::cannon, WorldMapPictures::toadHouse, WorldMapPictures::toadHouse, WorldMapPictures::toadHouse,
    WorldMapPictures::fork, WorldMapPictures::tower2, WorldMapPictures::finalCastle, WorldMapPictures::toadHouse
};

const GXOamAttr* const WorldMapScene::inventoryPictures[6] = {
    NULL, WorldMapPictures::superMushroom, WorldMapPictures::fireFlower, WorldMapPictures::blueShell,
    WorldMapPictures::miniMushroom, WorldMapPictures::megaMushroom
};

WorldMapScene::Function WorldMapScene::updateFunctions[5] = {
    &WorldMapScene::updateEnter,
    &WorldMapScene::updateMap,
    &WorldMapScene::updatePause,
    &WorldMapScene::updateSaveDialog,
    &WorldMapScene::updateLeaving
};

namespace WorldMap {

const WorldmapNode* nodes;
const WorldmapPath* paths;
const WorldmapSpawn* spawns;
const WorldmapPoint* points;
const WorldmapObject* signs;
const WorldmapObject* towers;
const WorldmapObject* houses;
const WorldmapStep* const* routes;
s32 nodeCount;
s32 pathCount;
u32 worldFlags;
u32 world;

s32 sceneState;
u32 events;
bool paused;
BOOL playerCanAct;
BOOL playerIdle;
bool playerVisible;
bool entersStage;
s8 nextWorld = -1;
u8 actorAtPlayer;
u8 bowserJrTower;
WorldmapActor* mapActor;

void* textFile;
s32 currentText;
u8 dialog;
u8 dialogSelection;
fx32 textScale;
u8 starCoinCounter;
fx32 starCoinCounterScale;
bool starCoinCounterShakes;

Vec3 cameraFocus;
fx32 cameraX;
fx32 cameraTargetX;
fx32 cameraZoom;
fx32 cameraShake;
bool cameraScrolls;
bool cameraHeld;

}

static inline void draw(s32 place, const GXOamAttr* oamAttrs)
{
    UI::draw(place, oamAttrs, 0, 0, 0);
}

WorldMapScene::~WorldMapScene()
{
}

void WorldMapScene::updateMap()
{
    Touch::updatePlayers();
    u32 currentWorld = Save::mainSave.currentWorld;
    if (WorldMap::playerIdle && WorldMap::world != currentWorld) {
        WorldMap::changeScene(SCENE_WORLD_MAP, WorldMap::world | SETTING_CHOSEN);
        WorldMap::playerCanAct = false;
    }
    else if (WorldMap::entersStage) {
        u32 node = Save::mainSave.currentWorldmapNode;
        Save::mainSave.savedWorld = currentWorld;
        Save::mainSave.savedWorldmapNode = node;
        WorldMap::playerCanAct = false;

        if (Game::getStageCheckpoint()) {
            Stage::starCoins = Stage::checkpointStarCoins;
        }
        else {
            Stage::starCoins = 0;
            if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE))
                Stage::checkpointStarCoins = 0;
        }
        Stage::newStarCoins = 0;

        s32 group = 0;
        s32 stage = 0;
        s32 area = 0;
        if (node != 0)
            Stage::splitAreaID(WorldMap::nodes[node].stage, &group, &stage, &area);
        else
            Stage::splitAreaID(startAreas[Save::mainSave.nodeFlags[currentWorld][0]], &group, &stage, &area);

        if (Game::getStageCheckpoint())
            Game::checkpointCollected = true;
        else if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE))
            Game::resetStageCheckpoint();
        Game::saveBackupParams();
        Game::currentNodeSettings = WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags;
        u8 character = Game::luigiMode;
        Game::loadLevel(SCENE_STAGE_INTRO, 0, group, stage, area, 0, 1, character, 1, Game::getPlayerPowerup(0), 0xFF,
                        Game::LOAD_WITH_OBJECTS, 1, 0xFF, 1, 0, -1);
    }
    updateLowerScreen();
}

void WorldMapScene::updateEnter()
{
    if (!Game::fader.fadedIn())
        return;
    if (saveDialogDue) {
        WorldMap::sceneState = WorldMap::SCENE_SAVE_DIALOG;
    }
    else {
        WorldMap::sceneState = WorldMap::SCENE_MAP;
        WorldMap::playerCanAct = true;
    }
    started = true;
}

s32 WorldMapScene::onUpdate()
{
    Input::updatePlayerInput();
    particles.updateParticles();
    (this->*updateFunctions[WorldMap::sceneState])();
    if (!(Save::mainSave.completion & MainSave::ALL_STAR_COINS_SPENT)) {
        if (shownStarCoins > (s32)Save::getStarCoinAmount()) {
            if (starCoinTimer == 0) {
                shownStarCoins--;
                starCoinTimer = STAR_COIN_COUNT_FRAMES;
            }
            else {
                starCoinTimer--;
                SND::playSFX(SFX_COUNT_DOWN, NULL);
            }
        }
        if (shownStarCoins < 100)
            OAM::updateCounter(WorldMapPictures::starCoins2, WorldMapPictures::digits(), shownStarCoins, 2, COUNTER_FLAGS);
        else
            OAM::updateCounter(WorldMapPictures::starCoins3, WorldMapPictures::digits(), shownStarCoins, 3, COUNTER_FLAGS);
    }
    return 1;
}

void WorldMapScene::postUpdate(BaseReturnState state)
{
    chosenWorld.update();
    Scene::postUpdate(state);
}

s32 WorldMapScene::onRender()
{
    u8 node = Save::mainSave.currentWorldmapNode;
    u32 currentWorld = Save::mainSave.currentWorld;
    u32 playerID = Game::localPlayerID;
    particles.renderParticles();

    bool hasBox = false;
    if (started) {
        switch (WorldMap::dialog) {
        case WorldMap::DIALOG_PAUSE_MENU:
            if (menuPage != PAGE_OPTIONS) {
                bool asks = menuPage != PAGE_MENU;
                if (WorldMap::textScale == FX32(1))
                    renderText(asks ? TEXT_YES_NO : TEXT_LINES, asks ? WorldMap::dialogSelection : menuLine);
                hasBox = true;
            }
            break;
        case WorldMap::DIALOG_YES_NO:
            if (WorldMap::textScale == FX32(1))
                renderText(TEXT_YES_NO, WorldMap::dialogSelection);
            hasBox = true;
            break;
        case WorldMap::DIALOG_SAVING:
            if (WorldMap::textScale == FX32(1))
                renderText(TEXT_ONLY, 0);
            hasBox = true;
            break;
        case WorldMap::DIALOG_A_BUTTON:
            if (WorldMap::textScale == FX32(1))
                renderText(TEXT_A_BUTTON, 0);
            hasBox = true;
            break;
        }
    }
    if (hasBox)
        WorldMap::mapActor->renderTextWindow(WorldMap::textScale);

    draw(PLACE_WORLD, nodePictures[Save::mainSave.currentWorld + 1]);
    draw(PLACE_NODE, nodePictures[Game::currentWorldNode]);
    draw(PLACE_FRAME, WorldMapPictures::world);

    if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_HAS_STAR_COINS) {
        u8 found = Save::getLevelStarCoins(currentWorld, node);
        u8 atCheckpoint = 0;                    // these count when the stage is completed
        if (Game::getStageCheckpoint()) {
            atCheckpoint = Stage::checkpointStarCoins & ~found;
            found |= atCheckpoint;
        }
        u8 bit = 1;
        for (s32 i = 0; i < 3; i++) {
            if (found & bit) {
                bool visible = true;
                if (atCheckpoint & bit && Math::frameCounter & 8)
                    visible = false;
                if (visible)
                    draw(starCoinObjects[i], WorldMapPictures::starCoinFound);
            }
            else {
                draw(starCoinObjects[i], WorldMapPictures::starCoinMissing);
            }
            bit <<= 1;
        }
    }

    if (WorldMap::starCoinCounter != WorldMap::COUNTER_HIDDEN) {
        const GXOamAttr* counter;
        s32 place;
        if (Save::mainSave.completion & MainSave::ALL_STAR_COINS_SPENT) {
            place = PLACE_NO_STAR_COINS;
            counter = WorldMapPictures::starCoinsSpent;
        }
        else if (shownStarCoins < 100) {
            counter = WorldMapPictures::starCoins2;
            place = PLACE_STAR_COIN_COUNTER;
        }
        else {
            counter = WorldMapPictures::starCoins3;
            place = PLACE_STAR_COIN_COUNTER;
        }
        fx32 scale = WorldMap::starCoinCounter == WorldMap::COUNTER_SCALED ? WorldMap::starCoinCounterScale : FX32(1);
        starCoinScale.x = scale;
        starCoinScale.y = scale;
        if (starCoinScale.x != 0)
            UI::draw(place, counter, OAM::FLAGS_NONE, 0, 0, &starCoinScale, 0, NULL, OAM::SETTINGS_NONE, 0, 0);

        if (place == PLACE_STAR_COIN_COUNTER) {
            // It swings on until it is back where it rests.
            s16 distance = starCoinAngle - STAR_COIN_REST_ANGLE;
            if (distance < 0)
                distance = -distance;
            if (distance > STAR_COIN_SWING_SPEED || WorldMap::starCoinCounterShakes)
                starCoinAngle += STAR_COIN_SWING_SPEED;
            else
                starCoinAngle = STAR_COIN_REST_ANGLE;
            scale = FX_Mul(FX_Sin(starCoinAngle), FX32(0.1484375)) + FX32(1.09375);
            starCoinScale.x = scale;
            starCoinScale.y = scale;
            UI::draw(PLACE_STAR_COIN, WorldMapPictures::starCoin, OAM::FLAGS_NONE, 0, 0, &starCoinScale, 0, NULL,
                     OAM::SETTINGS_NONE, 0, 0);
        }
    }

    const GXOamAttr* item = inventoryPictures[Game::getPlayerInventoryPowerup(playerID)];
    if (item != NULL)
        HUD_PIECE(PC_HUD_MAP_ITEM, draw(PLACE_INVENTORY, item));
    HUD_PIECE(PC_HUD_MAP_CIRCLE, draw(PLACE_INVENTORY, WorldMapPictures::itemFrame));

    if (Stage::challengeModeEnabled) {
        u8 palette = 8;
        if (Stage::hasChallengeMark(WorldMap::nodes[Save::mainSave.currentWorldmapNode].stage)
            && (Save::mainSave.nodeFlags[currentWorld][node] & MainSave::NODE_COMPLETED))
            palette = 0;
        UI::draw(PLACE_CHALLENGE_MODE, WorldMapPictures::challengeMode, palette, 0, 0);
    }
    renderLowerScreen();
    return 1;
}

void WorldMapScene::onCleanupResources()
{
}

s32 WorldMapScene::onDestroy()
{
    FS::Cache::clear();
    if (Scene::nextSceneID != SCENE_WORLD_MAP)
        SND::stopSounds();
    SubScroll::stop();
    return 1;
}

static inline void loadWorld(u32 world)
{
    const WorldInfo& info = WorldMap::worlds[world];
    WorldMap::nodes = info.nodes;
    WorldMap::paths = info.paths;
    WorldMap::spawns = info.spawns;
    WorldMap::points = info.points;
    WorldMap::signs = info.signs;
    WorldMap::towers = info.towers;
    WorldMap::houses = info.houses;
    WorldMap::routes = info.routes;
    WorldMap::nodeCount = info.nodeCount;
    WorldMap::pathCount = info.pathCount;
    WorldMap::worldFlags = info.flags;
}

static inline void openToadHouses()
{
    for (u32 world = 0; world < 8; world++) {
        const WorldInfo& info = WorldMap::worlds[world];
        for (u8 i = 0; i < (u8)info.nodeCount; i++) {
            u8 type = info.nodes[i].type;
            if (type >= NODE_RED_TOAD_HOUSE && type <= NODE_YELLOW_TOAD_HOUSE)
                Save::mainSave.nodeFlags[world][i] &= ~(MainSave::NODE_COMPLETED | MainSave::LEVEL_DONE);
        }
    }
}

static inline void setupLowerScreen()
{
    GXS_SetGraphicsMode(0);
    G2S_SetBG0Control(GX_BGCNT(1, 0, 14, 4, 0));
    G2S_SetBG1Control(GX_BGCNT(1, 0, 12, 4, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 10, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 9, 4, 0));

    FS::loadFileLZ77(FILE_LOWER_SCREEN_TILES, G2S_GetBG0CharPtr());
    u32 world = Save::mainSave.currentWorld;
    FS::loadFileLZ77(WorldOverview::getMaskFile(world), G2S_GetBG0ScrPtr());
    FS::loadFileLZ77(WorldOverview::getScreenFile(world), G2S_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_LOWER_SCREEN_FRAME, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(WorldMapScene::themeFiles[Save::mainSave.bottomScreenTheme], G2S_GetBG3ScrPtr());
    // The second half of the maps, where the options are.
    MI_CpuFill8((u8*)G2S_GetBG0ScrPtr() + 0x800, 0, 0x800);
    MI_CpuFill8((u8*)G2S_GetBG1ScrPtr() + 0x800, 0, 0x800);
    MI_CpuFill8((u8*)G2S_GetBG2ScrPtr() + 0x800, 0, 0x800);
    FS::loadFileLZ77(FILE_LOWER_SCREEN_PALETTE, (void*)GXS_PLTT);

    GXS_SetVisiblePlane(GX_PLANE_ALL);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    G2S_SetBG0Offset(0, LOWER_SCREEN_LIFT);
    G2S_SetBG1Offset(0, LOWER_SCREEN_LIFT);
    G2S_SetBG2Offset(0, LOWER_SCREEN_LIFT);
    G2S_SetBG3Offset(0, 0);
    SubScroll::start();
    G2S_BG0Mosaic(false);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
}

s32 WorldMapScene::onCreate()
{
    u32 options = settings;
    u32 currentWorld = options & SETTING_WORLD_MASK;
    Game::worldMapSettings = currentWorld | SETTING_SAME_WORLD;
    Save::mainSave.currentWorld = currentWorld;
    WorldMap::world = currentWorld;
    Save::mainSave.worldFlags[currentWorld] |= MainSave::WORLD_UNLOCKED;
    u32 ways = 0;
    for (s32 i = 0; i < 9; i++) {
        const WorldWay& way = worldWays[i];
        if ((Save::mainSave.worldFlags[way.from] & MainSave::WORLD_UNLOCKED)
            && (Save::mainSave.worldFlags[way.to] & MainSave::WORLD_UNLOCKED) && WorldMap::isNextWorldOpen(way.from))
            ways |= way.completionFlag;
    }
    Save::mainSave.completion |= ways;

    Net::stopConnection();
    Game::localPlayerID = 0;
    Game::flags &= 0x7FFFFFFF;
    loadWorld(currentWorld);
    WorldMap::events = 0;
    WorldMap::playerCanAct = false;
    WorldMap::entersStage = false;
    WorldMap::actorAtPlayer = 0xFF;
    saveDialogDue = false;
    WorldMap::cameraZoom = FX32(1);
    WorldMap::playerIdle = false;
    WorldMap::cameraShake = 0;
    stateChanged = false;
    started = false;
    WorldMap::playerVisible = true;
    WorldMap::cameraHeld = false;
    WorldMap::starCoinWorlds = 0;
    starCoinScale.x = FX32(1);
    starCoinScale.y = FX32(1);
    starCoinAngle = STAR_COIN_REST_ANGLE;
    WorldMap::nextWorld = -1;
    WorldMap::starCoinCounterShakes = false;
    WorldMap::cameraScrolls = false;
    WorldMap::starCoinCounter = WorldMap::COUNTER_SHOWN;

    WorldMap::cameraX = WorldMap::points[Save::mainSave.currentWorldmapNode].x << 12;
    if (WorldMap::cameraX < WorldMap::getLeftLimit(currentWorld))
        WorldMap::cameraX = WorldMap::getLeftLimit(currentWorld);
    else if (WorldMap::cameraX > WorldMap::getRightLimit(currentWorld))
        WorldMap::cameraX = WorldMap::getRightLimit(currentWorld);
    WorldMap::cameraFocus.x = WorldMap::cameraX;
    WorldMap::cameraFocus.y = 0;
    WorldMap::cameraFocus.z = 0;

    if (!(Save::mainSave.worldFlags[currentWorld] & MainSave::WORLD_STARTED)) {
        Save::mainSave.worldFlags[currentWorld] |= MainSave::WORLD_STARTED;
        for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
            MainSave::WorldmapActor& actor = Save::mainSave.wmActors[(u8)currentWorld][i];
            actor.node = WorldMap::spawns[i].node;
            actor.type = WorldMap::spawns[i].type;
        }
    }
    if (options & SETTING_CHOSEN) {
        if (WorldMap::world == Save::mainSave.savedWorld)
            Save::mainSave.currentWorldmapNode = Save::mainSave.savedWorldmapNode;
        else
            Save::mainSave.currentWorldmapNode = 0;
    }
    if (options & SETTING_OFFERS_SAVE)
        Game::mapFlags |= Game::MAP_OFFERS_SAVE;
    if (options & SETTING_SAME_WORLD && !(Game::mapFlags & 1))
        WorldMap::worldFlags |= WorldInfo::WORLD_ACTORS_MOVE;
    if (options & SETTING_NEXT_WORLD) {
        Save::mainSave.currentWorldmapNode = 0;
        Save::mainSave.savedWorld = currentWorld;
        Save::mainSave.savedWorldmapNode = 0;
        // Nothing of the story waits in the worlds on the way here.
        switch (currentWorld) {
        case 1:
            WorldMap::finishWorldsUntil(0);
            break;
        case 2:
        case 3:
            WorldMap::finishWorldsUntil(1);
            break;
        case 4:
            WorldMap::finishWorldsUntil(3);
            break;
        case 5:
        case 6:
            WorldMap::finishWorldsUntil(4);
            break;
        case 7:
            WorldMap::finishWorldsUntil(6);
            break;
        }
    }
    if (options & SETTING_RESET_HOUSES)
        openToadHouses();
    if (options & SETTING_FROM_STAGE)
        WorldMap::events |= WorldMap::EVENT_FROM_STAGE;
    if (Game::mapFlags & Game::MAP_STAGE_COMPLETED)
        WorldMap::events |= WorldMap::EVENT_STAGE_COMPLETED;
#ifdef NSMB_PC
    PC_saveDue = PC_value(PC_AUTOSAVE) && Game::mapFlags & Game::MAP_STAGE_COMPLETED;
#endif
    if (Game::mapFlags & Game::MAP_STAGE_LEFT) {
        Game::loadBackupParams();
        Save::loadPlayerData();
    }
    WorldMap::updateCompletion();
    shownStarCoins = Save::getStarCoinAmount();
    starCoinTimer = 0;

    GX_SetPower(GX_POWER_ALL_2D3D);
    WorldMap::resetBanks();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GFX::frameHook = NULL;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetDispSelect(true);
    WorldMap::setupMainScreen();
    setupLowerScreen();
    BottomScreen::loadForMap();
    BottomScreen::showMapGraphics();
    OptionsMenu::hudX = 0;
    OptionsMenu::step = OptionsMenu::CLOSED;
    GXS_SetOBJVRamModeChar(UI::bncdSub->getDisplayFlags());
    layout = UI::bnclSub->getObjects();

    if (WorldMap::worldFlags & WorldInfo::WORLD_FOG) {
        G3X_SetFogColor(GX_RGB(31, 31, 31), 31);
        G3X_SetFogTable(fogTable);
        G3X_SetFog(true, false, 3, 0x1800);
    }

    FS::Cache::activeFileCache = 0;
    WorldmapPlayerModel::loadFiles();
    WorldmapEntityModel::loadFiles();
    WorldmapActor::loadFiles();
    WorldmapBowserJr::loadFiles();
    UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false);
    OAM::setFilesUnloaded();
    OAM::curTileOffset = 0x80;                  // the box behind the text
    OAM::loadFilesToVRAM(0ul);
    OAM::loadFilesToVRAM(1);
    FS::loadOBJPalette(FILE_OBJ_PALETTE, 0, false);
    WorldMap::fillTiles((void*)GX_VRAM_OBJ, 0xFF, 0x80);

    WorldMap::textFile = FS::Cache::loadFile(Font::getScriptFileID(Font::SCRIPT_COURSE), false);
    canSave = false;
    if (Save::mainSave.completion & MainSave::STORY_COMPLETED)
        canSave = true;
    WorldMap::currentText = -1;
    lastMenuLine = lastMenuLines[canSave];
    textBox.setDefaultBox();
    textBox.loadSingleplayerDialogOptions();
    textBox.setStandardBox();
    Fader::alphaBlendingPlane1 = GX_PLANE_BG0;
    Fader::alphaBlendingPlane2 = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ | GX_PLANE_BACKDROP;
    Fader::alphaBlendingEVA = 16;
    Fader::alphaBlendingEVB = 16;
    GFX::setLighting(0);
    particles.init(Particle::Handler::WORLD_MAP);

    GFX::camera = (View*)spawnObject(OBJECT_WORLD_MAP_CAMERA, this, 0, OBJECT_OTHER);
    WorldMap::mapActor = (WorldmapActor*)Actor::spawnActor(ACTOR_WORLD_MAP, currentWorld, NULL, NULL, NULL, NULL);
    spawnObject(OBJECT_WORLD_MAP_HUD, this, 0, OBJECT_OTHER);
    if (!(options & SETTING_CHOSEN)) {
        SND::Internal::setLuigiSounds(Game::luigiMode);
        SND::loadMenuSoundList((s32*)WorldMap::music);
    }
    else {
        chosenWorld.start(ChosenWorld::ARRIVED);
    }
    if (WorldMap::nodes != NULL)
        Stage::startChallengeMode(WorldMap::nodes[Save::mainSave.currentWorldmapNode].stage);
    WorldMap::sceneState = WorldMap::SCENE_ENTER;
    WorldMap::updateCompletion();
    return 1;
}

Object* WorldMapScene::construct()
{
    return new WorldMapScene;
}
