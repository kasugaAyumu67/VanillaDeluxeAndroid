// ov008
#include "WorldMap/WorldSelectScene.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/Display.hpp"
#include "WorldMap/WorldCamera.hpp"
#include "WorldMap/WorldSelectRing.hpp"

#define SCENE_DEBUG_MENU 2
#define MUSIC_FADE_FRAMES 30

const ObjectProfile WorldSelectScene::profile = { WorldSelectScene::construct, 8, 16 };

WorldSelectScene::~WorldSelectScene()
{
}

s32 WorldSelectScene::onUpdate()
{
    if ((Input::getHeldKeys(Input::localConsoleID) & (PAD_BUTTON_START | PAD_BUTTON_SELECT))
        == (PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
        SND::stopBGM(MUSIC_FADE_FRAMES);
        switchScene(SCENE_DEBUG_MENU, 0);
    }
    return 1;
}

s32 WorldSelectScene::onRender()
{
    return 1;
}

void WorldSelectScene::onCleanupResources()
{
}

s32 WorldSelectScene::onDestroy()
{
    FS::Cache::clear();
    SND::stopSounds();
    return 1;
}

s32 WorldSelectScene::onCreate()
{
    u32 world = settings;
    Game::worldMapSettings = world;
    Save::mainSave.currentWorldmapNode = 0;
    Net::stopConnection();
    Game::localPlayerID = 0;
    Game::flags &= 0x7FFFFFFF;
    Game::resetMapFlags();

    GX_SetPower(GX_POWER_ALL_2D3D);
    WorldMap::resetBanks();
    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_F);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GX_SetBankForSubBGExtPltt(GX_VRAM_H);
    GFX::frameHook = NULL;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetDispSelect(false);
    WorldMap::setupMainScreen();

    GXS_SetGraphicsMode(0);
    GXS_SetVisiblePlane(GX_PLANE_BG0);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 0, 1, 1));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 1, 2, 0));
    G2S_BG0Mosaic(false);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    REG_DB_BG0OFS = 0;
    REG_DB_BG3OFS = 0;
    MIi_CpuClearFast(0, G2S_GetBG0ScrPtr(), 0x800);

    FS::Cache::activeFileCache = 0;
    WorldSelectRing::loadResources();
    FS::loadOBJPalette(FS_EXT_FILE_ID(0x787, 0xC008), 0, false);
    WorldMap::fillTiles((void*)GX_VRAM_OBJ, 0xFF, 0x80);
    Fader::alphaBlendingPlane1 = GX_PLANE_OBJ;
    Fader::alphaBlendingPlane2 = GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_OBJ | GX_PLANE_BACKDROP;
    Fader::alphaBlendingEVA = 16;
    Fader::alphaBlendingEVB = 16;
    WorldMap::fillTiles(G2S_GetBG0CharPtr(), 0, 0x20);

    GFX::camera = (View*)spawnObject(0x13E, this, 0, OBJECT_OTHER);
    Actor::spawnActor(0x13D, world, NULL, NULL, NULL, NULL);
    SND::loadMenuSounds(BGM_NONE);
    return 1;
}

Object* WorldSelectScene::construct()
{
    return new WorldSelectScene;
}
