// ov008
#include "Ending/EndingScene.hpp"
#include "Ending/EndingController.hpp"
#include "Ending/Graphics.hpp"
#include "Ending/MainScreen.hpp"
#include "Ending/SubScreen.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/FadeMask.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Save.hpp"
#include "WorldMap/Display.hpp"
#include "WorldMap/WorldMap.hpp"

s32 EndingScene::sfxSets[2] = { GROUP_ENDING, SOUND_GROUP_COUNT };
s32 EndingScene::sseqIDs[2] = { BGM_ENDING, BGM_COUNT };

const ObjectProfile EndingScene::profile = { EndingScene::construct, 12, 0x13 };

EndingScene::~EndingScene()
{
}

s32 EndingScene::onUpdate()
{
    End::SubScreen::update();
    End::MainScreen::update();
    return 1;
}

s32 EndingScene::onRender()
{
    End::SubScreen::render();
    End::MainScreen::render();
    return 1;
}

void EndingScene::onCleanupResources()
{
}

s32 EndingScene::onDestroy()
{
    End::MainScreen::destroy();
    FS::Cache::clear();
    Game::clearVBlankCallback();
    SND::stopSounds();
    return 1;
}

s32 EndingScene::onCreate()
{
    Stage::cameraZoom[0] = FX32(1);
    GX_SetPower(GX_POWER_ALL_2D3D);
    WorldMap::resetBanks();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C | GX_VRAM_D);
    GX_SetBankForBG(GX_VRAM_F | GX_VRAM_G);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForOBJExtPltt(0);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetOBJVRamModeBmp(0x20);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeBmp(0);
    NNS_GfdInitFrmTexVramManager(3, true);
    NNS_GfdInitFrmPlttVramManager(0x10000, true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    GX_SetDispSelect(true);
    GX_SetVisiblePlane(GX_PLANE_BG0 | GX_PLANE_OBJ);
    Game::visiblePlaneMain = GX_PLANE_BG0 | GX_PLANE_OBJ;
    G2_SetBG0Priority(1);

    FS::Cache::activeFileCache = 0;
    GFX::camera = (View*)spawnObject(0x144, this, 0, OBJECT_OTHER);
    Stage::cameraWidth[0] = FX32(256);
    Stage::cameraHeight[0] = FX32(192);
    End::Graphics::initCache();
    Game::setVBlankCallback(End::Graphics::endingVBlankHandler);
    FadeMask::loadMaskModelFile();
    EndingController::loadResources();
    End::SubScreen::setup();
    End::MainScreen::setup();
    Actor::spawnActor(0x13A, 0, NULL, NULL, NULL, NULL);
    SND::loadSoundLists(sseqIDs, sfxSets);
    Game::wrapX = -1;
    Stage::cameraX[0] = 0;
    Stage::cameraY[0] = 0;
    Save::loadPlayerData();
    WorldMap::updateCompletion();
    return 1;
}

Object* EndingScene::construct()
{
    return new EndingScene;
}
