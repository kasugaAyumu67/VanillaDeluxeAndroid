#include "Graphics/GFX.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/WindowCtrl.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "System/App.hpp"

s32 GFX::sortMode;
s32 GFX::bufferMode;

#define VRAM_SIZE 0xA4000
#define PLTT_SIZE 0x400
#define OAM_SIZE 0x400
#define DATA_CACHE_SIZE 0x2000

WindowCtrl* GFX::activeWindows;
Fader* Game::activeFader;
void (*GFX::frameHook)();
u32 GFX::toonTableTimer;
MtxFx43 Game::viewMatrix;
MtxFx43 Game::inverseViewMatrix;
u16 GFX::toonTable[TOON_TABLE_SIZE];
u32 GFX::bgModes;
s16 GFX::bgCenterY[2];
s16 GFX::bgCenterX[2];
const MtxFx22* GFX::bgMatrices[2];
fx32 GFX::bgY[4];
fx32 GFX::bgX[4];
fx32 GFX::bgShakeX[4];
fx32 GFX::bgShakeY[4];

const u16 Stage::starToonTable[32] = {
    0x315F, 0x315F, 0x29DF, 0x16FF, 0x07FF, 0x07FF, 0x07FF, 0x07FF,
    0x33FF, 0x7FFF, 0x7FFF, 0x7FFF, 0x6FF8, 0x4FEA, 0x4FEA, 0x4FEA,
    0x4FEA, 0x4FEA, 0x4FEA, 0x672B, 0x7E6D, 0x7E6D, 0x7E6D, 0x7E6D,
    0x7DB6, 0x7D9C, 0x7D9C, 0x7D9C, 0x381F, 0x381F, 0x381F, 0x381F
};

void GFX::updateWindows()
{
    if (activeWindows != NULL)
        activeWindows->update();
}

void GFX::updateFader()
{
    if (Game::activeFader != NULL)
        Game::activeFader->update();
}

void GFX::callFrameHook()
{
    if (frameHook != NULL)
        frameHook();
}

void GFX::commitFrame()
{
    updateBackgrounds();
    OAM::load();
    if (Scene::currentSceneID == SCENE_STAGE)
        Stage::stageLayout->commitTiles();
}

void GFX::resetOAM()
{
    OAM::reset();
}

bool GFX::beginFrame()
{
    reset3D();
    onBeginFrame();
    callFrameHook();
    updateFader();
    updateWindows();
    NNS_G3dGeFlushBuffer();
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    return true;
}

void GFX::init()
{
    onInit();
    GX_SetPower(GX_POWER_ALL_2D3D);
    REG_DISPSTAT = 8;                           // only the vertical blank's interrupt

    GX_SetBankForLCDC(GX_VRAM_ALL);
    MIi_CpuClearFast(0, (void*)GX_VRAM_LCDC, VRAM_SIZE);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(GX_LCD_HEIGHT, (void*)GX_OAM, OAM_SIZE);          // all sprites below the screen

    // White when the console starts, black after a reset.
    u32 bootScene = App::getBootScene();
    u32 backdrop = bootScene == App::BOOT_FIRST ? 0xFFFFFFFF : 0;
    s32 brightness = bootScene == App::BOOT_FIRST ? 16 : -16;
    MIi_CpuClearFast(backdrop, (void*)GX_PLTT, PLTT_SIZE);
    MIi_CpuClearFast(backdrop, (void*)GXS_PLTT, PLTT_SIZE);

    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForBG(GX_VRAM_C);
    GX_SetBankForOBJ(GX_VRAM_F | GX_VRAM_G);
    GX_SetBankForLCDC(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    GX_SetVisiblePlane(GX_PLANE_ALL);
    G2S_SetBlendBrightness(GX_PLANE_ALL | GX_PLANE_BACKDROP, brightness);
    GXS_DispOn();

    frameHook = NULL;
    Game::activeFader = NULL;
    activeWindows = NULL;
    init3D();
    initBackgrounds();
}

void GFX::updateToonTable()
{
    s32 color = (s32)toonTableTimer++ >> 1 & (TOON_TABLE_SIZE - 1);
    for (s32 i = 0; i < TOON_TABLE_SIZE; i++) {
        toonTable[i] = Stage::starToonTable[color];
        color = (color + 1) & (TOON_TABLE_SIZE - 1);
    }
    G3X_SetToonTable(toonTable);
}

void GFX::resetToonTable()
{
    toonTableTimer = 0;
    for (s32 i = 0; i < TOON_TABLE_SIZE; i++)
        toonTable[i] = Stage::starToonTable[i];
    G3X_SetShading(false);
    G3X_SetToonTable(toonTable);
}

void GFX::setViewMatrix(const MtxFx43& matrix)
{
    Game::viewMatrix = matrix;
    MTX_Inverse43(&Game::viewMatrix, &Game::inverseViewMatrix);
}

void GFX::reset3D()
{
    if ((GX_GetPower() & GX_POWER_3D) == GX_POWER_3D)
        G3X_Reset();
}

void GFX::init3D()
{
    G3D::initialize();
    NNS_G3dGeFlushBuffer();
    G3X_InitTable();
    G3X_InitMtxStack();
    G3X_AlphaBlend(true);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7FFF, 63, false);
    G3_ViewPort(0, 0, GX_LCD_WIDTH - 1, GX_LCD_HEIGHT - 1);
    G3i_OrthoW_(FX32(96), FX32(-96), FX32(-128), FX32(128), FX32(1), FX32(1000), FX32(1), true, NULL);
    G3_StoreMtx(0);
    G3_SwapBuffers(sortMode, bufferMode);
}

void GFX::updateBackgrounds()
{
    if ((bgModes & GFX_BG_MODE(0, BG_MODE_MASK)) == GFX_BG_MODE(0, BG_SCROLL))
        G2_SetBG0Offset((bgX[0] + bgShakeX[0]) >> 12, (bgY[0] + bgShakeY[0]) >> 12);

    if ((bgModes & GFX_BG_MODE(1, BG_MODE_MASK)) == GFX_BG_MODE(1, BG_SCROLL))
        G2_SetBG1Offset((bgX[1] + bgShakeX[1]) >> 12, (bgY[1] + bgShakeY[1]) >> 12);

    switch (bgModes & GFX_BG_MODE(2, BG_MODE_MASK)) {
    case GFX_BG_MODE(2, BG_SCROLL):
        G2_SetBG2Offset((bgX[2] + bgShakeX[2]) >> 12, (bgY[2] + bgShakeY[2]) >> 12);
        break;
    case GFX_BG_MODE(2, BG_AFFINE):
        G2_SetBG2Affine(bgMatrices[0], bgCenterX[0], bgCenterY[0], (bgX[2] + bgShakeX[2]) >> 12, (bgY[2] + bgShakeY[2]) >> 12);
        break;
    }

    switch (bgModes & GFX_BG_MODE(3, BG_MODE_MASK)) {
    case GFX_BG_MODE(3, BG_SCROLL):
        G2_SetBG3Offset((bgX[3] + bgShakeX[3]) >> 12, (bgY[3] + bgShakeY[3]) >> 12);
        break;
    case GFX_BG_MODE(3, BG_AFFINE):
        G2_SetBG3Affine(bgMatrices[1], bgCenterX[1], bgCenterY[1], (bgX[3] + bgShakeX[3]) >> 12, (bgY[3] + bgShakeY[3]) >> 12);
        break;
    }
}

void GFX::onBeginFrame()
{
}

void GFX::initBackgrounds()
{
    bgModes = 0;
    for (s32 i = 0; i < 3; i++) {               // the last one is left out
        bgShakeX[i] = 0;
        bgShakeY[i] = 0;
    }
}

void Game::storeDataCache(const void* ptr, u32 size)
{
    if (size < DATA_CACHE_SIZE)
        DC_StoreRange(ptr, size);
    else
        DC_StoreAll();
}

void Game::flushDataCache(const void* ptr, u32 size)
{
    if (size < DATA_CACHE_SIZE)
        DC_FlushRange(ptr, size);
    else
        DC_FlushAll();
}
