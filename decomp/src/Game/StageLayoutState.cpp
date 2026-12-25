// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

#define SFX_OUTLINE_FILLED 0x12A

enum LayoutFile {                       // the ones with two numbers are others in Mario vs. Luigi
    FILE_GRASSLAND_PALETTES = 0x17B,
    FILE_GRASSLAND_TILES = 0xC7,
    FILE_COMMON_PALETTES = 0x114,
    FILE_COMMON_TILES = 0xC51D0068,
    FILE_ANIMATED_TILES = 0xC51F00CE,
    FILE_COMMON_CELLS = 0xC51E022B,
    FILE_GRASSLAND_CELLS = 0x244
};

// The pictures of two tiles that events change, in the common tiles: the upper half of each; the lower one is LOWER_HALF
// further on. animatedTiles gets a copy of them, and the ones to replace the second.
#define EVENT_TILE_1 0x1480
#define EVENT_TILE_2 0x1500
#define EVENT_TILE_2_CHANGED 0x1E80
#define LOWER_HALF 0x800
#define TILE_HALF_SIZE 0x80

#define COMMON_CELLS_SIZE 0x800
#define TILE_CELLS_SIZE 0x3000
#define GRASSLAND_CELLS 0x1000          // where theirs begin
#define CLEARED_TILES_SIZE 0x4000
#define MODEL_TILE_MAP_SIZE 0x400

enum Outline {                          // dotted ones, by the tile type; the coins stay for different times
    OUTLINE_COIN = TILE_COIN_OUTLINE_FIRST,
    OUTLINE_BLOCK = TILE_COIN_OUTLINE_LAST
};

#define REPLACE_WITH_BLOCK 0x10

#define READY 0xAA                      // what a console sends that is

void StageLayout::loadCommonTiles()
{
    u8* vram = (u8*)bgVram;
    if (!Game::isVS()) {
        FS::loadFileLZ77(FILE_GRASSLAND_PALETTES, vram);
        Game::flushDataCache(vram, 0x400);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(vram, 0x4C00, 0x400);
        GX_EndLoadBGExtPltt();
        FS::loadFileLZ77(FILE_GRASSLAND_TILES, vram + 0xA000);
    }
    if (!Game::isVS()) {
        FS::loadFileLZ77(FILE_COMMON_PALETTES, vram);
        Game::flushDataCache(vram, 0x200);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(vram, 0x5E00, 0x200);
        GX_EndLoadBGExtPltt();
    }
    FS::loadFileLZ77(FILE_COMMON_TILES, vram);

    animatedTiles = (u8*)FS::Cache::loadData(0x1800);
    FS::loadFileLZ77(FILE_ANIMATED_TILES, animatedTiles);
    vram = (u8*)bgVram;
    MIi_CpuCopy16(vram + EVENT_TILE_2_CHANGED, animatedTiles + 0x1400, TILE_HALF_SIZE * 2);
    MIi_CpuCopy16(vram + EVENT_TILE_2, animatedTiles + 0x1200, TILE_HALF_SIZE);
    MIi_CpuCopy16(vram + EVENT_TILE_2 + LOWER_HALF, animatedTiles + 0x1280, TILE_HALF_SIZE);
    MIi_CpuCopy16(vram + EVENT_TILE_1, animatedTiles + 0x1300, TILE_HALF_SIZE);
    MIi_CpuCopy16(vram + EVENT_TILE_1 + LOWER_HALF, animatedTiles + 0x1380, TILE_HALF_SIZE);

    tileCells = (u16*)FS::Cache::loadData(TILE_CELLS_SIZE);
    FS::loadExtFile(FILE_COMMON_CELLS, tileCells, COMMON_CELLS_SIZE);
    if (!Game::isVS())
        FS::loadExtFile(FILE_GRASSLAND_CELLS, tileCells + GRASSLAND_CELLS, 0x1000);

    if (!Game::isVS()) {
        for (u32 i = 0; i < 4; i++) {
            u16* tiles = (u16*)FS::Cache::loadData(CLEARED_TILES_SIZE);
            MIi_CpuClear16(0, tiles, CLEARED_TILES_SIZE);
            clearedTiles[i] = tiles;
        }
    }

    Stage::cameraHeld[0] = false;
    Stage::cameraHeld[1] = false;
    backgroundRasterA = NULL;
    backgroundRasterB = NULL;
    foregroundRasterA = NULL;
    foregroundRasterB = NULL;
    tallScreens[0] = NULL;
    tallScreens[1] = NULL;
    for (u16 i = 0; i < CHUNK_COUNT; i++) {
        chunks[i] = NULL;
        if (i < SCROLL_CHUNK_COMMON_COUNT) {
            scrollChunks[i] = (u16*)FS::Cache::loadData(CHUNK_SIZE);
            FS::loadExtFile(scrollChunkFileIDs[i], scrollChunks[i]);
        } else {
            scrollChunks[i] = NULL;
        }
    }
    tilesetBehaviors = NULL;
    modelTileMap = (u8*)FS::Cache::loadData(MODEL_TILE_MAP_SIZE);
    unk020CAD48 = NULL;
    backgroundPalettes = NULL;
    tilesetPalettes = NULL;
    foregroundPalettes = NULL;
}

void StageLayout::setupDisplay()
{
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetBGScrOffset(1);
    GX_SetBGCharOffset(0);
    G2_SetBG1Control(GX_BGCNT(3, GX_BGCNT_256_COLORS, 0x18, 2, 1));
    G2_SetBG2Control(GX_BGCNT(2, 0, 0x10, 0, 1));
    G2_SetBG3Control(GX_BGCNT(2, 0, 0x14, 2, 1));
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
}

void StageLayout::releaseCamera(s32 playerID)
{
    if (!Stage::cameraHeld[playerID])
        return;
    Stage::cameraHeld[playerID] = false;
    CameraReturn& way = cameraReturns[playerID];
    way.x = (Stage::scrollX[playerID][Stage::BG_TILES] + FX32(1) - 1) & ~(FX32(1) - 1);
    way.y = (Stage::scrollY[playerID][Stage::BG_TILES] + FX32(1) - 1) & ~(FX32(1) - 1);
    way.stateX = CameraReturn::BEGINS;
    way.stateY = CameraReturn::BEGINS;
}

fx32 StageLayout::approach(fx32 value, fx32 target, fx32 step)
{
    if (value > target) {
        value -= step;
        if (value < target)
            value = target;
    } else {
        value += step;
        if (value > target)
            value = target;
    }
    return value;
}

fx32 StageLayout::approachZero(fx32 value, fx32 step)
{
    if (value > 0) {
        value -= step;
        if (value < 0)
            value = 0;
    } else {
        value += step;
        if (value > 0)
            value = 0;
    }
    return value;
}

void StageLayout::resetTiles()
{
    doLayoutReset = false;
    if (!Game::isVS())
        return;
    for (u16 i = 0; i < chunkCount; i++)
        MIi_CpuCopy16(chunks[i + CHUNK_COUNT / 2], chunks[i], CHUNK_SIZE);
    loadedBottom = loadedTop;           // BG2 is drawn again
}

bool StageLayout::syncStart()
{
    if (startByte.read(0) == READY && startByte.read(1) == READY) {
        startByte.write(0);
        return true;
    }
    startByte.write(READY);
    return false;
}

void StageLayout::fillCoinOutline(u32 tileType, u16 x, u16 y)
{
    u16 i = lastOutlinedTile + 1;
    if (i >= 64)
        i = 0;
    lastOutlinedTile = i;
    OutlinedTile& tile = outlinedTiles[i];
    tile.x = x;
    tile.y = y;
    if (tileType == OUTLINE_BLOCK) {
        tile.timer = 28;
        tile.tileID = REPLACE_WITH_BLOCK;
    } else {
        tile.tileID = REPLACE_WITH_COIN;
        tile.timer = tileType == OUTLINE_COIN ? 32 : 56;
    }
    chunks[getChunkID(x, y)][((x & 0xF0) >> 4) + (y & 0xF0)] = replacements[REPLACE_WITH_NOTHING];
}

void StageLayout::updateOutlinedTiles()
{
    Vec3 position;
    for (u16 i = 0; i < 64; i++) {
        OutlinedTile& tile = outlinedTiles[i];
        if (tile.timer != 0 && --tile.timer == 0) {
            changeTile(tile.x, tile.y, tile.tileID);
            position.x = tile.x << 12;
            position.y = -(tile.y << 12);
            SND::playSFX(SFX_OUTLINE_FILLED, &position);
        }
    }
}
