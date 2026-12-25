// ov000
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/Player.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define TO_TILE(pixels) ((pixels) & 0xFFF0)
#define TILE_PIXELS 16
#define CELL_SIZE 8
#define TILE_CELLS 4
#define BG2_TILES 32

// BG2 holds this much of the level around the screen.
#define BG2_MARGIN 128
#define BG2_REACH 368

#define MODEL_TILE_MAP_SIZE 0x400

#define EVENT_OF_HIDDEN_TILE 61

enum Tile {
    TILE_HIDDEN = 1,                        // only there while an event is on
    TILE_HIDDEN_BLOCK_FIRST = 0xB0,
    TILE_HIDDEN_BLOCK_LAST = 0xB7
};

#define TILESET_EVENT_TILES 0x17

const u16 StageLayout::replacements[REPLACEMENT_COUNT] = {
    0, 0x18, 0x50, 0x55, 0x94, 0x22, 0x29, 0x16, 0x17, 0x1C, 0x47, 0x54, 0x5F, 0x28, 1, 0xB3,
    0x2D, 0x1D, 0x3C, 8, 0x19, 0x70, 0x71, 0x80, 0x81, 0x72, 0x82, 0x73, 0x83, 0x8A, 0x8B, 0x74,
    0x84, 0x75, 0x85, 0x7A, 0x7B, 0x9E, 0x9F, 0xBE, 0xBF, 0xAE, 0xAF, 0xAB, 0xBB, 0xAC, 0xBC, 0xAD,
    0xBD, 0x76, 0x77, 0x86, 0x87, 0x78, 0x79, 0x88, 0x89, 0xE4, 0xE5, 0xF4, 0xF5, 0xE7, 0xF7, 0xE9,
    0xFA, 0xD6, 0xD7, 0xE6, 0xF6, 0xE8, 0xF8, 0xC6, 0xC7, 0xDE, 0xDF, 0xD8, 0xD9, 0xC8, 0xC9, 0xC3,
    0xD3, 0xC4, 0xD4, 0xC5, 0xD5, 0xEA, 0xEB, 0xFA, 0xFB, 0xED, 0xFD, 0xEF, 0xFF, 0xDA, 0xDB, 0xFC,
    0xEC, 0xEE, 0xFE, 0xCA, 0xCB, 0xCE, 0xCF, 0xDC, 0xDD, 0xCC, 0xCD, 0xC0, 0xD0, 0xC1, 0xD1, 0xC2,
    0xD2, 0x96, 0x97, 0x98, 0x99, 0x9C, 0x9D, 0x91, 0x92, 0x7E, 0x7F, 0x8E, 0x8F, 0xA0, 0xA1, 0x9A,
    0x9B, 0x1B, 0x30, 0x31, 0x2B, 0x2A, 0x2E, 0x2F, 0x66, 0x68, 0x69, 0x6A
};

const u16 StageLayout::lastingTiles[] = {
    0x24, 0x26, 0x22, 0x20, 0x43, 0x53, 0xB2, 0x40, 0x51, 0x68, 0x69, 0x6A, 0x45, 0x4D, 0x30, 0xFFFF
};

// The textures of the tiles that are put into the level, from REPLACE_WITH_MODEL_FIRST on.
static const u8 replacementTextures[] = {
    0xC, 0xE, 1, 2, 0x11, 0x10, 0x13, 0x12, 0x15, 0x16, 0xB, 0xD, 0x14, 0xF, 0x17, 0x18,
    0xB, 0xD, 1, 2, 0xC, 0xE, 0x11, 0x10, 0x14, 0xF, 0x13, 0x12, 8, 0xA, 7, 9,
    4, 6, 3, 5, 0x20, 0x22, 0x1D, 0x1E, 0x25, 0x24, 0x27, 0x26, 0x29, 0x2A, 0x1F, 0x21,
    0x28, 0x23, 0x2B, 0x2C, 0x1F, 0x21, 0x1D, 0x1E, 0x20, 0x22, 0x25, 0x24, 0x28, 0x23, 0x27, 0x26,
    0x34, 0x36, 0x31, 0x32, 0x39, 0x38, 0x3B, 0x3A, 0x3D, 0x3E, 0x33, 0x35, 0x3C, 0x37, 0x3F, 0x40,
    0x33, 0x35, 0x31, 0x32, 0x34, 0x36, 0x39, 0x38, 0x3C, 0x37, 0x3B, 0x3A, 0x74, 0x6D, 0x70, 0x71,
    0x73, 0x76, 0x6B, 0x6C, 0x73, 0x76, 0x74, 0x6D, 0x70, 0x71, 0x72, 0x75
};

const u8 StageLayout::modelTileTextures[TILESET_FIRST - MODEL_TILE_FIRST] = {
    0xC, 0xE, 0x11, 0x13, 0xB, 0x14, 8, 0xA, 4, 6, 0x17, 0x18, 0x57, 0x59, 0x73, 0x76,
    1, 2, 0x10, 0x12, 0xD, 0xF, 7, 9, 3, 5, 0x15, 0x16, 0x56, 0x58, 0x74, 0x6D,
    0, 0x6B, 0x6C, 0, 0, 0x77, 0x74, 0x6D, 0x70, 0x71, 0x72, 0x75, 0x73, 0x76, 0xB, 0xD,
    0x70, 0x71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x11, 0x14, 0x13, 0xC, 0xE,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0xF, 0x12, 1, 2,
    0x39, 0x3C, 0x3B, 0x25, 0x28, 0x27, 0x2B, 0x2C, 0x20, 0x22, 0x3F, 0x40, 0x34, 0x36, 0x33, 0x35,
    0x38, 0x37, 0x3A, 0x24, 0x23, 0x26, 0x29, 0x2A, 0x1D, 0x1E, 0x3D, 0x3E, 0x31, 0x32, 0x1F, 0x21,
    0, 0, 0, 0, 0x20, 0x22, 0x1F, 0x25, 0x28, 0x27, 0x34, 0x36, 0x35, 0x39, 0x3C, 0x3B,
    0, 0, 0, 0, 0x1D, 0x1E, 0x21, 0x24, 0x23, 0x26, 0x31, 0x32, 0x33, 0x38, 0x37, 0x3A
};

const u32 StageLayout::tilesetBehaviorFileIDs[TILESET_COUNT] = {
    0x4D, 0xC3040064, 0x53, 0x34, 0x49, 0x5D, 0x53, 0x66,
    0x4D, 0x3C, 0x3C, 0x39, 0x4D, 0x44, 0x44, 0x3F,
    0x3E, 0x5B, 0xC404005A, 0x39, 0x3B, 0x4B, 0x3E, 0x50,
    0x3D, 0x3D, 0x5B, 0x4D, 0x5B, 0xC6000037, 0x36, 0x67,
    0x64, 0x44, 0x4D, 0xC1000032, 0x31, 0x46, 0x47, 0x60,
    0x4F, 0xC3040064, 0x40, 0x41, 0x42, 0x64, 0x43, 0x5F,
    0x3C, 0x62, 0x44, 0x39, 0x53, 0x53, 0x39, 0x45,
    0x3F, 0x5D, 0x65, 0x48, 0x3A, 0x63, 0x62, 0x52,
    0x3B, 0x53, 0x3B, 0x4B, 0x4B, 0x4B, 0x4B, 0x4B,
    0x4B, 0x33, 0x4A, 0xC204004D
};

// TileType of the tiles that all stages have.
static const u32 commonBehaviors[StageLayout::TILESET_FIRST] = {
    0, 0x2A, 0, 0, 0, 0, 0, 0x23,
    0x10000, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x28, 0x29, 0, 0, 0x4000000, 0x4000000,
    0x80000, 0x80002, 0x80000000, 0x80001, 0x80000200, 0, 0, 0,
    0x28, 0x29, 0x20000, 0x20002, 0, 0, 0, 0,
    0x10000, 0x20001, 0x10000, 0x80003, 0x8000003, 0x20004, 0, 0,
    0x50010, 0x50011, 0, 0, 0, 0, 0, 0,
    0, 0x10000, 0, 0, 0, 0, 0x1000000, 0x1000001,
    0x50000, 0x50001, 0x50002, 0x50003, 0x50004, 0x50005, 0x50006, 0x50007,
    0x50008, 0x50009, 0x5000A, 0x5000B, 0x5000C, 0x5000D, 0x5000E, 0x5000F,
    0x100000, 0x100001, 0x100002, 0x100003, 0x100004, 0x100005, 0x100006, 0x100007,
    0x100008, 0x100009, 0x10000A, 0x10000B, 0x10000C, 0x10000D, 0x10000E, 0x10000F,
    0, 0, 0, 0, 0, 0, 0x10000, 0,
    0x20000, 0x20000, 0x20000, 0, 0, 0, 0, 0,
    0x1010020, 0x1010021, 0x1010028, 0x101002A, 0x1010024, 0x101002C, 0x101002E, 0x101002E,
    0x1010026, 0x1010027, 0x1010035, 0x1010037, 0x101003F, 0x101003F, 0x101001C, 0x101001D,
    0x1010022, 0x1010023, 0x1010029, 0x101002B, 0x1010025, 0x101002D, 0x101002F, 0x101002F,
    0x1010026, 0x1010027, 0x1010031, 0x1010033, 0x101003F, 0x101003F, 0x1010010, 0x1010012,
    0, 0x1010039, 0x101003B, 0x2000000, 0x2000000, 0x101003F, 0x1010030, 0x1010032,
    0x1010038, 0x101003A, 0x1010036, 0x101003E, 0x101003C, 0x101003D, 0x1010004, 0x1010005,
    0x1010018, 0x101001A, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0x1010008, 0x101000C, 0x101000A, 0x1010000, 0x1010001,
    0x20040030, 0x20040031, 0x20040032, 0x20040033, 0x20040034, 0x20040035, 0x20040036, 0x20040037,
    0, 0, 0, 0x1010009, 0x101000D, 0x101000B, 0x1010002, 0x1010003,
    0x1010088, 0x101008C, 0x101008A, 0x1010048, 0x101004C, 0x101004A, 0x1010075, 0x1010077,
    0x1010040, 0x1010041, 0x10100B5, 0x10100B7, 0x1010080, 0x1010081, 0x1010084, 0x1010085,
    0x1010089, 0x101008D, 0x101008B, 0x1010049, 0x101004D, 0x101004B, 0x1010071, 0x1010073,
    0x1010042, 0x1010043, 0x10100B1, 0x10100B3, 0x1010082, 0x1010083, 0x1010044, 0x1010045,
    0, 0, 0, 0, 0x1010060, 0x1010061, 0x1010064, 0x1010068,
    0x101006C, 0x101006A, 0x10100A0, 0x10100A1, 0x10100A5, 0x10100A8, 0x10100AC, 0x10100AA,
    0, 0, 0, 0, 0x1010062, 0x1010063, 0x1010065, 0x1010069,
    0x101006D, 0x101006B, 0x10100A2, 0x10100A3, 0x10100A4, 0x10100A9, 0x10100AD, 0x10100AB
};

void StageLayout::changeTile(u32 x, u32 y, u32 id)
{
    u32 playerID = Game::localPlayerID;
    if (id >= REPLACEMENT_COUNT)
        return;
    if (id == REPLACE_WITH_BRICK && (switches & SWITCH_COINS)) {
        Net::getRandom();
        id = REPLACE_WITH_COIN;
        if (y >= (u16)(-Stage::liquidPosition[playerID] >> 12))
            id = REPLACE_WITH_WATER_COIN;
    }

    u16 newTile = replacements[id];
    u32 oldTile;
    if (turns(playerID)) {
        oldTile = changeTurnedTile(x, y, newTile, playerID);
    } else {
        if (Stage::hasSetting(STAGE_WRAP_AROUND))
            x &= wrapMask;
        u16& tile = getTile(x, y);
        if (!Game::isVS() && isLastingTile(tile))
            setTileCleared(x, y);
        oldTile = tile;
        tile = newTile;
    }

#ifdef NSMB_PC
    u32& place = PC_modelTilePlaces[getModelTileIndex(x, y)];
    if (place == PC_tilePlace(x, y))
        place = 0;
#endif
    // Is the place in BG2?
    u16 lookShift = lookShifts[playerID];
    u16 reach = lookShift + BG2_REACH;
    u16 margin = BG2_MARGIN - lookShift;
    u16 scrollX = Stage::scrollX[playerID][Stage::BG_TILES] >> 12;
    if (Stage::hasSetting(STAGE_WRAP_AROUND)) {
        u16 left = (scrollX - margin) & wrapMask;
        u16 right = (scrollX + reach) & wrapMask;
        u8 visible = 0;
        if (left < right) {
            if (left < x && x < right)
                visible++;
        } else if (x <= right || x >= left) {
            visible++;
        }
        if (visible == 0)
            return;
    } else {
        if ((s16)(reach + scrollX) < (s16)x || (s16)(scrollX - margin) > (s16)x)
            return;
    }
    s32 scrollY = (u16)(Stage::scrollY[playerID][Stage::BG_TILES] >> 12);
    if (scrollY + BG2_REACH < (s32)y || scrollY - BG2_MARGIN > (s32)y)
        return;

    if (id >= REPLACE_WITH_MODEL_FIRST && id <= REPLACE_WITH_MODEL_LAST) {
        modelTileMap[getModelTileIndex(x, y)] = replacementTextures[id - REPLACE_WITH_MODEL_FIRST];
#ifdef NSMB_PC
        place = PC_tilePlace(x, y);
#endif
        return;
    }
    if (oldTile >= MODEL_TILE_FIRST && oldTile < TILESET_FIRST
        && modelTileTextures[(u16)(oldTile - MODEL_TILE_FIRST)] != 0) {
        modelTileMap[getModelTileIndex(x, y)] = 0;
#ifdef NSMB_PC
        place = PC_tilePlace(x, y);
#endif
        return;
    }

    u16 left = TO_TILE(x);
    u16 top = TO_TILE(y);
    if (Stage::hasSetting(STAGE_WRAP_AROUND) && Game::scrollingWrapX == 0)
        left &= 0xF0;
    u8 count = changedTileCount;
    if (count < 64) {
        ChangedTile& change = changedTiles[count++];
        change.upperCells = getCells(left, top);
        change.lowerCells = getCells(left, top + CELL_SIZE);
        change.cells = newTile * TILE_CELLS;
    }
    changedTileCount = count;
}

u32 StageLayout::getTileBehavior(u32 x, u32 y, s32 playerNo)
{
    if (turns(playerNo))
        x = (u16)(x + turnOffset);
    readTileBehavior(getTile(x, y));
    return tileBehavior;
}

void StageLayout::readTileBehavior(u16 tile)
{
    u32 behavior;
    if (tile < TILESET_FIRST) {
        behavior = commonBehaviors[tile];
        if (switches != 0)
            behavior = getSwitchedBehavior(behavior, tile);
        if (tile == replacements[14] && !(Stage::events >> EVENT_OF_HIDDEN_TILE & 1))
            behavior = TILE_EMPTY;
        if (tile >= TILE_HIDDEN_BLOCK_FIRST && tile <= TILE_HIDDEN_BLOCK_LAST) {
            Player* player = Game::getPlayer(0);
            if (player != NULL && player->isMega())
                behavior = TILE_EMPTY;
        }
    } else {
        if (tile >= TILE_COUNT) {
            tileBehavior = TILE_EMPTY;
            return;
        }
        u16 index = tile - TILESET_FIRST;
        behavior = tilesetBehaviors[index];
        if (tileset == TILESET_EVENT_TILES)
            behavior = getEventTileBehavior(behavior, index);
        if (conveyorsReversed)
            behavior = getReversedConveyor(behavior);
    }
    tileBehavior = behavior;
}

void StageLayout::drawTileRow(u16 x, u16 y)
{
    u16 wrap = Game::wrapX >> 12;
    u16* cells = tileCells;
    x &= wrap;
    for (u16 i = 0; i < BG2_TILES; i++) {
        if (x < WIDTH) {
            u16 first = showModelTile(getTile(x, y), x, y) * TILE_CELLS;
            MIi_CpuCopy16(&cells[first], getCells(x, y), CELL_SIZE / 2);
            MIi_CpuCopy16(&cells[(u16)(first + 2)], getCells(x, y + CELL_SIZE), CELL_SIZE / 2);
        }
        x = (x + TILE_PIXELS) & wrap;
    }
}

void StageLayout::drawTileColumn(u16 x, u16 y, u16 fromX)
{
    if (fromX == 0)
        fromX = x;
    u16* cells = tileCells;
    for (u16 i = 0; i < BG2_TILES; i++) {
        if (y < HEIGHT) {
            u16 first = showModelTile(getTile(fromX, y), fromX, y) * TILE_CELLS;
            MIi_CpuCopy16(&cells[first], getCells(x, y), CELL_SIZE / 2);
            MIi_CpuCopy16(&cells[(u16)(first + 2)], getCells(x, y + CELL_SIZE), CELL_SIZE / 2);
        }
        y += TILE_PIXELS;
    }
}

u32 StageLayout::getChunkID(u32 x, u32 y)
{
    if (Stage::hasSetting(STAGE_WRAP_AROUND))
        x &= wrapMask;
    if (x < WIDTH && y < HEIGHT)
        return chunkMap[(x >> 8) + (y >> 8 << 5)];
    return 0;
}

void StageLayout::loadTiles()
{
    chunkCount = 1;
    MI_CpuClear32(chunkMap, sizeof(chunkMap));
    MI_CpuClear32(scrollChunkMap, sizeof(scrollChunkMap));
    for (u16 i = 0; i < CHUNK_COUNT; i++)
        chunks[i] = NULL;

    u16* chunk = new u16[CHUNK_TILES];
    MIi_CpuClear16(replacements[14], chunk, CHUNK_SIZE);
    chunks[0] = chunk;
    loadTileObjects(Stage::loadedAreaID);
    if (Stage::hasSetting(STAGE_WRAP_AROUND))
        repeatChunks();
    for (u16 i = 0; i < MODEL_TILE_MAP_SIZE; i++)
        modelTileMap[i] = 0;
#ifdef NSMB_PC
    MI_CpuClear32(PC_modelTilePlaces, sizeof(PC_modelTilePlaces));
#endif

    if (Game::isVS()) {
        for (u16 i = 0; i < chunkCount; i++) {
            u16* copy = new u16[CHUNK_TILES];
            chunks[i + CHUNK_COUNT / 2] = copy;
            MIi_CpuCopy16(chunks[i], copy, CHUNK_SIZE);
        }
    }
    setupScrollChunks();
}

void StageLayout::repeatChunks()
{
    u16 playerID = Game::localPlayerID;
    u16 bottom = (u16)((Entrance::getViewBottomBoundary(playerID) + 0xFF) >> 8) + 1;
    if (bottom > CHUNK_ROWS)
        bottom = CHUNK_ROWS;
    u16 left = Entrance::getViewLeftBoundary(playerID) >> 8;
    u16 right = (Entrance::getViewRightBoundary(playerID) + 0xFF) >> 8;
    for (u16 row = Entrance::getViewTopBoundary(playerID) >> 8; row < bottom; row++) {
        u16 first = row * CHUNK_COLUMNS;
        u16 from = left;
        for (u16 column = right; column < CHUNK_COLUMNS; column++, from++)
            chunkMap[first + column] = chunkMap[first + from];
    }
}
