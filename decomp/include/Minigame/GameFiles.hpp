#pragma once

#include "Game/Game.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

// ov128, ov129: how the games load the graphics of their archives in onCreate().
namespace Minigame {

// The colors before these belong to the common screens, the sprites' from 0x100 bytes on to the common sprites.
#define GAME_BG_PALETTE_START 0x60      // bytes
#define GAME_BG_PALETTE_SIZE 0x1A0
#define GAME_SPRITE_PALETTE_SIZE 0x100

typedef void* (*GraphicsAddress)();                                         // G2_GetBG3CharPtr and the like
typedef void (*PaletteLoader)(const void* colors, u32 offset, u32 size);    // GX_LoadBGPltt and the like

// A compressed file of tiles or screen data into a background.
inline void loadGraphics(u32 extFileID, GraphicsAddress getAddress, u32 offset = 0)
{
    void* file = FS::loadExtFile(extFileID);
    MI_UncompressLZ16(file, (u8*)getAddress() + offset);
    FS::unloadFile(file);
}

inline void loadPalette(u32 extFileID, PaletteLoader load, u32 offset, u32 size)
{
    void* file = FS::loadExtFile(extFileID);
    load(file, offset, size);
    FS::unloadFile(file);
}

// The same, with the cache written back to the main memory first.
inline void loadPaletteFlushed(u32 extFileID, PaletteLoader load, u32 offset, u32 size)
{
    void* file = FS::loadExtFile(extFileID);
    Game::flushDataCache(file, size);
    load(file, offset, size);
    FS::unloadFile(file);
}

// The sprites of a game, for both screens.
inline void loadGameSprites(u32 tileFileID, u32 paletteFileID)
{
    void* tiles = FS::loadExtFile(tileFileID);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(paletteFileID);
    Game::flushDataCache(palette, GAME_SPRITE_PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(palette);
}

}
