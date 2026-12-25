#include "Entity/Scene.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/MenuText.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#endif

namespace StopScreen {

#define CONNECTION_ERROR_SFX 0xEE
#define TEXT_CONNECTION_ERROR 18
#define TEXT_CONNECTION_ERROR_MULTIBOOT 19
#define TEXT_SHADOW_COLOR GX_RGB(15, 15, 15)

#define SPRITE_COLOR(index) ((void*)(GX_PLTT + 0x200 + (index) * 2))

static inline bool isMultiBoot()
{
    return OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT;
}

static inline void drawFrame()
{
    Input::update();
    GFX::resetOAM();
    text->draw();
}

static inline void finishFrame()
{
    Net::update();
    SND::loop();
    Font::renderBuffer();
    GFX::commitFrame();
}

s32 update()
{
    finishFrame();
    drawFrame();
    if (!isMultiBoot()) {
        if (Input::getHeldKeys(Input::localConsoleID) & PAD_BUTTON_A)
            App::reset(APP_RESET_PARAM(App::BOOT_GAME, App::BOOT_TITLE, 1));
    }
    Math::frameCounter++;
    return 1;
}

void drawFirstFrames()
{
    drawFrame();
    Math::frameCounter++;
    Game::waitFrame();
    finishFrame();
    GX_SetVisiblePlane(GX_PLANE_OBJ);
    drawFrame();
    Math::frameCounter++;
}

void setup()
{
    GX_SetVisiblePlane(GX_PLANE_NONE);
    GXS_SetVisiblePlane(GX_PLANE_NONE);
    Scene::disableVRAMBanks();
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetDispSelect(true);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(0);
    GXS_SetVisibleWnd(0);
    MIi_CpuClear16(TEXT_SHADOW_COLOR, SPRITE_COLOR(14), 2);
    MIi_CpuClear16(GX_COLOR_WHITE, SPRITE_COLOR(15), 2);
    MIi_CpuClear16(0, (void*)GX_PLTT, 2);
    MIi_CpuClear16(0, (void*)GXS_PLTT, 2);
    text->loadFile(Font::SCRIPT_ERROR);
    text->setErrorText(isMultiBoot() ? TEXT_CONNECTION_ERROR_MULTIBOOT : TEXT_CONNECTION_ERROR);
    Font::updateFont();
    SND::stopBGM(0);
}

void show()
{
    MenuText screenText;
    text = &screenText;
    setup();
    drawFirstFrames();
    App::updateTask = update;
    App::stop();
}

void showConnectionError()
{
#ifdef NSMB_PC
    PC_message = PC_MESSAGE_INTERRUPTED;
#endif
    MenuText screenText;
    text = &screenText;
    setup();
    App::forceDisplayOn();
    SND::playSFX(CONNECTION_ERROR_SFX, NULL);
    drawFirstFrames();
    App::updateTask = update;
    App::stop();
}

}
