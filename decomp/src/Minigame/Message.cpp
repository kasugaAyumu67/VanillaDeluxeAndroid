#include "Minigame/Message.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pad.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"

namespace Minigame {

#define MESSAGE_BLANK_TILE 0
#define MESSAGE_PALETTE 15
#define MESSAGE_FIRST_ENTRY (7 * 32 + 4)
#define MESSAGE_WIDTH 24
#define MESSAGE_HEIGHT 12
#define CONNECTION_ERROR_SFX 50

static inline void drawFullMessage(s16 messageID)
{
    u8* tiles = (u8*)G2S_GetBG1CharPtr();
    TileText::setupScreen(tiles, MESSAGE_BLANK_TILE, MESSAGE_PALETTE, (u16*)G2S_GetBG1ScrPtr(), MESSAGE_FIRST_ENTRY,
                          MESSAGE_WIDTH, MESSAGE_HEIGHT);
    TileText::drawMessage(messageID, 0, 0, true, 0);
}

void stopWithMessage(s16 messageID, s32 y, bool setupScreens)
{
    if (Net::isConnected())
        Net::stopConnection();
    if (setupScreens) {
        showMessage(messageID, y);
    } else {
        visiblePlanes = GX_PLANE_BG3;
        visiblePlanesSub = GX_PLANE_BG3;
        GX_SetVisiblePlane(GX_PLANE_BG3);
        GXS_SetVisiblePlane(GX_PLANE_BG3);
        loadMessageBackground();
        drawFullMessage(messageID);
        setSubBG1Offset(0, y);
        setSubBG2Offset(0, 0);
        G2S_SetBG1Offset(0, y);
        G2S_SetBG2Offset(0, 0);
        visiblePlanesSub = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3;
        GXS_SetVisiblePlane(GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3);
    }
    App::forceDisplayOn();
    if (Sound::ready) {
        Sound::stopAll();
        Sound::stopMusic(0);
        Sound::update();
    }
    App::halt();
}

void onConnectionError()
{
    if (Wifi::isMultiBootChild())
        showMessage(MESSAGE_CONNECTION_ERROR_MULTIBOOT, 8);
    else
        showMessage(MESSAGE_CONNECTION_ERROR, 0);
    App::forceDisplayOn();
    if (Sound::ready) {
        Sound::unmute();
        Sound::playSFX(CONNECTION_ERROR_SFX);
        Sound::stopAll();
        Sound::stopMusic(0);
        App::updateTask = updateConnectionError;
    }
    App::stop();
}

s32 updateConnectionError()
{
    if (Sound::ready)
        Sound::update();
    if (Net::connectionState == Net::NET_ERROR && !Wifi::isMultiBootChild()) {
        Net::update();
        Input::update();
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) {
            GX_SetVisiblePlane(GX_PLANE_NONE);
            GXS_SetVisiblePlane(GX_PLANE_NONE);
            App::reset(APP_RESET_PARAM(App::BOOT_GAME, App::BOOT_TITLE, 2));
        }
    }
    return 0;
}

static inline void clearBackdrops()
{
    MIi_CpuClear16(0, (void*)GX_PLTT, 2);
    MIi_CpuClear16(0, (void*)GXS_PLTT, 2);
}

// BG1 of the lower screen has the message, BG2 the box around it and BG3 of both the pattern behind.
void showMessage(s16 messageID, s32 y)
{
    clearBackdrops();
    visiblePlanes = GX_PLANE_NONE;
    visiblePlanesSub = GX_PLANE_NONE;
    GX_SetVisiblePlane(GX_PLANE_NONE);
    GXS_SetVisiblePlane(GX_PLANE_NONE);
    disable3D();
    Scene::disableVRAMBanks();
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_F | GX_VRAM_G);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(true);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(0);
    GXS_SetVisibleWnd(0);
    frameHook = NULL;

    G2_SetBG3Control(GX_BGCNT(0, 0, 8, 4, 0));
    G2S_SetBG1Control(GX_BGCNT(0, 0, 0, 2, 0));
    G2S_SetBG2Control(GX_BGCNT(0, 0, 6, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 8, 4, 0));
    G2_BG3Mosaic(false);
    G2_SetBG3Priority(0);
    G2_SetBG3Offset(0, 0);
    setBG3Offset(0, 0);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
    G2S_SetBG1Priority(0);
    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(2);
    G2S_SetBG1Offset(0, y);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    setSubBG1Offset(0, y);
    setSubBG2Offset(0, 0);
    setSubBG3Offset(0, 0);
    loadMessageBackground();
    visiblePlanes = GX_PLANE_BG3;
    visiblePlanesSub = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3;
    GX_SetVisiblePlane(GX_PLANE_BG3);
    GXS_SetVisiblePlane(GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3);
    drawFullMessage(messageID);
}

}
