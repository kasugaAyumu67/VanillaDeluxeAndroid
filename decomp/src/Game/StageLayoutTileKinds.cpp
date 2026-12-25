// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/CollisionMgr.hpp"
#include "System/FS.hpp"

#define FILE_COMMON_BEHAVIORS 0x4E
#define TILESET_BEHAVIORS_SIZE 0x1400
#define COMMON_BEHAVIORS_OFFSET 0xC00       // these are for the tiles from 0x400 on

#define EVENT_OF_TILES 13                   // and the next two

enum Tile {
    TILE_SWITCHED_1D = 0x1D,
    TILE_SWITCHED_1E = 0x1E,
    TILE_COIN_OUTLINE_2 = 0x24,
    TILE_COIN_OUTLINE_1 = 0x25,
    TILE_SWITCHED_27 = 0x27,
    TILE_SWITCHED_28 = 0x28,
    TILE_WATER_COIN = 0x29,
    TILE_WATER_1 = 0x93,
    TILE_WATER_2 = 0x94,
    TILE_GOAL = 0x5B2
};

const u16 StageLayout::clearedTileBits[16] = {
    0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100,
    0x80, 0x40, 0x20, 0x10, 8, 4, 2, 1
};

// Pipes and ropes of some tilesets have tiles of their own: from 0x300, 0x315, 0x5B0 and 0x5F0 on.
static const u8 textures300[] = {
    0x46, 0x47, 0x48, 0x4A, 0x4B, 0x4D, 0x4E, 0x50, 0x51, 0x52, 0x53, 0x55, 0x45
};

static const u8 textures315[] = {
    0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A
};

static const u8 textures5B0[] = {
    0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E
};

static const u8 textures5F0[] = {
    0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82
};

static const u8 quicksandTextures[] = { 0x5E, 0x5A };

// These also stay in BG2, behind the water.
static const u16 waterTiles[] = { TILE_WATER_1, TILE_WATER_2, TILE_WATER_COIN, 0xFFFF };
static const u8 waterTextures[] = { 0x78, 0x79, 0x79 };

#ifdef NSMB_PC          // for pc/screen/level.cpp, which draws a whole level
extern "C" const void* const PC_tileKinds[];
extern "C" const void* const PC_tileKinds[] = { textures300, textures315, quicksandTextures, waterTiles };

#include "PC/View.hpp"
u32 PC_modelTilePlaces[0x400];
#endif

// Three groups of eight. Each group is solid in some way while its event is on.
static const u16 eventTiles[] = {
    0x1A5, 0x1B4, 0x1B5, 0x1AE, 0x1BE, 0x1BF, 0, 0,
    0x1A7, 0x1B6, 0x1B7, 0x1AC, 0x1BC, 0x1BD, 0, 0,
    0x1A9, 0x1B8, 0x1B9, 0x1AA, 0x1BA, 0x1BB, 0xFFFF
};

static const u32 eventTileBehaviors[] = {
    TILE_SOLID, TILE_PARTIAL | 10, TILE_SOLID, TILE_SOLID, TILE_SOLID, TILE_PARTIAL | 5
};

// Where clearedTiles has the bits of the 16 columns that a place is in.
static inline u16 getClearedRow(u32 x, u32 y)
{
    u16 row = ((y & 0xF00) >> 8 << 9) + ((y & 0xF0) >> 4);
    return ((x & 0x1F00) >> 8 << 4) + row;
}

bool StageLayout::isTileCleared(u32 x, u32 y)
{
    if (Game::isVS())
        return false;
    u16 row = clearedTiles[Stage::loadedArea][getClearedRow(x, y)];
    return (row & clearedTileBits[(x & 0xF0) >> 4]) != 0;
}

void StageLayout::setTileCleared(u32 x, u32 y)
{
    if (Game::isVS())
        return;
    clearedTiles[Stage::loadedArea][getClearedRow(x, y)] |= clearedTileBits[(x & 0xF0) >> 4];
}

void StageLayout::loadTilesetBehaviors()
{
    if (tilesetBehaviors == NULL)
        tilesetBehaviors = new u32[TILESET_BEHAVIORS_SIZE / sizeof(u32)];
    MIi_CpuClear16(0, tilesetBehaviors, TILESET_BEHAVIORS_SIZE);
    if (tileset != 0xFFFF) {
        u32 fileID = tilesetBehaviorFileIDs[tileset];
        if (fileID != CACHE_DATA_FILE_ID)
            FS::loadExtFile(fileID, tilesetBehaviors);
    }
    if (!Game::isVS())
        FS::loadExtFile(FILE_COMMON_BEHAVIORS, (u8*)tilesetBehaviors + COMMON_BEHAVIORS_OFFSET);
}

u32 StageLayout::getEventTileBehavior(u32 behavior, u16 index)
{
    u16 tile = index + TILESET_FIRST;
    u8 events = Stage::events >> EVENT_OF_TILES & 7;
    if (tile < 0x1A0 || tile >= 0x1C0)
        return behavior;
    u16 i = 0;
    while (eventTiles[i] != tile) {
        i++;
        if (eventTiles[i] == 0xFFFF)
            return behavior;
    }
    switch (i >> 3) {
    case 0:
        if (events & 1)
            behavior = eventTileBehaviors[i & 7];
        break;
    case 1:
        if (events & 2)
            behavior = eventTileBehaviors[i & 7];
        break;
    case 2:
        if (events & 4)
            behavior = eventTileBehaviors[i & 7];
        break;
    }
    return behavior;
}

u32 StageLayout::getReversedConveyor(u32 behavior)
{
    if (behavior == (TILE_SOLID | TILE_CONVEYOR_LEFT))
        return TILE_SOLID | TILE_CONVEYOR_RIGHT;
    if (behavior == (TILE_SOLID | TILE_CONVEYOR_LEFT | TILE_CONVEYOR_FAST))
        return TILE_SOLID | TILE_CONVEYOR_RIGHT | TILE_CONVEYOR_FAST;
    if (behavior == (TILE_SOLID | TILE_CONVEYOR_RIGHT))
        return TILE_SOLID | TILE_CONVEYOR_LEFT;
    if (behavior == (TILE_SOLID | TILE_CONVEYOR_RIGHT | TILE_CONVEYOR_FAST))
        return TILE_SOLID | TILE_CONVEYOR_LEFT | TILE_CONVEYOR_FAST;
    return behavior;
}

u32 StageLayout::getSwitchedBehavior(u32 behavior, u16 tile)
{
    if (switches & SWITCH_COINS) {
        if (behavior == TILE_COIN)
            return TILE_BRICK;
        if (behavior == TILE_BRICK)
            return TILE_COIN;
        if (tile == TILE_COIN_OUTLINE_2)
            return TILE_COIN | 4;
        if (tile == TILE_COIN_OUTLINE_1)
            return TILE_COIN | 2;
    }
    if (switches & SWITCH_4) {
        if (tile == TILE_SWITCHED_1D)
            return TILE_BREAKABLE | 4;
        if (tile == TILE_SWITCHED_1E)
            return TILE_BREAKABLE | 4;
    }
    if (switches & SWITCH_2) {
        if (tile == TILE_SWITCHED_27)
            return TILE_COIN | 2;
        if (tile == TILE_SWITCHED_28)
            return TILE_COIN;
        if (tile == TILE_SWITCHED_1D)
            return TILE_BREAKABLE;
        if (tile == TILE_SWITCHED_1E)
            return TILE_BREAKABLE;
    }
    return behavior;
}

u16 StageLayout::showModelTile(u16 tile, u16 x, u16 y)
{
    u16 index = getModelTileIndex(x, y);
#ifdef NSMB_PC
    PC_modelTilePlaces[index] = PC_tilePlace(x, y);
#endif
    u8 texture = 0;
    switch (tileset) {
    case 0x01:
    case 0x27:
    case 0x29:
    case 0x2D:
    case 0x2F:
    case 0x31:
    case 0x3A:
        if (tile >= 0x300 && tile <= 0x30C)
            texture = textures300[(u8)(tile - 0x300)];
        if (tile >= 0x311 && tile <= 0x314)
            tile -= 4;
        if ((tile >= 0x320 && tile <= 0x323) || (tile >= 0x32C && tile <= 0x330))
            tile = replacements[REPLACE_WITH_NOTHING];
        if (tile >= 0x315 && tile <= 0x31D)
            texture = textures315[tile - 0x315];
        if (tileset == 0x2F && tile >= 0x1D9 && tile <= 0x1DA)
            texture = quicksandTextures[tile - 0x1D9];
        break;
    }
    switch (tileset) {
    case 0x02:
    case 0x06:
    case 0x14:
    case 0x34:
    case 0x35:
        if (tile >= 0x130 && tile <= 0x131)
            texture = quicksandTextures[tile - 0x130];
        break;
    }

    if (tile >= 0x5B0 && tile <= 0x5BB) {
        u8 goalTexture = textures5B0[tile - 0x5B0];
        if (tile == TILE_GOAL) {
            goalX = x << 12;
            goalY = -(y << 12);
        }
        modelTileMap[index] = goalTexture;
        return tile;
    }
    if (tile >= 0x5F0 && tile <= 0x5F8) {
        modelTileMap[index] = textures5F0[tile - 0x5F0];
        return tile;
    }
    if (texture == 0 && tile >= MODEL_TILE_FIRST && tile < TILESET_FIRST) {
        u8 pipe = modelTileTextures[tile - MODEL_TILE_FIRST];
        if (pipe != 0)
            texture = pipe;
    }
    if (texture == 0) {
        for (u16 i = 0; waterTiles[i] != 0xFFFF; i++) {
            if (tile == waterTiles[i]) {
                modelTileMap[index] = waterTextures[i];
                return tile;
            }
        }
    }
    if (texture == 0)
        modelTileMap[index] = texture;
    if (texture != 0) {
        modelTileMap[index] = texture;
        tile = replacements[REPLACE_WITH_NOTHING];
    }
    return tile;
}

void StageLayout::setTileset(u16 id)
{
    tileset = id;
}

u16* StageLayout::getCells(u16 x, u16 y)
{
    u16* cells;
    if (turn >= TURN_DRAWS)
        cells = turnedCells;
    if (turn < TURN_DRAWS)
        cells = (u16*)G2_GetBG2ScrPtr();
    return cells + ((x & 0x1F8) >> 3) + ((y & 0x1F8) << 3);
}

fx32 StageLayout::clampZoom(fx32 zoom)
{
    if (zoom < FX32(0.5))
        return FX32(0.5);
    if (zoom > FX32(1.5))
        zoom = FX32(1.5);
    return zoom;
}
