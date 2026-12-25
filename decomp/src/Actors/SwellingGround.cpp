// ov097
#include "Actors/SwellingGround.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

enum { FILE_TEXTURE = 0x551 };

#define SURFACE_HEIGHT FX32(16)
#define END_WIDTH FX32(2)
#define PICTURE_SCALE FX32(256)         // vertices are in units of 256 pixels

const SwellingGround::Point SwellingGround::targetPointsUp[POINT_COUNT] = {
    { 0, 0, 0 },
    { FX32(32), 0, FX32(16) },
    { FX32(64), 0, FX32(48) },
    { FX32(80), 0, FX32(80) },
    { FX32(88), 0, FX32(88) },
    { FX32(104), 0, FX32(96) },
    { FX32(168), 0, FX32(96) },
    { FX32(184), 0, FX32(88) },
    { FX32(192), 0, FX32(80) },
    { FX32(208), 0, FX32(48) },
    { FX32(240), 0, FX32(16) },
    { FX32(272), 0, 0 }
};
const SwellingGround::Point SwellingGround::targetPointsDown[POINT_COUNT] = {
    { 0, 0, 0 },
    { FX32(32), 0, FX32(-16) },
    { FX32(64), 0, FX32(-48) },
    { FX32(80), 0, FX32(-80) },
    { FX32(88), 0, FX32(-88) },
    { FX32(96), 0, FX32(-96) },
    { FX32(176), 0, FX32(-96) },
    { FX32(184), 0, FX32(-88) },
    { FX32(192), 0, FX32(-80) },
    { FX32(208), 0, FX32(-48) },
    { FX32(240), 0, FX32(-16) },
    { FX32(272), 0, 0 }
};
const fx32 SwellingGround::bottoms[DIRECTION_COUNT] = { FX32(-128), FX32(-256) };
const SwellingGround::Point* const SwellingGround::targetPoints[DIRECTION_COUNT] = { targetPointsUp, targetPointsDown };

const SwellingGround::StateFunction SwellingGround::initStates[STATE_COUNT] = {
    &SwellingGround::initIdleState, &SwellingGround::initSwellState,
    &SwellingGround::initSwollenIdleState, &SwellingGround::initUnswellState
};
const SwellingGround::StateFunction SwellingGround::states[STATE_COUNT] = {
    &SwellingGround::idleState, &SwellingGround::swellState,
    &SwellingGround::swollenIdleState, &SwellingGround::unswellState
};

const ActorProfile SwellingGround::profile = { construct, 0xE7, 0xC2, loadResources };

u32 SwellingGround::texCoords[VERTEX_COUNT];
QuadStrip::Vertex SwellingGround::vertices[VERTEX_COUNT];

inline bool SwellingGround::isEventOn() const
{
    return (Stage::events & eventMask) != 0;
}

inline void SwellingGround::updatePoints(fx32 amount)
{
    for (s32 i = 0; i < POINT_COUNT; i++)
        pointPositions[i].y = FX_Mul(swollenPointOffsets[i].y - swollenPointOffsets[i].x, amount);
    for (s32 i = 0; i < SEGMENT_COUNT; i++) {
        segments[i].setPoints(pointPositions[i].x, pointPositions[i].y,
                              pointPositions[i + 1].x, pointPositions[i + 1].y);
    }
}

inline void SwellingGround::setEdge(u32 edge, fx32 x, fx32 top, fx32 low, fx32 textureHeight)
{
    u32* texCoord = &texCoords[edge * 2];
    texCoord[0] = (u16)(x >> 8);
    texCoord[1] = (u16)(x >> 8) | (u32)(u16)(textureHeight >> 8) << 16;
    QuadStrip::Vertex* vertex = &vertices[edge * 2];
    vertex[0].x = x >> 8;
    vertex[0].y = top >> 8;
    vertex[1].x = x >> 8;
    vertex[1].y = low >> 8;
}

inline void SwellingGround::setSurfaceEdge(u32 edge, fx32 x, fx32 y)
{
    setEdge(edge, x, y, y - SURFACE_HEIGHT, SURFACE_HEIGHT);
}

inline void SwellingGround::setSandEdge(u32 edge, fx32 x, fx32 y)
{
    setEdge(edge, x, y - SURFACE_HEIGHT, bottom, -(bottom + SURFACE_HEIGHT));
}

SwellingGround::~SwellingGround()
{
}

bool SwellingGround::loadResources()
{
    FS::Cache::loadFile(FILE_TEXTURE, false);
    return true;
}

void SwellingGround::updateState()
{
    if (enteringState) {
        (this->*initStates[currentState])();
        enteringState = false;
    }
    (this->*updateFunction)();
}

void SwellingGround::setState(State state)
{
    currentState = state;
    updateFunction = states[state];
    enteringState = true;
}

void SwellingGround::unswellState()
{
    if (isEventOn()) {
        setState(STATE_SWELL);
        return;
    }
    fx32 amount = swellFunction.processExponentialSmooth(0, smooth ? 0x80 : 0x100, 0x100, 0x10);
    if (swellFunction.stopped)
        setState(STATE_IDLE);
    updatePoints(amount);
}

void SwellingGround::initUnswellState()
{
}

void SwellingGround::swollenIdleState()
{
    if (!isEventOn())
        setState(STATE_UNSWELL);
}

void SwellingGround::initSwollenIdleState()
{
}

void SwellingGround::swellState()
{
    fx32 amount;
    if (smooth)
        amount = swellFunction.processExponentialSmooth(FX32(1), 0x80, 0x100, 0x10);
    else
        amount = swellFunction.processSpring(FX32(1), false);
    if (swellFunction.stopped)
        setState(STATE_SWOLLEN_IDLE);
    updatePoints(amount);
}

void SwellingGround::initSwellState()
{
}

void SwellingGround::idleState()
{
    if (isEventOn())
        setState(STATE_SWELL);
}

void SwellingGround::initIdleState()
{
}

bool SwellingGround::updateMain()
{
    updateState();
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        segments[i].follow();
    destroyInactive(0);
    return true;
}

s32 SwellingGround::onRender()
{
    Vec3 place(position);
    if (Stage::cameraZoom[Game::localPlayerID] != FX32(1))
        place.y -= FX32(1);
    const Vec2& first = pointPositions[0];
    const Vec2& last = pointPositions[POINT_COUNT - 1];

    setSurfaceEdge(0, first.x - END_WIDTH, first.y);
    for (s32 i = 0; i < POINT_COUNT; i++)
        setSurfaceEdge(i + 1, pointPositions[i].x, pointPositions[i].y);
    setSurfaceEdge(EDGE_COUNT - 1, last.x + END_WIDTH, last.y);
    QuadStrip::vertices = vertices;
    QuadStrip::texCoords = texCoords;
    QuadStrip::scale.x = scale.x;
    QuadStrip::scale.y = scale.y;
    QuadStrip::scale.z = scale.z;
    QuadStrip::vertexCount = VERTEX_COUNT;
    QuadStrip::texImageParam = textureParams[1];
    QuadStrip::texPlttBase = paletteParams;
    QuadStrip::draw(place);

    setSandEdge(0, first.x - END_WIDTH, first.y);
    for (s32 i = 0; i < POINT_COUNT; i++)
        setSandEdge(i + 1, pointPositions[i].x, pointPositions[i].y);
    setSandEdge(EDGE_COUNT - 1, last.x + END_WIDTH, last.y);
    QuadStrip::texImageParam = textureParams[0];
    QuadStrip::draw();
    return true;
}

void SwellingGround::onCleanupResources()
{
}

s32 SwellingGround::onDestroy()
{
    return true;
}

bool SwellingGround::onPrepareResources()
{
    return texture.load(FS::Cache::getFile(FILE_TEXTURE));
}

s32 SwellingGround::onCreate()
{
    u32 settings = this->settings;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    for (u32 i = 0; i < 2; i++) {
        if (!texture.getTextureParams(textureParams[i], i))
            return 0;
        textureParams[i] |= GX_TEXREPEAT_S | GX_TEXREPEAT_T;
    }
    textureParams[1] &= ~GX_TEXREPEAT_T;
    if (!texture.getPaletteParams(paletteParams, 0))
        return 0;
    position.z = 0;
    smooth = settings >> SETTING_SMOOTH_SHIFT & 1;
    scale.x = PICTURE_SCALE;
    scale.y = PICTURE_SCALE;
    scale.z = PICTURE_SCALE;
    setState(STATE_IDLE);
    swellFunction.create(0x400, 0x180, 0, 0x7FFFFFFF);
    u8 direction = settings >> SETTING_DOWN_SHIFT & SETTING_DOWN_MASK & 1;
    const Point* points = targetPoints[direction];
    bottom = bottoms[direction];
    for (u32 i = 0; i < POINT_COUNT; i++) {
        pointPositions[i].x = points[i].offsetX - FX32(128);
        pointPositions[i].y = points[i].offsetY;
        swollenPointOffsets[i].x = points[i].offsetY;
        swollenPointOffsets[i].y = points[i].swollenOffsetY;
    }
    for (u32 i = 0; i < SEGMENT_COUNT; i++) {
        segments[i].init(this, pointPositions[i].x, pointPositions[i].y, pointPositions[i + 1].x, pointPositions[i + 1].y);
        // 0x20 isn't used by Platform or PlatformMgr.
        segments[i].flags |= Platform::CATCH_FROM_BELOW | Platform::CATCH_FALLEN_THROUGH | 0x20;
        segments[i].carryMode = Platform::CARRY_BY_STEP;
        segments[i].modifier = TILE_MODIFIER_SAND;
        segments[i].link();
    }
    collisionType = COLLISION_UNK1;
    return true;
}

Object* SwellingGround::construct()
{
    return new SwellingGround;
}
