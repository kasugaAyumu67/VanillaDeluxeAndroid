// ov000
#include "Game/Stage.hpp"
#include "Nitro/Mi.hpp"

#define TILE_PIXELS 16

// A tile of the scroll map that is closed all over.
#define CLOSED_SHAPE SCROLL_SHAPE_LOWER_ROWS

void StageLayout::clearScrollRooms()
{
    for (u8 kind = 0; kind < SCROLL_ROOM_KINDS; kind++) {
        for (u8 viewID = 0; viewID < 16; viewID++) {
            for (u8 i = 0; i < SCROLL_ROOM_COUNT; i++) {
                ScrollRoom& room = scrollRooms[viewID][kind][i];
                room.clear();
                room.outerTop = room.outerBottom = room.outerLeft = room.outerRight = 0;
            }
        }
    }
    for (u8 viewID = 0; viewID < 16; viewID++) {
        ScrollStops& stops = scrollStops[viewID];
        for (u8 i = 0; i < ScrollStops::COUNT; i++) {
            stops.lefts[i][0] = ScrollStops::NO_LEFT;
            stops.lefts[i][1] = ScrollStops::NO_LEFT;
            stops.rights[i][0] = ScrollStops::NO_RIGHT;
            stops.rights[i][1] = ScrollStops::NO_RIGHT;
        }
        stops.leftCounts[0] = stops.leftCounts[1] = 0;
        stops.rightCounts[0] = stops.rightCounts[1] = 0;
    }
}

static inline void copyHeights(ScrollRoom& to, const ScrollRoom& from)
{
    to.top = from.top;
    to.bottom = from.bottom;
    to.insideTop = from.insideTop;
    to.insideBottom = from.insideBottom;
    to.outerTop = from.outerTop;
    to.outerBottom = from.outerBottom;
    to.outerLeft = from.outerLeft;
    to.outerRight = from.outerRight;
    to.flags |= from.flags;
}

// The first one that still lacks an end, at the same height; COUNT when there is none.
static inline u8 findIncomplete(const ScrollRoom* rooms, const ScrollRoom& room, u32 end)
{
    u8 i = 0;
    while (i < StageLayout::SCROLL_ROOM_COUNT
        && ((rooms[i].flags & end) || rooms[i].insideBottom != room.insideBottom))
        i++;
    return i;
}

void StageLayout::placeScrollRoom(const ScrollRoom& room, u8 viewID, s32 part, u8 kind)
{
    ScrollRoom* rooms = scrollRooms[viewID][kind];
    u8 i;
    switch (part) {
    case ROOM_WHOLE:
    case ROOM_WHOLE_3:
        i = insertScrollRoom(room, kind, viewID);
        rooms[i] = room;
        rooms[i].flags |= ScrollRoom::IS_COMPLETE;
        break;
    case ROOM_LEFT_END:
        i = findIncomplete(rooms, room, ScrollRoom::HAS_LEFT);
        if (i >= SCROLL_ROOM_COUNT)
            i = insertScrollRoom(room, kind, viewID);
        rooms[i].left = room.left;
        copyHeights(rooms[i], room);
        rooms[i].flags |= ScrollRoom::HAS_LEFT;
        break;
    case ROOM_RIGHT_END:
        i = findIncomplete(rooms, room, ScrollRoom::HAS_RIGHT);
        if (i >= SCROLL_ROOM_COUNT)
            i = insertScrollRoom(room, kind, viewID);
        rooms[i].right = room.right + TILE_PIXELS;
        copyHeights(rooms[i], room);
        rooms[i].flags |= ScrollRoom::HAS_RIGHT;
        break;
    }
}

u8 StageLayout::insertScrollRoom(const ScrollRoom& room, u8 kind, u8 viewID)
{
    ScrollRoom* rooms = scrollRooms[viewID][kind];
    s16 insideBottom = room.insideBottom;
    u8 index = 0;
    while (index < SCROLL_ROOM_COUNT && rooms[index].insideBottom < insideBottom)
        index++;
    if (index >= SCROLL_ROOM_COUNT)
        index = 0;
    for (u8 i = SCROLL_ROOM_COUNT - 1; i != index; i--)
        rooms[i] = rooms[i - 1];
    rooms[index].clear();
    return index;
}

fx32 StageLayout::stepToward(fx32 value, fx32 target, fx32 step)
{
    if (target > value) {
        value += step;
        return target < value ? target : value;
    }
    if (target < value) {
        value -= step;
        return target > value ? target : value;
    }
    return value;
}

u32 StageLayout::getScrollChunkID(s32 x, s32 y)
{
    if (Stage::hasSetting(STAGE_WRAP_AROUND))
        x &= wrapMask;
    return scrollChunkMap[(x >> 8) + (y >> 8) * CHUNK_COLUMNS];
}

static inline u16& getScrollTile(u32 chunk, u32 x, u32 y)
{
    return StageLayout::scrollChunks[chunk][(x >> 4 & 0xF) + (y & 0xF0)];
}

void StageLayout::addScrollRoom(ScrollRoom& room)
{
    if (room.flags & ScrollRoom::STOPS_AT_TOP)
        addRoomTop(room);
    if (room.flags & ScrollRoom::STOPS_AT_BOTTOM)
        addRoomBottom(room);

    u16 tile = SCROLL_TILE_ROOM;
    if (room.flags & ScrollRoom::IS_CONDITIONAL)
        tile |= SCROLL_TILE_CONDITIONAL;
    for (u16 x = room.left; x < (u16)room.right; x += TILE_PIXELS) {
        for (u16 y = room.insideTop; y < (u16)room.insideBottom; y += TILE_PIXELS) {
            u32 chunk = getOwnScrollChunk(x, y);
            if (chunk >= SCROLL_CHUNK_COMMON_COUNT)
                getScrollTile(chunk, x, y) |= tile;
        }
    }

    if (room.flags & ScrollRoom::STOPS_AT_LEFT) {
        room.left--;
        addRoomSide((SCROLL_TILE_LEFT | SCROLL_SHAPE_LEFT_COLUMNS) + (room.left & 0xF), room.top, room.bottom, room.left);
    }
    if (room.flags & ScrollRoom::STOPS_AT_RIGHT)
        addRoomSide((SCROLL_TILE_RIGHT | SCROLL_SHAPE_RIGHT_COLUMNS) + (room.right & 0xF), room.top, room.bottom,
            room.right);
}

void StageLayout::addRoomBottom(const ScrollRoom& room)
{
    s16 y = room.bottom;
    u16 tile = (SCROLL_TILE_BOTTOM | SCROLL_SHAPE_LOWER_ROWS) + (y & 0xF);
    if (room.flags & ScrollRoom::IS_CONDITIONAL)
        tile |= SCROLL_TILE_CONDITIONAL;
    for (s16 x = room.left; x < room.right; x += TILE_PIXELS) {
        u32 chunk = getOwnScrollChunk(x, y);
        if (chunk >= SCROLL_CHUNK_COMMON_COUNT)
            getScrollTile(chunk, x, y) |= tile;
    }

    if (room.flags & ScrollRoom::CLOSED_BELOW) {
        tile = (tile & ~SCROLL_TILE_SHAPE_MASK) + CLOSED_SHAPE;
        for (y += TILE_PIXELS; y < room.outerBottom; y += TILE_PIXELS) {
            for (s16 x = room.left; x < room.right; x += TILE_PIXELS) {
                u32 chunk = getOwnScrollChunk(x, y);
                if (chunk >= SCROLL_CHUNK_COMMON_COUNT) {
                    getScrollTile(chunk, x, y) |= tile;
                    if (tile & SCROLL_TILE_CONDITIONAL)         // only the first one is
                        tile &= ~SCROLL_TILE_CONDITIONAL;
                }
            }
        }
    }
}

void StageLayout::addRoomTop(const ScrollRoom& room)
{
    s16 y = room.top;
    u16 tile = (SCROLL_TILE_TOP | SCROLL_SHAPE_UPPER_ROWS) + (y & 0xF);
    if ((tile & 0xF) == 0)
        tile = SCROLL_TILE_TOP | CLOSED_SHAPE;
    if (room.flags & ScrollRoom::IS_CONDITIONAL)
        tile |= SCROLL_TILE_CONDITIONAL;
    for (s16 x = room.left; x < room.right; x += TILE_PIXELS) {
        u32 chunk = getOwnScrollChunk(x, y);
        if (chunk >= SCROLL_CHUNK_COMMON_COUNT)
            getScrollTile(chunk, x, y) |= tile;
    }

    if (room.flags & ScrollRoom::CLOSED_ABOVE) {
        tile = (tile & ~SCROLL_TILE_SHAPE_MASK) + CLOSED_SHAPE;
        for (y -= TILE_PIXELS; y >= room.outerTop; y -= TILE_PIXELS) {
            for (s16 x = room.left; x < room.right; x += TILE_PIXELS) {
                u32 chunk = getOwnScrollChunk(x, y);
                if (chunk >= SCROLL_CHUNK_COMMON_COUNT)
                    getScrollTile(chunk, x, y) |= tile;
            }
        }
    }
}

void StageLayout::addRoomSide(u16 tile, u16 top, u16 bottom, u16 x)
{
    for (u16 y = bottom; y >= top; y -= TILE_PIXELS) {
        u32 chunk = getOwnScrollChunk(x, y);
        if (chunk >= SCROLL_CHUNK_COMMON_COUNT) {
            u16& place = getScrollTile(chunk, x, y);
            place &= ~SCROLL_TILE_SHAPE_MASK;
            place |= tile;
        }
    }
}

u8 StageLayout::getOwnScrollChunk(u16 x, u16 y)
{
    u8 chunk = SCROLL_CHUNK_CLOSED;
    if (Stage::hasSetting(STAGE_WRAP_AROUND))
        x &= wrapMask;
    if (x < WIDTH && y < HEIGHT) {
        u8& entry = scrollChunkMap[(x >> 8) + (y >> 8) * CHUNK_COLUMNS];
        chunk = entry;
        if (chunk != SCROLL_CHUNK_CLOSED && chunk < SCROLL_CHUNK_COMMON_COUNT) {
            u16 count = scrollChunkCount;
            chunk = count;
            entry = chunk;
            if (scrollChunks[chunk] == NULL)
                scrollChunks[chunk] = new u16[CHUNK_TILES];
            MIi_CpuClear16(0, scrollChunks[chunk], CHUNK_SIZE);
            scrollChunkCount = count + 1;
        }
    }
    return chunk;
}

// The file has other numbers for the common ones.
void StageLayout::setupScrollChunks()
{
    for (u16 i = 0; i < CHUNK_ROWS * CHUNK_COLUMNS; i++) {
        u8& chunk = scrollChunkMap[i];
        switch (chunk) {
        case 0:
            chunk = SCROLL_CHUNK_CLOSED;
            break;
        case 0xF1:
            chunk = SCROLL_CHUNK_LEFT_UP;
            break;
        case 0xF2:
            chunk = SCROLL_CHUNK_LEFT_DOWN;
            break;
        case 0xF3:
            chunk = SCROLL_CHUNK_RIGHT_UP;
            break;
        case 0xF4:
            chunk = SCROLL_CHUNK_RIGHT_DOWN;
            break;
        default:
            chunk = SCROLL_CHUNK_FREE;
            break;
        }
    }
    scrollChunkCount = SCROLL_CHUNK_COMMON_COUNT;
}

void StageLayout::copyTiles(u16 x, u16 y, u16 fromX, u16 fromY)
{
    if (loadedRight < x)
        loadedRight = x;
    for (u16 column = 0; column < 512; column += TILE_PIXELS) {
        for (u16 row = 0; row < 192; row += TILE_PIXELS) {
            u16& tile = getTile((u16)(x + column), (u16)(y + row));
            tile = getTile((u16)(fromX + column), (u16)(fromY + row));
        }
    }
}
