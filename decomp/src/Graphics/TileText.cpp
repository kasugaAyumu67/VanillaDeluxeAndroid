#include "Graphics/TileText.hpp"
#include "Graphics/BMGReader.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

const u16 TileText::nicknameSpriteTiles[4] = { 0, 0x0014, '%', '6' };
s16 TileText::messageID = -1;
u8 TileText::darker;
u8 TileText::nicknameAid;
u8 TileText::areaWidth;
u8 TileText::areaHeight;
u8 TileText::pixelX;
u16 TileText::firstTile;
u16 TileText::blankTile;
u16 TileText::paletteBits;
u16 TileText::usedTiles;
s32 TileText::lineRow;
const u8* TileText::characterWidths;
u32* TileText::lowerTiles;
u16* TileText::screenEntries;
u16* TileText::areaEntries;
const u16* TileText::nextCharacter;
u8* TileText::tiles;
u8* TileText::messageFile;
u8* TileText::fontTiles;
u32* TileText::upperTiles;

namespace TileText {

#define TILE_SIZE 0x20
#define SCREEN_WIDTH 32                 // tiles
#define NICKNAME_SPRITE_COUNT 3
#define NICKNAME_SPRITE_SIZE 0x80       // of each half
#define NICKNAME_SPRITES_WIDTH 96
#define NICKNAME_SPRITES_BORDER 3

static inline s32 getCenteredX(s32 availableWidth, s32 width)
{
    return (availableWidth - width) >> 1;
}

static inline void copyToSprites(u32 vram, s32 slot)
{
    u8* to = (u8*)(vram + nicknameSpriteTiles[slot] * NICKNAME_SPRITE_SIZE);
    for (s32 i = 0; i < NICKNAME_SPRITE_COUNT; i++) {
        MIi_CpuCopy32((u8*)upperTiles + i * NICKNAME_SPRITE_SIZE, to, NICKNAME_SPRITE_SIZE);
        MIi_CpuCopy32((u8*)lowerTiles + i * NICKNAME_SPRITE_SIZE, to + NICKNAME_SPRITE_SIZE, NICKNAME_SPRITE_SIZE);
        to += 2 * NICKNAME_SPRITE_SIZE;
    }
}

void drawNicknameSprites(const Net::ConsoleInfo* console, s32 screens, s32 slot, s32 centered, u8 darker)
{
    Nickname nickname;
    convertNickname(console, &nickname);
    if (nickname.length == 0)
        return;

    s32 x = centered == 1 ? getCenteredX(NICKNAME_SPRITES_WIDTH, nickname.width) : NICKNAME_SPRITES_BORDER;
    beginLine(x & 7);
    lineRow += (x >> 3) * 8;
    for (s32 i = 0; i < nickname.length; i++)
        drawCharacter(nickname.characters[i], darker);

    if (screens != SUB_SCREEN)
        copyToSprites(GX_VRAM_OBJ, slot);
    if (screens != MAIN_SCREEN)
        copyToSprites(GXS_VRAM_OBJ, slot);
}

// The numbers of the tiles of a line: the upper halves of the characters first.
static inline void setLineEntries(u16* entries, u16 tile, s32 width)
{
    u16 upper = paletteBits | tile;
    u16 lower = upper + width;
    for (s32 i = 0; i < width; i++) {
        entries[0] = upper++;
        entries[SCREEN_WIDTH] = lower++;
        entries++;
    }
}

void drawNickname(u16 aid, s32 entry, s32 width, s32 centered, u8 darker)
{
    drawNickname(Net::getConsoleGameInfo(aid), tiles + (firstTile + usedTiles) * TILE_SIZE, width, centered, darker);
    setLineEntries(screenEntries + entry, firstTile + usedTiles, width);
    usedTiles += width * 2;
}

static inline void copyLine(u8* to, s32 areaWidth, s32 lineWidth)
{
    s32 size = ((lineWidth + 7) >> 3) * TILE_SIZE;
    MIi_CpuCopy32(upperTiles, to, size);
    MIi_CpuCopy32(lowerTiles, to + areaWidth * TILE_SIZE, size);
}

void drawNickname(const Net::ConsoleInfo* console, u8* tiles, s32 width, s32 centered, u8 darker)
{
    Nickname nickname;
    MIi_CpuClear32(0, tiles, width * 2 * TILE_SIZE);
    convertNickname(console, &nickname);
    if (nickname.length == 0)
        return;

    s32 x = centered == 1 ? getCenteredX(width * 8, nickname.width) : 0;
    beginLine(x & 7);
    for (s32 i = 0; i < nickname.length; i++)
        drawCharacter(nickname.characters[i], darker);
    copyLine(tiles + (x >> 3) * TILE_SIZE, width, nickname.width + (x & 7));
}

static inline const u16* getMessage(u32 id)
{
    BMGInfoHeader* info = (BMGInfoHeader*)(messageFile + sizeof(BMGHeader));
    u32 offset = *(u32*)((u8*)&info->firstOffset + id * 8);
    return (const u16*)((u8*)info + info->sectionSize + 8 + offset);
}

void drawMessage(s16 messageID, u16 tile, u16 entry, s32 centered, u8 darker)
{
    nextCharacter = getMessage(messageID);
    TileText::messageID = messageID;
    TileText::darker = darker;
    clearArea(areaEntries, areaWidth, areaHeight);

    bool done;
    do {
        MIi_CpuClear32(0, tiles + (firstTile + tile) * TILE_SIZE, areaWidth * 2 * TILE_SIZE);
        setLineEntries(areaEntries + entry, firstTile + tile, areaWidth);

        s32 lineWidth = getLineWidth(nextCharacter);
        s32 x = centered == 1 ? getCenteredX(areaWidth * 8, lineWidth) : 0;
        done = drawLine(x & 7);
        copyLine(tiles + ((x >> 3) + (firstTile + tile)) * TILE_SIZE, areaWidth, lineWidth + (x & 7));

        tile += areaWidth * 2;
        entry += 2 * SCREEN_WIDTH;
    } while (!done);
    usedTiles = tile;
}

}
