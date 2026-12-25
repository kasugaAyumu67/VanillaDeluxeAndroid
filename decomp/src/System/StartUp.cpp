#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pxi.hpp"
#include "Game/ErrorScreen.hpp"
#include "System/App.hpp"

#define CARD_COMMAND_TERMINATE 1

extern "C" {
void SVC_WaitByLoop(u32 count);
void NitroStartUp();
}

const MtxFx22 App::identityMatrix = { { { FX32(1), 0 }, { 0, FX32(1) } } };

void OS_Terminate()
{
    App::terminateWithContext();
}

void App::terminate(void* context)
{
    OS_DisableInterrupts();
    sendCardCommand(CARD_COMMAND_TERMINATE, 1);
    if (!terminated) {
        terminated = true;
        onException(context);
    }
    while (terminated) {
        OS_DisableInterrupts();
        OS_Halt();
    }
}

void App::sendCardCommand(u32 command, u32 wait)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CARD, command, false) != PXI_FIFO_SUCCESS)
        SVC_WaitByLoop(wait);
}

void App::onException(void* context)
{
    exceptionContext = context;
    ErrorScreen::show();
}

void App::initGraphics()
{
    if (getBootScene() == BOOT_FIRST || getBootTarget() == BOOT_MINIGAMES) {
        MIi_CpuClear16(0xFFFF, (void*)GX_PLTT, 2);
        MIi_CpuClear16(0xFFFF, (void*)GXS_PLTT, 2);
    } else {
        MIi_CpuClear16(0, (void*)GX_PLTT, 2);
        MIi_CpuClear16(0, (void*)GXS_PLTT, 2);
    }
    GX_SetDispSelect(true);
    GX_SetPower(GX_POWER_ALL_2D3D);
    Game::disableVRAMBanks();
    GX_HBlankIntr(false);
    GX_VBlankIntr(true);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GX_SetVisiblePlane(GX_PLANE_NONE);
    GX_SetVisibleWnd(GX_WND_NONE);
    GX_SetBGScrOffset(0);
    GX_SetBGCharOffset(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetOBJVRamModeBmp(0);
    GX_HBlankOBJProc(false);
    REG_DISPCAPCNT = 0x80000000;
    G2_SetBG0Control(0);
    G2_SetBG1Control(0);
    G2_SetBG2Control(0);
    G2_SetBG3Control(0);
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(0);
    G2_SetBG2Priority(0);
    G2_SetBG3Priority(0);
    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG2Affine(&identityMatrix, 0, 0, 0, 0);
    G2_SetBG3Affine(&identityMatrix, 0, 0, 0, 0);
    G2_SetWnd0InsidePlane(GX_PLANE_NONE, false);
    G2_SetWnd1InsidePlane(GX_PLANE_NONE, false);
    G2_SetWndOutsidePlane(GX_PLANE_NONE, false);
    G2_SetWndOBJInsidePlane(GX_PLANE_NONE, false);
    G2_SetWnd0Position(0, 0, 0, 0);
    G2_SetWnd1Position(0, 0, 0, 0);
    REG_MOSAIC_BG = 0;
    REG_MOSAIC_OBJ = 0;
    GX_SetMasterBrightness(0);

    GXS_SetGraphicsMode(0);
    GXS_SetVisiblePlane(GX_PLANE_NONE);
    GXS_SetVisibleWnd(GX_WND_NONE);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeBmp(0);
    GXS_HBlankOBJProc(false);
    G2S_SetBG0Control(0);
    G2S_SetBG1Control(0);
    G2S_SetBG2Control(0);
    G2S_SetBG3Control(0);
    G2S_BG0Mosaic(false);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(0);
    G2S_SetBG2Priority(0);
    G2S_SetBG3Priority(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG2Affine(&identityMatrix, 0, 0, 0, 0);
    G2S_SetBG3Affine(&identityMatrix, 0, 0, 0, 0);
    G2S_SetWnd0InsidePlane(GX_PLANE_NONE, false);
    G2S_SetWnd1InsidePlane(GX_PLANE_NONE, false);
    G2S_SetWndOutsidePlane(GX_PLANE_NONE, false);
    G2S_SetWndOBJInsidePlane(GX_PLANE_NONE, false);
    G2S_SetWnd0Position(0, 0, 0, 0);
    G2S_SetWnd1Position(0, 0, 0, 0);
    REG_DB_MOSAIC_BG = 0;
    REG_DB_MOSAIC_OBJ = 0;
    GXS_SetMasterBrightness(0);
}

void Game::disableVRAMBanks()
{
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}

void NitroStartUp()
{
    App::branchToStartup();
}
