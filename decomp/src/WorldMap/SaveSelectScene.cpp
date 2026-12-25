// ov008
#include "WorldMap/SaveSelectScene.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/Display.hpp"

#define SCENE_DEBUG_MENU 2

u16 SaveSelectScene::backdropColor;

const ObjectProfile SaveSelectScene::profile = { SaveSelectScene::construct, 7, 15 };

SaveSelectScene::~SaveSelectScene()
{
}

s32 SaveSelectScene::onUpdate()
{
    if (!Game::fader.fadedIn())
        return 1;

    if ((Input::getHeldKeys(Input::localConsoleID) & (PAD_BUTTON_START | PAD_BUTTON_SELECT))
        == (PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
        switchScene(SCENE_DEBUG_MENU, 0);
    }
    else if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) {
        if (selected < ENTRY_RESET) {
            Save::loadMainSave(selected, 0, &Save::mainSave);
            switchScene(Save::getWorldmapSceneID(), Save::mainSave.currentWorld);
        }
        else {
            for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
                Save::createMainSave(i, &Save::mainSave);
                Save::createMainSave(i + SAVE_FILE_COUNT, &Save::mainSave);
            }
        }
    }
    else {
        u16 keys = Input::getRepeatedKeys(0);
        if (keys & PAD_KEY_DOWN) {
            selected++;
            if (selected > ENTRY_RESET)
                selected = 0;
        }
        else if (keys & PAD_KEY_UP) {
            selected--;
            if (selected < 0)
                selected = ENTRY_RESET;
        }
    }
    return 1;
}

s32 SaveSelectScene::onRender()
{
    return 1;
}

void SaveSelectScene::onCleanupResources()
{
}

s32 SaveSelectScene::onDestroy()
{
    return 1;
}

s32 SaveSelectScene::onCreate()
{
    Net::stopConnection();
    WorldMap::resetBanks();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    Game::visiblePlaneMain = GX_PLANE_BG1 | GX_PLANE_OBJ;
    GX_SetDispSelect(true);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BGCNT(0, 0, 8, 4, 1));
    G2_BG1Mosaic(false);
    REG_BG1OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    GXS_SetVisiblePlane(GX_PLANE_NONE);
    GXS_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));
    G2S_SetBlendBrightness(GX_PLANE_ALL | GX_PLANE_BACKDROP, -16);
    unk64 = 0;
    selected = 0;
    SND::loadMenuSounds(BGM_NONE);
    return 1;
}

Object* SaveSelectScene::construct()
{
    return new SaveSelectScene;
}
