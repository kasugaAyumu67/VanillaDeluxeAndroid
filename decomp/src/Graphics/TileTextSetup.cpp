#include "Graphics/TileText.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

namespace TileText {

#define UNKNOWN_CHARACTER 235
#define TILE_SIZE 0x20
#define SCREEN_WIDTH 32
#define SCREEN_SIZE 0x800
#define FONT_FILE 0xCA01
#define MESSAGE_FILE 0xCA05

u16 getUnknownCharacter()
{
    return UNKNOWN_CHARACTER;
}

void clearArea(u16* entries, u8 width, u8 height)
{
    for (s32 i = 0; i < height; i++) {
        MIi_CpuClear16(blankTile, entries, (u8)(width * 2));
        entries += SCREEN_WIDTH;
    }
}

void setArea(u16* screenEntries, u16 firstEntry, u8 width, u8 height)
{
    TileText::screenEntries = screenEntries;
    areaEntries = screenEntries + firstEntry;
    areaWidth = width;
    areaHeight = height;
}

void setTiles(u8* tiles, u16 blankTile)
{
    TileText::tiles = tiles;
    TileText::blankTile = blankTile;
    firstTile = blankTile + 1;
    MIi_CpuClear32(0, tiles + blankTile * TILE_SIZE, TILE_SIZE);
    usedTiles = 0;
}

void setup(u8* tiles, u16 blankTile, u8 palette, u16* screenEntries, u16 firstEntry, u8 width, u8 height)
{
    setTiles(tiles, blankTile);
    paletteBits = palette << 12;
    setArea(screenEntries, firstEntry, width, height);
}

void setupScreen(u8* tiles, u16 blankTile, u8 palette, u16* screenEntries, u16 firstEntry, u8 width, u8 height)
{
    setup(tiles, blankTile, palette, screenEntries, firstEntry, width, height);
    MIi_CpuClear16(TileText::blankTile, screenEntries, SCREEN_SIZE);
    messageID = 0xFFFF;
    darker = 0;
    nicknameAid = 0;
}

void setFontFile(void* file)
{
    if (fontTiles != NULL)
        FS::unloadFile(fontTiles);
    fontTiles = (u8*)file;
}

void setMessageFile(void* file)
{
    if (messageFile != NULL)
        FS::unloadFile(messageFile);
    messageFile = (u8*)file;
}

void initialize()
{
    s32 lineWidth = getMaxLineWidth();
    upperTiles = (u32*)Memory::allocate(lineWidth * 2 * TILE_SIZE);
    lowerTiles = upperTiles + lineWidth * 8;
    characterWidths = widths;
    setFontFile(FS::loadExtFile(FONT_FILE));
    setMessageFile(FS::loadExtFile(MESSAGE_FILE));
}

}
