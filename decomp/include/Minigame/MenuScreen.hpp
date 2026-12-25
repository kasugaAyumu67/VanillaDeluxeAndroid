#pragma once

#include "Minigame/Files.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

// What the scenes of the menus do to set up their screens.
namespace Minigame {

#define PALETTE_SIZE 0x200              // of an engine's backgrounds, and of its sprites

inline void initMenuDisplay()
{
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetDispSelect(true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
}

inline void loadBGPalette(u32 extFileID)
{
    void* palette = FS::loadExtFile(extFileID);
    GX_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
}

inline void loadSubBGPalette(u32 extFileID)
{
    void* palette = FS::loadExtFile(extFileID);
    GXS_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
}

inline void loadMenuSprites()
{
    FS::loadFileLZ77(FILE_MENU_SPRITE_TILES, (void*)GX_VRAM_OBJ);
    void* palette = FS::loadExtFile(FILE_MENU_SPRITE_PALETTE);
    GX_LoadOBJPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
}

inline void loadSubMenuSprites()
{
    FS::loadFileLZ77(FILE_MENU_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    void* palette = FS::loadExtFile(FILE_MENU_SPRITE_PALETTE);
    GXS_LoadOBJPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
}

#define SCREEN_ENTRY(x, y) ((y) * 32 + (x))         // in a background's map

// For both screens' BG3.
inline void loadMenuTilesOnBoth()
{
    void* file = FS::loadExtFile(FILE_MINIGAME_MENU_TILES);
    u32 size = MI_GetUncompressedSize(file);
    MI_UncompressLZ16(file, G2_GetBG3CharPtr());
    void* subTiles = G2S_GetBG3CharPtr();
    MIi_CpuCopyFast(G2_GetBG3CharPtr(), subTiles, size);
    FS::unloadFile(file);
}

inline void loadMenuPatternOnBoth()
{
    void* file = FS::loadExtFile(FILE_MENU_PATTERN);
    u32 size = MI_GetUncompressedSize(file);
    MI_UncompressLZ16(file, G2_GetBG3ScrPtr());
    void* subScreen = G2S_GetBG3ScrPtr();
    MIi_CpuCopyFast(G2_GetBG3ScrPtr(), subScreen, size);
    FS::unloadFile(file);
}

}
