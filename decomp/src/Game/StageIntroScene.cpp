// ov054
#include "Game/StageIntroScene.hpp"
#include "Game/Game.hpp"
#include "Game/NormalStage.hpp"
#include "Game/Task.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

#define FILE_LAYOUT 0x77A
#define FILE_PALETTE 0x73A

#define LEAST_MILLISECONDS 1866         // it is shown for: 112 frames
#define FADE_FRAMES 16
#define FIRST_TILE_OFFSET 0x1C000
#define PALETTE_SIZE 0x200
#define TASK_PRIORITY 17
#define TASK_STACK_SIZE 0x2000

enum LayoutObject {
    OBJECT_WORLD = 29,                  // the word and the dash
    OBJECT_WORLD_NUMBER,
    OBJECT_STAGE_NUMBER,
    OBJECT_LIVES
};

enum { LIVES_SPRITES = 7, OUT_OF_PICTURE = 256 };


u16 StageIntroScene::backdropColorSub;
u16 StageIntroScene::backdropColor;

GXOamAttr* StageIntroScene::digitPictures[10] = {
    StageIntroPictures::zero, StageIntroPictures::one, StageIntroPictures::two, StageIntroPictures::three,
    StageIntroPictures::four, StageIntroPictures::five, StageIntroPictures::six, StageIntroPictures::seven,
    StageIntroPictures::eight, StageIntroPictures::nine
};
GXOamAttr* StageIntroScene::nodePictures[24] = {
    StageIntroPictures::unknownNode, StageIntroPictures::nodeOne, StageIntroPictures::nodeTwo,
    StageIntroPictures::nodeThree, StageIntroPictures::nodeFour, StageIntroPictures::nodeFive,
    StageIntroPictures::nodeSix, StageIntroPictures::nodeSeven, StageIntroPictures::nodeEight,
    StageIntroPictures::letterA, StageIntroPictures::letterB, StageIntroPictures::letterC,
    StageIntroPictures::ghostHouse, StageIntroPictures::tower, StageIntroPictures::fortress,
    StageIntroPictures::unknownNode, StageIntroPictures::warpCannon, StageIntroPictures::unknownNode,
    StageIntroPictures::unknownNode, StageIntroPictures::unknownNode, StageIntroPictures::unknownNode,
    StageIntroPictures::tower2, StageIntroPictures::castle, StageIntroPictures::unknownNode
};
const ObjectProfile StageIntroScene::profile = { construct, SCENE_STAGE_INTRO, 20 };

s32 StageIntroScene::onUpdate()
{
    if (OS_GetTick() - startTime > OS_MilliSecondsToTicks(LEAST_MILLISECONDS))
        switchScene(SCENE_STAGE, settings);
    return 1;
}

s32 StageIntroScene::onRender()
{
    UI::draw(OBJECT_WORLD_NUMBER, nodePictures[Save::mainSave.currentWorld + 1], 0, 0, 0);
    UI::draw(OBJECT_STAGE_NUMBER, nodePictures[Game::currentWorldNode], 0, 0, 0);
    UI::draw(OBJECT_WORLD, worldPicture, 0, 0, 0);

    GXOamAttr* picture = marioLivesPicture;
    if (Game::getPlayerCharacter(0) == LUIGI)
        picture = luigiLivesPicture;
    s32 lives = Game::getPlayerLives(0);
    s32 tens = lives / 10;
    GXOamAttr sprites[LIVES_SPRITES];
    MI_CpuCopy8(picture, sprites, sizeof(sprites));
    sprites[0].tile = digitPictures[lives % 10]->tile;
    if (tens > 0)
        sprites[1].tile = digitPictures[tens]->tile;
    else
        sprites[1].x = OUT_OF_PICTURE;
    UI::draw(OBJECT_LIVES, sprites, 0, 0, 0);
    return 1;
}

void StageIntroScene::onCleanupResources()
{
}

s32 StageIntroScene::onDestroy()
{
    if (!Game::taskCleanup())
        return 0;
    App::sleepControl &= ~App::LOADING_STAGE;
    SND::stopFlags &= ~SND::STOP_SOUND;
    Memory::deallocate(Memory::rootHeapPtr, layout);
    if (nextSceneID != SCENE_STAGE)
        NormalStage::unloadFiles();
    Game::fader.enableSubScreenFading();
    return 1;
}

s32 StageIntroScene::onCreate()
{
    App::sleepControl |= App::LOADING_STAGE;
    SND::stopFlags |= SND::STOP_SOUND;
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetOBJVRamModeBmp(0x20);
    NNS_GfdInitFrmTexVramManager(2, true);
    NNS_GfdInitFrmPlttVramManager(0x10000, true);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetDispSelect(true);
    GX_SetVisiblePlane(GX_PLANE_OBJ);
    Game::visiblePlaneMain = GX_PLANE_OBJ;
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(2);
    GX_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));

    // To the end of the heap, out of the way of what gets loaded now.
    void* layoutFile = FS::loadExtFile(FILE_LAYOUT);
    u32 layoutSize = Memory::rootHeapPtr->sizeOf(layoutFile);
    layout = (BNCL*)Memory::rootHeapPtr->allocate(layoutSize, -4);
    MI_CpuCopy8(layoutFile, layout, layoutSize);
    FS::unloadFile(layoutFile);
    UI::bncl = layout;

    OAM::setFilesUnloaded();
    OAM::curTileOffset = FIRST_TILE_OFFSET;
    OAM::loadFilesToVRAM(2);
    u16* palette = new u16[PALETTE_SIZE / sizeof(u16)];
    FS::loadFileLZ77(FILE_PALETTE, palette);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 0, PALETTE_SIZE);
    operator delete[](palette);
    GXS_LoadBGPltt(&backdropColorSub, 0, sizeof(backdropColorSub));

    startTime = OS_GetTick();
    Game::fader.disableSubScreenFading();
    Fader::fadeFrames = FADE_FRAMES;
    Game::runTask(loadStage, this, TASK_PRIORITY, NULL, TASK_STACK_SIZE);
    return 1;
}

StageIntroScene::~StageIntroScene()
{
}

StageIntroScene::StageIntroScene()
{
}

Object* StageIntroScene::construct()
{
    return new StageIntroScene;
}

void StageIntroScene::loadStage(void* scene)
{
    NormalStage::loadFiles();
    NormalStage::openStage(((StageIntroScene*)scene)->settings);
}
