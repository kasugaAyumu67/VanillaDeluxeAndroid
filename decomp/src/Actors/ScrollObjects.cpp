// ov010
#include "Actors/ScrollObjects.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageView.hpp"

enum {
    OBJECT_CONDITIONAL_ROOM = 0x10E,
    OBJECT_ROOM_LEFT = 0x110,
    OBJECT_ROOM_RIGHT = 0x111,
    OBJECT_OPEN_ROOM_LEFT = 0x112,
    OBJECT_OPEN_ROOM_RIGHT = 0x113,
    OBJECT_CONDITIONAL_OPEN_ROOM_LEFT = 0x11B,
    OBJECT_CONDITIONAL_OPEN_ROOM_RIGHT = 0x11C
};

enum { SCREEN_HEIGHT = 192, TILE_PIXELS = 16 };
enum { ROOM_FLAG_800 = 0x800 };         // never read
enum {
    ROOM_FLAGS = ScrollRoom::STOPS_AT_TOP | ScrollRoom::STOPS_AT_BOTTOM | ScrollRoom::CLOSED_ABOVE | ScrollRoom::CLOSED_BELOW
};

const ActorProfile ScrollRoomObject::conditionalProfile = { ScrollRoomObject::constructConditional, 0x10E, 0x116, NULL };
const ActorProfile ScrollRoomObject::profile = { ScrollRoomObject::construct, 0x10F, 0x117, NULL };
const ActorProfile ScrollRoomEnd::rightProfile = { ScrollRoomEnd::constructRight, 0x111, 0x119, NULL };
const ActorProfile ScrollRoomEnd::leftProfile = { ScrollRoomEnd::constructLeft, 0x110, 0x118, NULL };
const ActorProfile OpenScrollRoomEnd::conditionalRightProfile = {
    OpenScrollRoomEnd::constructConditionalRight, 0x11C, 0x120, NULL
};
const ActorProfile OpenScrollRoomEnd::conditionalLeftProfile = {
    OpenScrollRoomEnd::constructConditionalLeft, 0x11B, 0x11F, NULL
};
const ActorProfile OpenScrollRoomEnd::rightProfile = { OpenScrollRoomEnd::constructRight, 0x113, 0x11B, NULL };
const ActorProfile OpenScrollRoomEnd::leftProfile = { OpenScrollRoomEnd::constructLeft, 0x112, 0x11A, NULL };
const ActorProfile CameraSlopeObject::profile = { CameraSlopeObject::construct, 0x11A, 0x11E, NULL };
const ActorProfile AutoScrollStart::profile = { AutoScrollStart::construct, 0x114, 0x11C, NULL };
const ActorProfile ScrollLimit::profile = { ScrollLimit::construct, 0x115, 0x11D, NULL };

static inline void setOuterEdges(ScrollRoom& room, const StageView& view)
{
    room.outerTop = view.rect.y;
    room.outerBottom = view.rect.y + view.rect.height;
    room.outerLeft = view.rect.x;
    room.outerRight = view.rect.x + view.rect.width;
}

// The object that is just being made doesn't have to be made again.
static inline void dontSpawnAgain()
{
    if (Stage::spawningFlags != NULL)
        *Stage::spawningFlags |= 1;
}

s32 ScrollRoomObject::onCreate()
{
    ScrollRoom room;
    u32 bits = settings;
    setOuterEdges(room, *StageView::get(viewID, NULL));
    room.left = position.x >> 12;
    room.right = room.left;
    room.right += (bits >> SETTING_WIDTH_SHIFT & 0xF) * TILE_PIXELS;
    room.insideBottom = -position.y >> 12;
    s16 height = bits & SETTING_HEIGHT;
    if (bits & SETTING_ABOVE)
        height = -height;
    room.flags = ROOM_FLAGS;
    room.bottom = room.insideBottom + height;
    room.top = room.bottom - SCREEN_HEIGHT;
    room.flags |= ROOM_FLAG_800;
    room.insideTop = room.insideBottom - (bits >> SETTING_INSIDE_HEIGHT_SHIFT & 0xF) * TILE_PIXELS;
    if (id == OBJECT_CONDITIONAL_ROOM)
        room.flags |= ScrollRoom::IS_CONDITIONAL;
    Stage::stageLayout->placeScrollRoom(room, viewID, StageLayout::ROOM_WHOLE, 0);
    dontSpawnAgain();
    return 0;
}

Object* ScrollRoomObject::constructConditional()
{
    return new ScrollRoomObject;
}

Object* ScrollRoomObject::construct()
{
    return new ScrollRoomObject;
}

s32 ScrollRoomEnd::onCreate()
{
    ScrollRoom room;
    u32 bits = settings;
    const StageView& view = *StageView::get(viewID, NULL);
    u8 height = bits & SETTING_HEIGHT;
    setOuterEdges(room, view);
    room.insideTop = view.rect.y;
    if (bits & SETTING_ABOVE) {
        room.top = -position.y >> 12;
        room.top -= height;
        room.insideBottom = room.top + SCREEN_HEIGHT;
        room.bottom = room.insideBottom;
        if (height == 0)
            room.top -= TILE_PIXELS;
        room.top -= TILE_PIXELS;
    } else {
        room.insideBottom = -position.y >> 12;
        room.bottom = room.insideBottom;
        room.bottom += height;
        room.top = room.bottom - SCREEN_HEIGHT;
        if (height == 0)
            room.top -= TILE_PIXELS;
    }
    room.flags = ROOM_FLAGS;
    room.flags |= ROOM_FLAG_800;
    if (id == OBJECT_ROOM_LEFT) {
        room.right = 0;
        room.left = position.x >> 12;
        Stage::stageLayout->placeScrollRoom(room, viewID, StageLayout::ROOM_LEFT_END, bits >> SETTING_KIND_SHIFT & 0xF);
    }
    if (id == OBJECT_ROOM_RIGHT) {
        room.left = 0;
        room.right = position.x >> 12;
        room.right += (bits >> SETTING_KIND_SHIFT & 0xF) * TILE_PIXELS;
        Stage::stageLayout->placeScrollRoom(room, viewID, StageLayout::ROOM_RIGHT_END, bits >> SETTING_KIND_SHIFT & 0xF);
    }
    dontSpawnAgain();
    return 0;
}

Object* ScrollRoomEnd::constructRight()
{
    return new ScrollRoomEnd;
}

Object* ScrollRoomEnd::constructLeft()
{
    return new ScrollRoomEnd;
}

s32 OpenScrollRoomEnd::onCreate()
{
    ScrollRoom room;
    u32 bits = settings;
    const StageView& view = *StageView::get(viewID, NULL);
    u8 height = bits & SETTING_HEIGHT;
    setOuterEdges(room, view);
    room.insideBottom = -position.y >> 12;
    if (bits & SETTING_DOWNWARD) {
        room.insideTop = room.insideBottom;
        room.insideTop -= TILE_PIXELS;
        room.top = room.insideTop;
        room.top -= height;
        room.insideBottom = view.rect.y + view.rect.height;
        room.flags = ScrollRoom::STOPS_AT_TOP;
        room.bottom = room.insideBottom;
        if (height == 0)
            room.top -= TILE_PIXELS;
        if ((room.top & 0xF) == 0 && height != 0)
            room.top -= TILE_PIXELS;
        if ((bits & SETTING_NOT_CLOSED) == 0)
            room.flags |= ScrollRoom::CLOSED_ABOVE;
    } else {
        room.insideTop = view.rect.y;
        room.top = room.insideTop;
        room.bottom = room.insideBottom;
        room.bottom += height;
        room.flags = ScrollRoom::STOPS_AT_BOTTOM;
        if ((bits & SETTING_NOT_CLOSED) == 0)
            room.flags |= ScrollRoom::CLOSED_BELOW;
    }
    if (id == OBJECT_OPEN_ROOM_LEFT || id == OBJECT_CONDITIONAL_OPEN_ROOM_LEFT) {
        if (id == OBJECT_CONDITIONAL_OPEN_ROOM_LEFT)
            room.flags |= ScrollRoom::IS_CONDITIONAL;
        room.right = 0;
        room.left = position.x >> 12;
        Stage::stageLayout->placeScrollRoom(room, viewID, StageLayout::ROOM_LEFT_END, bits >> SETTING_KIND_SHIFT & 0xF);
    }
    if (id == OBJECT_OPEN_ROOM_RIGHT || id == OBJECT_CONDITIONAL_OPEN_ROOM_RIGHT) {
        if (id == OBJECT_CONDITIONAL_OPEN_ROOM_RIGHT)
            room.flags |= ScrollRoom::IS_CONDITIONAL;
        room.left = 0;
        room.right = position.x >> 12;
        Stage::stageLayout->placeScrollRoom(room, viewID, StageLayout::ROOM_RIGHT_END, bits >> SETTING_KIND_SHIFT & 0xF);
    }
    dontSpawnAgain();
    return 0;
}

Object* OpenScrollRoomEnd::constructConditionalRight()
{
    return new OpenScrollRoomEnd;
}

Object* OpenScrollRoomEnd::constructConditionalLeft()
{
    return new OpenScrollRoomEnd;
}

Object* OpenScrollRoomEnd::constructRight()
{
    return new OpenScrollRoomEnd;
}

Object* OpenScrollRoomEnd::constructLeft()
{
    return new OpenScrollRoomEnd;
}

s32 CameraSlopeObject::onCreate()
{
    CameraSlope slope;
    u32 bits = settings;
    slope.height = (s8)(bits & SETTING_RISE) << 12;
    slope.left = position.x >> 12;
    slope.right = slope.left + (u8)(bits >> SETTING_WIDTH_SHIFT);
    slope.top = -position.y >> 12;
    slope.bottom = slope.top + (u8)(bits >> SETTING_HEIGHT_SHIFT);
    slope.slope = FX_Div(slope.height, (slope.right - slope.left) << 12);
    Stage::stageLayout->addCameraSlope(slope, viewID);
    dontSpawnAgain();
    return 0;
}

Object* CameraSlopeObject::construct()
{
    return new CameraSlopeObject;
}

s32 AutoScrollStart::onUpdate()
{
    return 1;
}

s32 AutoScrollStart::onCreate()
{
    u32 bits = settings;
    if (bits & SETTING_STAYS) {
        if (StageLayout::autoScrollNodes[0] == StageLayout::AUTO_SCROLL_OFF)
            Stage::stageLayout->startAutoScroll(bits, viewID);
        return 1;
    }
    if (Game::checkpointCollected) {
        if ((bits & SETTING_FIRST_NODE) != 0)
            Stage::stageLayout->startAutoScroll(bits, viewID);
    } else if ((bits & SETTING_FIRST_NODE) == 0) {
        Stage::stageLayout->startAutoScroll(bits, viewID);
    }
    dontSpawnAgain();
    return 0;
}

Object* AutoScrollStart::construct()
{
    return new AutoScrollStart;
}

bool ScrollLimit::updateMain()
{
    destroyInactive(INACTIVE_IN_VIEW);
    return true;
}

s32 ScrollLimit::onCreate()
{
    u32 bits = settings;
    u32 playerID = Game::localPlayerID;
    if (bits & SETTING_LOCK) {
        u8 lock = bits & 1;
        if (bits & SETTING_LOCK_X) {
            lock++;
            Stage::scrollLockStartX[playerID] = position.x;
        }
        if (settings & SETTING_LOCK_DOWN) {
            Stage::scrollLockStartY[playerID] = TILE_SIZE - position.y;
            lock = Stage::SCROLL_LOCK_DOWN;
        }
        Stage::scrollLocks[playerID] = lock;
    } else if (bits & SETTING_HEIGHT) {
        ScrollRoom room;
        room.bottom = -(position.y >> 12);
        room.top = room.bottom - (settings & SETTING_HEIGHT);
        s16 viewTop = -Stage::viewEnds[playerID].top >> 12;
        if (viewTop > room.top)
            room.top = viewTop;
        if (settings & SETTING_LEFT) {
            room.left = position.x >> 12;
            room.flags = ScrollRoom::STOPS_AT_LEFT;
        } else {
            room.right = position.x >> 12;
            room.flags = ScrollRoom::STOPS_AT_RIGHT;
            room.right += TILE_PIXELS;
        }
        Stage::stageLayout->addScrollRoom(room);
    } else if (bits & SETTING_LEFT) {
        Stage::stageLayout->addScrollStop(position.x, bits & SETTING_LEFT, viewID, playerID);
    } else {
        Stage::stageLayout->addScrollStop(position.x + TILE_SIZE, bits & SETTING_LEFT, viewID, playerID);
    }
    dontSpawnAgain();
    return 0;
}

Object* ScrollLimit::construct()
{
    return new ScrollLimit;
}
