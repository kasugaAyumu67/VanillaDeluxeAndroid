#include "Minigame/Display.hpp"
#include "Graphics/GFX.hpp"
#include "Minigame/Program.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"


namespace Minigame {

#define VRAM_SIZE 0xA4000
#define PLTT_SIZE 0x400
#define OAM_SIZE 0x400

void beginFrame()
{
    if (frameHook != NULL && !frameHook->beginFrame()) {
        updateResetFader();
        updateSceneFader();
        return;
    }
    clearSprites();
    if (enabled3D)
        beginFrame3D();
    onFrameBegun();
    updateResetFader();
    updateSceneFader();
    updateExtraFader();
}

void endFrame()
{
    if (frameHook != NULL)
        frameHook->endFrame();
}

void initDisplay()
{
    GFX::onInit();
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_VBlankIntr(true);
    GX_SetBankForLCDC(GX_VRAM_ALL);
    MIi_CpuClearFast(0, (void*)GX_VRAM_LCDC, VRAM_SIZE);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(GX_LCD_HEIGHT, (void*)GX_OAM, OAM_SIZE);          // all sprites below the screen
    MIi_CpuClearFast(0, (void*)GX_PLTT, PLTT_SIZE);
    frameHook = NULL;
    sceneFader = NULL;
    extraFader = NULL;
    resetFader = NULL;
    init3D();
    onDisplayInitialized();
}

void setSoundMode(u32 mode)
{
    Save::optionSave.soundMode = mode;
    if (mode == OptionSave::SURROUND)
        setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND);
    else if (mode == OptionSave::HEADPHONES)
        setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_HEADPHONE);
    else
        setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL);
}

void seedRandom()
{
    s32 upper = (s32)OS_GetTick() << 16;
    new (&random) Random((s32)OS_GetTick() | upper);
}

}
