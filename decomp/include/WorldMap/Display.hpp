#pragma once

#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

// How the scenes around the world map set up the screens.
namespace WorldMap {

inline void resetBanks()
{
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
}

// The main engine: a 3D picture with sprites, and three backgrounds that aren't shown.
inline void setupMainScreen()
{
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    NNS_GfdInitFrmTexVramManager(2, true);
    NNS_GfdInitFrmPlttVramManager(0x10000, true);
    GX_SetOBJVRamModeBmp(0x20);
    Game::visiblePlaneMain = GX_PLANE_BG0 | GX_PLANE_OBJ;
    G2_SetBG0Priority(1);
    G2_SetBG1Priority(2);
    G2_SetBG2Priority(3);
    G2_SetBG3Priority(0);
    GX_SetBGScrOffset(1);
    GX_SetBGCharOffset(0);
    G2_SetBG1Control(GX_BGCNT(3, GX_BGCNT_256_COLORS, 0x10, 0, 1));
    G2_SetBG2Control(GX_BGCNT(2, 0, 0xC, 0, 1));
    G2_SetBG3Control(GX_BGCNT(2, 0, 0x14, 0, 1));
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    REG_BG1OFS = 0;
    REG_BG2OFS = 0;
    REG_BG3OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
}

// Tiles of one color, all 15 or 0.
inline void fillTiles(void* tiles, u8 color, s32 size)
{
    u8* dest = (u8*)tiles;
    for (s32 i = 0; i < size; i++)
        MI_CpuCopy8(&color, dest++, 1);
}

}
