// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageData.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

#define FILE_COMMON_OBJECTS 0xC0010258
#define FILE_COMMON_OBJECT_DATA 0xC0000257
#define FILE_THIRD_OBJECTS 0x290
#define FILE_THIRD_OBJECT_DATA 0x28F
#define NO_FILE 0x7A5

#define PLACED_OBJECTS_SIZE 0x4000
#define COMMON_OBJECTS_SIZE 0x400
#define COMMON_OBJECT_DATA_SIZE 0x800
#define OBJECTS_SIZE 0x800
#define OBJECT_DATA_SIZE 0x2000

enum TileObjectID {
    TILE_OBJECT_TILESET = 0x1000,
    TILE_OBJECT_NONE = 0x1FFF,
    TILE_OBJECT_THIRD = 0x2000,
    TILE_OBJECT_INDEX_MASK = 0xFFF
};

// What a tileset says about an object.
struct TileObjectInfo {
    u16 dataOffset;
    u8 width;
    u8 height;
};
CHECK_SIZEOF(TileObjectInfo, 4);

// An object's data are its rows of tiles, three bytes each: bits, and the tile's number.
enum TileObjectData {
    TILE_REPEATS_ACROSS = 1,        // bits
    TILE_REPEATS_DOWN = 2,          // in the row's first tile
    TILE_AT_END = 4,                // the only bit: stays at the end that the row is drawn from, or to
    TILE_DATA_SIZE = 3,

    SLOPE_PART = 0x80,              // instead of a tile, before the rows of a slope's part
    SLOPE_UP_RIGHT = 0x80,
    SLOPE_UP_LEFT = 0x81,
    SLOPE_DOWN_RIGHT = 0x82,
    SLOPE_DOWN_LEFT = 0x83,
    SLOPE_BEHIND = 0x84,
    SLOPE_AHEAD = 0x85,

    ROW_END = 0xFE,
    OBJECT_END = 0xFF
};

// Tiles that aren't drawn: they say what the chunk is for the camera.
#define SCROLL_MARK_FIRST 1
#define SCROLL_MARK_LAST 6

#define CHUNK_TILES_ACROSS 16

const u32 StageLayout::tilesetObjectFileIDs[TILESET_COUNT] = {
    0x274, 0xC301028C, 0x27C, 0x260, 0x26C, 0x2AE, 0x27C, 0x2B0,
    0x274, 0x29E, 0x29E, 0x298, 0x273, 0x262, 0x262, 0x2A0,
    0x2A4, 0x280, 0xC401027F, 0x298, 0x29D, 0x270, 0x2A4, 0x292,
    0x2A3, 0x2A3, 0x280, 0x28C, 0x280, 0xC6040296, 0x294, 0x2B2,
    0x28C, 0x262, 0x274, 0xC102025D, 0x25B, 0x266, 0x268, 0x284,
    0x276, 0xC301028C, 0x2A6, 0x2A8, 0x2AA, 0x287, 0x2AC, 0x283,
    0x29E, 0x289, 0x262, 0x298, 0x27C, 0x27C, 0x298, 0x264,
    0x2A0, 0x2AE, 0x28E, 0x26B, 0x29B, 0x28B, 0x289, 0x27B,
    0x29D, 0x279, 0x29D, 0x270, 0x270, 0x270, 0x270, 0x270,
    0x270, 0x25F, 0x26F, 0xC2010274
};

const u32 StageLayout::tilesetObjectDataFileIDs[TILESET_COUNT] = {
    0x271, 0xC3000285, 0x277, 0x259, 0x269, 0x2AD, 0x277, 0x2AF,
    0x271, 0x299, 0x299, 0x297, 0x272, 0x261, 0x261, 0x29F,
    0x2A1, 0x27D, 0xC400027E, 0x297, 0x29C, 0x26D, 0x2A1, 0x291,
    0x2A2, 0x2A2, 0x27D, 0x285, 0x27D, 0xC6030295, 0x293, 0x2B1,
    0x285, 0x261, 0x271, 0xC101025C, 0x25A, 0x265, 0x267, 0x281,
    0x275, 0xC3000285, 0x2A5, 0x2A7, 0x2A9, 0x286, 0x2AB, 0x282,
    0x299, 0x288, 0x261, 0x297, 0x277, 0x277, 0x297, 0x263,
    0x29F, 0x2AD, 0x28D, 0x269, 0x29A, 0x28A, 0x288, 0x27A,
    0x29C, 0x278, 0x29C, 0x26D, 0x26D, 0x26D, 0x26D, 0x26D,
    0x26D, 0x25E, 0x26E, 0xC2000271
};

const u8 StageLayout::scrollChunkMarks[6] = {
    0, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4         // as setupScrollChunks knows them
};

const u16 StageLayout::lastingTileReplacements[16] = {
    REPLACE_WITH_NOTHING, 0, 0, 0, 1, 1, 1, 10, 11, 0, 0, 0, 10, 10, 10, 0
};

static const u16 groundTilesA[8] = { 0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101 };
static const u16 groundTilesB[8] = { 0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101 };
static const u16 groundTilesC[8] = { 0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101 };
static const u16 groundTilesOfThree[4] = { 0x100, 0x101, 0x102, 0x100 };

StageLayout::TileRandomizer StageLayout::tileRandomizers[TILESET_COUNT] = {
    &StageLayout::randomizeSixC, NULL, &StageLayout::randomizeSixB, &StageLayout::randomizeTwoRows, NULL,
    &StageLayout::randomizeSixB, &StageLayout::randomizeSixB, NULL, &StageLayout::randomizeSixC,
    &StageLayout::randomizeSixA, &StageLayout::randomizeSixA, &StageLayout::randomizeThree, &StageLayout::randomizeSixC,
    &StageLayout::randomizeSixC, &StageLayout::randomizeSixC, &StageLayout::randomizeSixC, &StageLayout::randomizeSixC,
    &StageLayout::randomizeUpperFour, NULL, &StageLayout::randomizeThree, &StageLayout::randomizeSixA, NULL, NULL, NULL,
    &StageLayout::randomizeFour, &StageLayout::randomizeFour, &StageLayout::randomizeUpperFour, &StageLayout::randomizeSixC,
    &StageLayout::randomizeUpperFour, NULL, NULL, &StageLayout::randomizeSixC, NULL, &StageLayout::randomizeSixC,
    &StageLayout::randomizeSixC, &StageLayout::randomizeTwoRows, &StageLayout::randomizeTwoRows,
    &StageLayout::randomizeSixC, &StageLayout::randomizeSixC, NULL, &StageLayout::randomizeSixC, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, &StageLayout::randomizeSixA, NULL, &StageLayout::randomizeSixC, &StageLayout::randomizeThree,
    &StageLayout::randomizeSixB, &StageLayout::randomizeSixB, &StageLayout::randomizeThree, NULL,
    &StageLayout::randomizeSixC, &StageLayout::randomizeSixB, NULL, NULL, &StageLayout::randomizeSixA, NULL, NULL, NULL,
    &StageLayout::randomizeSixA, NULL, &StageLayout::randomizeSixA, NULL, NULL, NULL, NULL, NULL, NULL,
    &StageLayout::randomizeTwoRows, NULL, &StageLayout::randomizeSixC
};

void StageLayout::loadTileObjects(s32 areaID)
{
    PlacedTileObject* placed = (PlacedTileObject*)Memory::rootHeapPtr->allocate(PLACED_OBJECTS_SIZE, -4);
    TileObjectInfo* commonObjects = (TileObjectInfo*)Memory::rootHeapPtr->allocate(COMMON_OBJECTS_SIZE, -4);
    u8* commonData = (u8*)Memory::rootHeapPtr->allocate(COMMON_OBJECT_DATA_SIZE, -4);
    TileObjectInfo* tilesetObjects = (TileObjectInfo*)Memory::rootHeapPtr->allocate(OBJECTS_SIZE, -4);
    u8* tilesetData = (u8*)Memory::rootHeapPtr->allocate(OBJECT_DATA_SIZE, -4);
    TileObjectInfo* thirdObjects;
    u8* thirdData;
    if (!Game::isVS()) {
        thirdObjects = (TileObjectInfo*)Memory::rootHeapPtr->allocate(OBJECTS_SIZE, -4);
        thirdData = (u8*)Memory::rootHeapPtr->allocate(OBJECT_DATA_SIZE, -4);
    }

    Stage::loadAreaTiles(areaID, placed);
    FS::loadExtFile(FILE_COMMON_OBJECTS, commonObjects);
    FS::loadExtFile(FILE_COMMON_OBJECT_DATA, commonData);
    if (tileset != 0xFFFF && tilesetObjectFileIDs[tileset] != NO_FILE) {
        FS::loadExtFile(tilesetObjectFileIDs[tileset], tilesetObjects);
        FS::loadExtFile(tilesetObjectDataFileIDs[tileset], tilesetData);
    }
    if (!Game::isVS()) {
        FS::loadExtFile(FILE_THIRD_OBJECTS, thirdObjects);
        FS::loadExtFile(FILE_THIRD_OBJECT_DATA, thirdData);
    }

    TileObject object;
    object.area = Stage::loadedArea;
    for (const PlacedTileObject* entry = placed; entry->id != 0xFFFF; entry++) {
        object.id = entry->id;
        object.startX = entry->x;
        object.startY = entry->y;
        object.width = entry->width;
        object.height = entry->height;
        if (object.id == TILE_OBJECT_NONE)
            continue;

        const TileObjectInfo* info;
        const u8* data;
        if (object.id < TILE_OBJECT_TILESET) {
            info = commonObjects;
            data = commonData;
        } else if (object.id < TILE_OBJECT_THIRD) {
            info = tilesetObjects;
            data = tilesetData;
        } else {
            info = thirdObjects;
            data = thirdData;
        }
        info += object.id & TILE_OBJECT_INDEX_MASK;
        object.dataOffset = info->dataOffset;
        object.data = data + object.dataOffset;
        object.dataWidth = info->width;
        object.dataHeight = info->height;
        if (object.data[0] & SLOPE_PART)
            drawSlope(object);
        else
            drawTileObject(object);
    }

    if (!Game::isVS()) {
        Memory::deallocate(Memory::rootHeapPtr, thirdData);
        Memory::deallocate(Memory::rootHeapPtr, thirdObjects);
    }
    Memory::deallocate(Memory::rootHeapPtr, tilesetData);
    Memory::deallocate(Memory::rootHeapPtr, tilesetObjects);
    Memory::deallocate(Memory::rootHeapPtr, commonData);
    Memory::deallocate(Memory::rootHeapPtr, commonObjects);
    Memory::deallocate(Memory::rootHeapPtr, placed);
}

static inline s32 skipRow(const u8* data, s32 offset)
{
    while (data[offset] != ROW_END)
        offset += TILE_DATA_SIZE;
    return offset + 1;
}

// The rows that repeat are drawn as often as they fit between those above and below them.
void StageLayout::drawTileObject(TileObject& object)
{
    const u8* data = object.data;
    s32 repeatStart = 0;
    while (!(data[repeatStart] & TILE_REPEATS_DOWN) && data[repeatStart] != OBJECT_END)
        repeatStart = skipRow(data, repeatStart);

    s32 row = 0;
    s32 offset = 0;
    if (data[repeatStart] == OBJECT_END) {
        object.x = object.startX;
        object.y = object.startY;
        for (; row < object.height; row++) {
            drawObjectRow(object, offset, object.width);
            offset++;
            if (offset >= repeatStart)
                offset = 0;
        }
        return;
    }

    s32 repeatEnd = skipRow(data, repeatStart);
    while ((data[repeatEnd] & TILE_REPEATS_DOWN) && data[repeatEnd] != OBJECT_END)
        repeatEnd = skipRow(data, repeatEnd);
    s32 end = repeatEnd;
    s32 rowsBelow = 0;
    for (; data[end] != OBJECT_END; end++) {
        if (data[end] == ROW_END)
            rowsBelow++;
    }

    s32 firstBelow = object.height - rowsBelow;
    object.x = object.startX;
    object.y = object.startY;
    for (; row < object.height && offset < repeatStart; row++) {
        drawObjectRow(object, offset, object.width);
        offset++;
    }
    offset = repeatStart;
    for (; row < object.height && row < firstBelow; row++) {
        drawObjectRow(object, offset, object.width);
        offset++;
        if (offset >= repeatEnd)
            offset = repeatStart;
    }
    offset = repeatEnd;
    for (; row < object.height && offset < end; row++) {
        drawObjectRow(object, offset, object.width);
        offset++;
    }
}

static inline s32 getSlopePart(u8 mark)
{
    if (mark == SLOPE_BEHIND)
        return SlopePart::BEHIND;
    if (mark == SLOPE_AHEAD)
        return SlopePart::AHEAD;
    return SlopePart::STEP;
}

void StageLayout::drawSlope(TileObject& object)
{
    SlopePart parts[TileObject::PART_COUNT];
    for (s32 i = 0; i < TileObject::PART_COUNT; i++) {
        parts[i].rows = NULL;
        parts[i].width = 0;
        parts[i].rowCount = 0;
    }

    s32 part = 0;
    s32 width = 0;
    for (s32 i = 0; object.data[i] != OBJECT_END;) {
        if (object.data[i] == ROW_END) {
            parts[part].width = width;
            parts[part].rowCount++;
            width = 0;
            i++;
        } else if (object.data[i] & SLOPE_PART) {
            part = getSlopePart(object.data[i]);
            parts[part].width = 0;
            parts[part].rowCount = 0;
            width = 0;
            i++;
        } else {
            width++;
            i += TILE_DATA_SIZE;
        }
    }
    for (s32 i = 0; i < TileObject::PART_COUNT; i++) {
        if (parts[i].rowCount > 0)
            parts[i].rows = object.slopeRows[i];
    }

    part = 0;
    s32 row = 0;
    for (s32 i = 0; object.data[i] != OBJECT_END;) {
        if (object.data[i] == ROW_END) {
            i++;
            row++;
            if (row < parts[part].rowCount)
                parts[part].rows[row] = i;
        } else if (object.data[i] & SLOPE_PART) {
            part = getSlopePart(object.data[i]);
            i++;
            row = 0;
            parts[part].rows[0] = i;
        } else {
            i += TILE_DATA_SIZE;
        }
    }

    const SlopePart& step = parts[SlopePart::STEP];
    s32 x;
    s32 y;
    switch (object.data[0]) {
    case SLOPE_UP_RIGHT:
        x = 0;
        for (y = object.height - 1; y >= 0; y -= step.rowCount) {
            drawSlopeStep(object, x, y, parts);
            x += step.width;
        }
        break;
    case SLOPE_UP_LEFT:
        x = object.width - step.width;
        for (y = object.height - 1; y >= 0; y -= step.rowCount) {
            drawSlopeStep(object, x, y, parts);
            x -= step.width;
        }
        break;
    case SLOPE_DOWN_RIGHT:
        x = 0;
        for (y = 0; y < object.height; y += step.rowCount) {
            drawSlopeStep(object, x, y, parts);
            x += step.width;
        }
        break;
    case SLOPE_DOWN_LEFT:
        x = object.width - step.width;
        for (y = 0; y < object.height; y += step.rowCount) {
            drawSlopeStep(object, x, y, parts);
            x -= step.width;
        }
        break;
    }
}

static inline void drawObjectTile(StageLayout& layout, TileObject& object, s32 offset)
{
    layout.readObjectTile(object, offset + 1);
    layout.findObjectChunk(object);
    if (object.chunk != TileObject::NO_CHUNK)
        layout.putTile(object);
}

// What fills the object at one side of a step. The part's rows repeat, beginning where the slope does.
static inline void drawSlopeSide(StageLayout& layout, TileObject& object, const SlopePart& part, bool upward,
    s32 y, s32 rowCount, u16 x, s32 width)
{
    s32 partRow = upward ? part.rowCount - 1 : 0;
    for (s32 row = 0; row < rowCount; row++) {
        if (upward ? y - row < 0 : y + row >= object.height)
            break;
        object.x = x;
        object.y = object.startY + (upward ? y - row : y + row);
        s32 offset = part.rows[partRow];
        layout.drawObjectRow(object, offset, width);
        if (upward) {
            if (partRow == 0)
                partRow = part.rowCount;
            partRow--;
        } else {
            partRow++;
            if (partRow == part.rowCount)
                partRow = 0;
        }
    }
}

// x and y are the step's corner where the slope comes from.
void StageLayout::drawSlopeStep(TileObject& object, s32 x, s32 y, const SlopePart* parts)
{
    const SlopePart& step = parts[SlopePart::STEP];
    const SlopePart& behind = parts[SlopePart::BEHIND];
    const SlopePart& ahead = parts[SlopePart::AHEAD];
    u8 kind = object.data[0];
    switch (kind) {
    case SLOPE_UP_RIGHT:
        for (s32 row = 0; row < step.rowCount && y - row >= 0; row++) {
            object.y = object.startY + y - row;
            s32 offset = step.rows[step.rowCount - row - 1];
            for (s32 column = 0; column < step.width && x + column < object.width; column++) {
                object.x = object.startX + x + column;
                drawObjectTile(*this, object, offset);
                offset += TILE_DATA_SIZE;
            }
        }
        break;
    case SLOPE_UP_LEFT:
        for (s32 row = 0; row < step.rowCount && y - row >= 0; row++) {
            object.x = object.startX + x + step.width - 1;
            object.y = object.startY + y - row;
            s32 offset = step.rows[step.rowCount - row - 1] + (step.width - 1) * TILE_DATA_SIZE;
            for (s32 column = step.width - 1; column >= 0 && x + column >= 0; column--) {
                drawObjectTile(*this, object, offset);
                object.x--;
                offset -= TILE_DATA_SIZE;
            }
        }
        break;
    case SLOPE_DOWN_RIGHT:
        for (s32 row = 0; row < step.rowCount && y + row < object.height; row++) {
            object.x = object.startX + x;
            object.y = object.startY + y + row;
            s32 offset = step.rows[row];
            for (s32 column = 0; column < step.width && x + column < object.width; column++) {
                drawObjectTile(*this, object, offset);
                object.x++;
                offset += TILE_DATA_SIZE;
            }
        }
        break;
    case SLOPE_DOWN_LEFT:
        for (s32 row = 0; row < step.rowCount && y + row < object.height; row++) {
            object.x = object.startX + x + step.width - 1;
            object.y = object.startY + y + row;
            s32 offset = step.rows[row] + (step.width - 1) * TILE_DATA_SIZE;
            for (s32 column = step.width - 1; column >= 0 && x + column >= 0; column--) {
                drawObjectTile(*this, object, offset);
                object.x--;
                offset -= TILE_DATA_SIZE;
            }
        }
        break;
    default:
        return;
    }

    bool upward = kind == SLOPE_UP_RIGHT || kind == SLOPE_UP_LEFT;
    s32 right = x + step.width;
    s32 leftWidth = x > object.width ? object.width : x;
    if (kind == SLOPE_UP_RIGHT || kind == SLOPE_DOWN_RIGHT) {
        if (right < object.width && ahead.rows != NULL)
            drawSlopeSide(*this, object, ahead, upward, y, step.rowCount, object.startX + right, object.width - right);
        if (x > 0 && behind.rows != NULL)
            drawSlopeSide(*this, object, behind, upward, y, step.rowCount, object.startX, leftWidth);
    } else {
        if (x > 0 && ahead.rows != NULL)
            drawSlopeSide(*this, object, ahead, upward, y, step.rowCount, object.startX, -leftWidth);
        if (right < object.width && behind.rows != NULL) {
            if (right < 0)
                right = 0;
            drawSlopeSide(*this, object, behind, upward, y, step.rowCount, object.startX + right, object.width - right);
        }
    }
}

// Draws the row at the offset, which goes on to the row's end. The tiles that repeat are drawn as often as they fit between
// those before and after them.
void StageLayout::drawObjectRow(TileObject& object, s32& offset, s32 width)
{
    const u8* data = object.data;
    s32 start = offset;
    s32 repeatStart = start;
    while (!(data[repeatStart] & TILE_REPEATS_ACROSS) && data[repeatStart] != ROW_END)
        repeatStart += TILE_DATA_SIZE;
    s32 repeatEnd = repeatStart;
    while ((data[repeatEnd] & TILE_REPEATS_ACROSS) && data[repeatEnd] != ROW_END)
        repeatEnd += TILE_DATA_SIZE;
    s32 end = repeatEnd;
    while (data[end] != ROW_END)
        end++;

    u16 startX = object.x;
    s32 count = 0;
    if (repeatStart != repeatEnd || repeatStart != end) {
        if (width < 0)
            width = -width;
        s32 firstAfter = width - (end - repeatEnd) / TILE_DATA_SIZE;
        s32 tile = start;
        for (s32 i = start; count < width && i < repeatStart; i += TILE_DATA_SIZE) {
            drawObjectTile(*this, object, tile);
            tile += TILE_DATA_SIZE;
            object.x++;
            count++;
            if (tile >= repeatStart)
                tile = start;
        }
        tile = repeatStart;
        while (count < width && count < firstAfter) {
            drawObjectTile(*this, object, tile);
            tile += TILE_DATA_SIZE;
            object.x++;
            count++;
            if (tile >= repeatEnd)
                tile = repeatStart;
        }
        tile = repeatEnd;
        while (count < width) {
            drawObjectTile(*this, object, tile);
            tile += TILE_DATA_SIZE;
            object.x++;
            count++;
            if (tile >= end)
                tile = repeatEnd;
        }
        object.x = startX;
        object.y++;
    } else if (width < 0) {
        width = -width;
        object.x = startX + (width - 1);
        s32 first = end - TILE_DATA_SIZE;
        while (count < width && data[first] == TILE_AT_END) {
            drawObjectTile(*this, object, first);
            first -= TILE_DATA_SIZE;
            object.x--;
            if (first < start)
                break;
            count++;
        }
        if (first >= start) {
            s32 last = first;
            while (last >= start && data[last] != TILE_AT_END)
                last -= TILE_DATA_SIZE;
            s32 tile = first;
            if (last >= start) {
                s32 lastCount = width - (last / TILE_DATA_SIZE + 1);
                while (count < lastCount) {
                    drawObjectTile(*this, object, tile);
                    tile -= TILE_DATA_SIZE;
                    object.x--;
                    count++;
                    if (tile <= last)
                        tile = first;
                }
                while (count < width) {
                    drawObjectTile(*this, object, last);
                    count++;
                    object.x--;
                    last -= TILE_DATA_SIZE;
                }
            } else {
                while (count < width) {
                    drawObjectTile(*this, object, tile);
                    tile -= TILE_DATA_SIZE;
                    object.x--;
                    count++;
                    if (tile < start)
                        tile = first;
                }
            }
        }
        object.x = startX;
        object.y++;
    } else {
        s32 first = start;
        while (count < width && data[first] == TILE_AT_END) {
            drawObjectTile(*this, object, first);
            first += TILE_DATA_SIZE;
            object.x++;
            if (first >= end)
                break;
            count++;
        }
        if (first < end) {
            s32 last = first;
            while (last < end && data[last] != TILE_AT_END)
                last += TILE_DATA_SIZE;
            s32 tile = first;
            if (data[last] == TILE_AT_END) {
                s32 lastCount = width - (end - last) / TILE_DATA_SIZE;
                while (count < lastCount) {
                    drawObjectTile(*this, object, tile);
                    tile += TILE_DATA_SIZE;
                    object.x++;
                    count++;
                    if (tile >= last)
                        tile = first;
                }
                while (count < width) {
                    drawObjectTile(*this, object, last);
                    count++;
                    object.x++;
                    last += TILE_DATA_SIZE;
                }
            } else {
                while (count < width) {
                    drawObjectTile(*this, object, tile);
                    tile += TILE_DATA_SIZE;
                    object.x++;
                    count++;
                    if (tile >= end)
                        tile = first;
                }
            }
            object.x = startX;              // not when all of the row's tiles stay at the ends
            object.y++;
        }
    }
    offset = end;
}

void StageLayout::putTile(TileObject& object)
{
    if (object.tile >= SCROLL_MARK_FIRST && object.tile <= SCROLL_MARK_LAST)
        return;
    if (tileset != 0xFFFF && isSet(tileRandomizers[tileset]))
        (this->*tileRandomizers[tileset])(object);
    if (!Game::isVS()) {
        u16 lastingTile = findLastingTile(object.tile);
        if (lastingTile != 0)
            clearTakenTile(object, lastingTile);
    }
    chunks[object.chunk][object.place] = object.tile;
}

void StageLayout::readObjectTile(TileObject& object, s32 offset)
{
    object.tile = object.data[offset];
    object.tile |= object.data[offset + 1] << 8;
}

void StageLayout::clearTakenTile(TileObject& object, s32 lastingTile)
{
    u16 row = clearedTiles[object.area][(u16)(((object.y & 0xF0) >> 4 << 9) + (object.y & 0xF) + (object.x & 0x1F0))];
    if (row & clearedTileBits[object.x & 0xF])
        object.tile = replacements[lastingTileReplacements[lastingTile]];
}

static inline bool isBetween(u16 tile, u16 first, u16 last)
{
    return tile >= first && tile <= last;
}

static inline u32 getRandomBits(u32 mask)
{
    return Net::getRandom() << 8 >> 16 & mask;
}

void StageLayout::randomizeUpperFour(TileObject& object)
{
    u32 random = getRandomBits(3);
    if (isBetween(object.tile, 0x160, 0x163))
        object.tile = groundTilesA[random] + 0x60;
}

void StageLayout::randomizeFour(TileObject& object)
{
    u32 random = getRandomBits(3);
    if (isBetween(object.tile, 0x100, 0x103))
        object.tile = groundTilesA[random];
}

void StageLayout::randomizeThree(TileObject& object)
{
    u32 random = getRandomBits(3);
    if (isBetween(object.tile, 0x100, 0x102))
        object.tile = groundTilesOfThree[random];
}

void StageLayout::randomizeSixA(TileObject& object)
{
    u32 random = getRandomBits(7);
    if (isBetween(object.tile, 0x100, 0x105))
        object.tile = groundTilesA[random];
}

void StageLayout::randomizeSixB(TileObject& object)
{
    u32 random = getRandomBits(7);
    if (isBetween(object.tile, 0x100, 0x105))
        object.tile = groundTilesC[random];
}

void StageLayout::randomizeTwoRows(TileObject& object)
{
    u32 random = getRandomBits(7);
    if (isBetween(object.tile, 0x100, 0x105))
        object.tile = groundTilesB[random];
    else if (isBetween(object.tile, 0x130, 0x135))
        object.tile = groundTilesB[random] + 0x30;
}

void StageLayout::randomizeSixC(TileObject& object)
{
    u32 random = getRandomBits(7);
    if (isBetween(object.tile, 0x100, 0x105))
        object.tile = groundTilesA[random];
}

void StageLayout::findObjectChunk(TileObject& object)
{
    if (object.x >= CHUNK_COLUMNS * CHUNK_TILES_ACROSS || object.y >= CHUNK_ROWS * CHUNK_TILES_ACROSS) {
        object.chunk = TileObject::NO_CHUNK;
        return;
    }

    u32 entry = (object.x >> 4) + (object.y >> 4) * CHUNK_COLUMNS;
    if (chunkMap[entry] == 0) {
        u16 id = chunkCount;
        chunkMap[entry] = id;
        if (scrollChunkMap[entry] == 0)
            scrollChunkMap[entry] = id;
        if (chunks[id] == NULL) {
            u16* chunk = new u16[CHUNK_TILES];
            MIi_CpuClear16(replacements[14], chunk, CHUNK_SIZE);
            chunks[id] = chunk;
        }
        chunkCount = id + 1;
    }
    if (object.tile >= SCROLL_MARK_FIRST && object.tile <= SCROLL_MARK_LAST)
        scrollChunkMap[entry] = scrollChunkMarks[object.tile - SCROLL_MARK_FIRST];

    object.chunk = chunkMap[entry];
    object.place = object.x & 0xF;
    object.place |= (object.y & 0xF) << 4;
}
