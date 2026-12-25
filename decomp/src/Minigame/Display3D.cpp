#include "Game/Game.hpp"
#include "Minigame/Display.hpp"
#include "Nitro/G3d.hpp"

const MtxFx43 kIdentity43 = { { { FX32(1), 0 }, { 0, FX32(1), 0 }, { 0, 0, FX32(1) }, { 0 } } };

namespace Minigame {

#define FOV_SIN 0x579                   // of 20 degrees
#define FOV_COS 0xF09

void onFrameBegun()
{
}

void onDisplayInitialized()
{
}

void beginFrame3D()
{
    G3X_Reset();
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

void init3D()
{
    setup3D(0);
    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForTexPltt(GX_VRAM_E | GX_VRAM_F);
    Game::viewMatrix = kIdentity43;
    MTX_Inverse43(&Game::viewMatrix, &Game::inverseViewMatrix);
}

void setup3D(s32 clearAlpha)
{
    NNS_G3dGeUseFastDma(true);
    NNS_G3dGeFlushBuffer();
    G3X_Init();
    G3X_InitTable();
    G3X_InitMtxStack();
    G3X_SetShading(false);
    G3X_AntiAlias(true);
    G3X_AlphaBlend(true);
    G3X_EdgeMarking(false);
    G3X_SetClearColor(0, clearAlpha, 0x7FFF, 63, false);
    G3_ViewPort(0, 0, 255, 191);
    G3i_PerspectiveW_(FOV_SIN, FOV_COS, FX32(4) / 3, FX32(1), FX32(1000), FX32(1), true, NULL);
    G3_StoreMtx(0);
    G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_W);
    NNS_G3dInit();
}

}
