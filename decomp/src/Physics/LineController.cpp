// ov010
#include "Nitro/Os.hpp"
#include "Physics/LineTurns.hpp"

#define COS_45 FX32(0.7071)
#define COS_27 FX32(0.8912)         // of the slopes 2 to 1; half of it goes to the other side

// The angle for each pixel along a circle.
#define ARC_STEP(radius) ((fx32)(0x10000 / (2 * 3.14159265 * ((radius) / FX32(1)))))

void LineController::start()
{
    if ((position.x & (TILE_SIZE - 1)) == 0) {
        s32 type = CollisionMgr::getTileType(position.x - TILE_SIZE, getLineTileY(position.y));
        if (type == LINE_VERTICAL)
            beginVertical();
        else if (type == LINE_CORNER)
            beginVerticalCorner();
        else
            beginFall();
    } else {
        beginFall();
    }
}

void LineController::setOffset(const Vec2& offset, u32 index)
{
    if (index >= OFFSET_COUNT)
        OS_Terminate();
    offsets[index].x = offset.x;
    offsets[index].y = offset.y;
}

void LineController::setSpeed(fx32 speed)
{
    if (direction)
        speed = -speed;
    this->speed = speed;
}

void LineController::setPosition(const Vec2& position)
{
    this->position.x = position.x;
    this->position.y = position.y;
}

Vec2 LineController::getPosition() const
{
    return position;
}

void LineController::update()
{
    if (stopped)
        return;
    (this->*updateFunction)();
    lastPosition.x = position.x;
    lastPosition.y = position.y;
}

void LineController::create(const Vec2& position, fx32 speed, bool stopOnEnd)
{
    this->stopOnEnd = stopOnEnd;
    clearOffsets();
    velocity.x = 0;
    velocity.y = 0;
    this->position.x = position.x;
    this->position.y = position.y;
    lastPosition.x = position.x;
    lastPosition.y = position.y;
    this->speed = speed;
    direction = false;
    reachedEnd = false;
    beginIdle();
    stopped = false;
}

void LineController::big4thArcState()
{
    update4thArc(BIG_ARC_RADIUS, ARC_STEP(BIG_ARC_RADIUS));
}

void LineController::big3rdArcState()
{
    update3rdArc(BIG_ARC_RADIUS, ARC_STEP(BIG_ARC_RADIUS));
}

void LineController::big2ndArcState()
{
    update2ndArc(BIG_ARC_RADIUS, ARC_STEP(BIG_ARC_RADIUS));
}

void LineController::big1stArcState()
{
    update1stArc(BIG_ARC_RADIUS, ARC_STEP(BIG_ARC_RADIUS));
}

void LineController::medium4thArcState()
{
    update4thArc(MEDIUM_ARC_RADIUS, ARC_STEP(MEDIUM_ARC_RADIUS));
}

void LineController::medium3rdArcState()
{
    update3rdArc(MEDIUM_ARC_RADIUS, ARC_STEP(MEDIUM_ARC_RADIUS));
}

void LineController::medium1stArcState()
{
    update1stArc(MEDIUM_ARC_RADIUS, ARC_STEP(MEDIUM_ARC_RADIUS));
}

void LineController::medium2ndArcState()
{
    update2ndArc(MEDIUM_ARC_RADIUS, ARC_STEP(MEDIUM_ARC_RADIUS));
}

void LineController::smallCircleState()
{
    moveAlongCurve(*this, SMALL_CIRCLE_RADIUS, ARC_STEP(SMALL_CIRCLE_RADIUS));
}

// up: 1 for a slope that goes up to the right, -1 for one that goes down.
static inline void setSteepVelocity(LineController& line, s32 up)
{
    line.velocity.y = line.speed * (up * COS_27) >> 12;
    line.velocity.x = up * (line.velocity.y >> 1);
}

static inline void setFlatVelocity(LineController& line, s32 up)
{
    line.velocity.x = line.speed * COS_27 >> 12;
    line.velocity.y = up * (line.velocity.x >> 1);
}

static inline void setSlopeVelocity(LineController& line, s32 up)
{
    line.velocity.x = line.speed * COS_45 >> 12;
    line.velocity.y = up * line.velocity.x;
}

static inline void setVerticalVelocity(LineController& line)
{
    line.velocity.x = 0;
    line.velocity.y = line.speed;
}

static inline void setHorizontalVelocity(LineController& line)
{
    line.velocity.x = line.speed;
    line.velocity.y = 0;
}

// These are false when the end of the line is there; it stays in its place then.
static inline bool moveAlongSteepSlope(LineController& line, s32 up)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    setSteepVelocity(line, up);
    line.position.y = oldY + line.velocity.y;
    line.position.x = (oldX & -HALF_TILE) + (up < 0 ? HALF_TILE - 1 : 0)
                    + up * ((line.position.y - (oldY & -TILE_SIZE)) >> 1);
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    setSteepVelocity(line, up);
    return false;
}

// height: of the line above the bottom of the tile, at its left side.
static inline bool moveAlongFlatSlope(LineController& line, s32 up, fx32 height)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    setFlatVelocity(line, up);
    line.position.x = oldX + line.velocity.x;
    line.position.y = (oldY & -TILE_SIZE) + height + up * ((line.position.x - (oldX & -TILE_SIZE)) >> 1);
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    setFlatVelocity(line, up);
    return false;
}

static inline bool moveAlongSlope(LineController& line, s32 up)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    setSlopeVelocity(line, up);
    line.position.x += line.velocity.x;
    line.position.y += line.velocity.y;
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    setSlopeVelocity(line, up);
    return false;
}

static inline bool moveVertically(LineController& line)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    setVerticalVelocity(line);
    line.position.y += line.speed;
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    setVerticalVelocity(line);
    return false;
}

static inline bool moveHorizontally(LineController& line)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    setHorizontalVelocity(line);
    line.position.x += line.speed;
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    setHorizontalVelocity(line);
    return false;
}

static inline s32 getLineAt(const Vec2& position)
{
    return CollisionMgr::getTileType(position.x, getLineTileY(position.y));
}

// Where in its tile something is tells which end of the line it went past.
static inline bool isInLeftHalf(const Vec2& position)
{
    return (position.x & (TILE_SIZE - 1)) < HALF_TILE;
}

static inline bool isInLowerHalf(const Vec2& position)
{
    return (position.y & (TILE_SIZE - 1)) < HALF_TILE;
}

void LineController::descSteepSlopeTopState()
{
    if (!moveAlongSteepSlope(*this, -1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_DESC_STEEP_SLOPE_TOP) {
        if (!isInLeftHalf(position))
            beginFall();
    } else if (type == LINE_DESC_STEEP_SLOPE_BOTTOM) {
        beginDescSteepSlopeBottom();
    } else if (isInLowerHalf(position)) {
        crossDescendingSlope();
    } else if (type == LINE_ASC_STEEP_SLOPE_BOTTOM) {
        beginAscSteepSlopeBottom();
    } else {
        beginFall();
    }
}

void LineController::descSteepSlopeBottomState()
{
    if (!moveAlongSteepSlope(*this, -1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_DESC_STEEP_SLOPE_BOTTOM) {
        if (isInLeftHalf(position))
            beginFall();
    } else if (type == LINE_DESC_STEEP_SLOPE_TOP) {
        beginDescSteepSlopeTop();
    } else if (!isInLowerHalf(position)) {
        crossHorizontalRight();
    } else if (type == LINE_ASC_STEEP_SLOPE_TOP) {
        beginAscSteepSlopeTop();
    } else {
        beginFall();
    }
}

void LineController::ascSteepSlopeBottomState()
{
    if (!moveAlongSteepSlope(*this, 1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_ASC_STEEP_SLOPE_BOTTOM) {
        if (!isInLeftHalf(position))
            beginFall();
    } else if (type == LINE_ASC_STEEP_SLOPE_TOP) {
        beginAscSteepSlopeTop();
    } else if (!isInLowerHalf(position)) {
        crossAscendingSlope();
    } else if (type == LINE_DESC_STEEP_SLOPE_TOP) {
        beginDescSteepSlopeTop();
    } else {
        beginFall();
    }
}

void LineController::ascSteepSlopeTopState()
{
    if (!moveAlongSteepSlope(*this, 1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_ASC_STEEP_SLOPE_TOP) {
        if (isInLeftHalf(position))
            beginFall();
    } else if (type == LINE_ASC_STEEP_SLOPE_BOTTOM) {
        beginAscSteepSlopeBottom();
    } else if (isInLowerHalf(position)) {
        crossVerticalBottom();
    } else if (type == LINE_DESC_STEEP_SLOPE_BOTTOM) {
        beginDescSteepSlopeBottom();
    } else {
        beginFall();
    }
}

void LineController::descFlatSlopeRightState()
{
    if (!moveAlongFlatSlope(*this, -1, HALF_TILE - 1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_DESC_FLAT_SLOPE_RIGHT) {
        if (!isInLowerHalf(position))
            beginFall();
    } else if (type == LINE_DESC_FLAT_SLOPE_LEFT) {
        beginDescFlatSlopeLeft();
    } else if (isInLeftHalf(position)) {
        crossHorizontalRight();
    } else if (type == LINE_ASC_FLAT_SLOPE_LEFT) {
        beginAscFlatSlopeLeft();
    } else {
        beginFall();
    }
}

void LineController::descFlatSlopeLeftState()
{
    if (!moveAlongFlatSlope(*this, -1, TILE_SIZE - 1))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_DESC_FLAT_SLOPE_LEFT) {
        if (isInLowerHalf(position))
            beginFall();
    } else if (type == LINE_DESC_FLAT_SLOPE_RIGHT) {
        beginDescFlatSlopeRight();
    } else if (!isInLeftHalf(position)) {
        crossDescendingSlope();
    } else if (type == LINE_ASC_FLAT_SLOPE_RIGHT) {
        beginAscFlatSlopeRight();
    } else {
        beginFall();
    }
}

void LineController::ascFlatSlopeRightState()
{
    if (!moveAlongFlatSlope(*this, 1, HALF_TILE))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_ASC_FLAT_SLOPE_RIGHT) {
        if (isInLowerHalf(position))
            beginFall();
    } else if (type == LINE_ASC_FLAT_SLOPE_LEFT) {
        beginAscFlatSlopeLeft();
    } else if (isInLeftHalf(position)) {
        crossVerticalBottom();
    } else if (type == LINE_DESC_FLAT_SLOPE_LEFT) {
        beginDescFlatSlopeLeft();
    } else {
        beginFall();
    }
}

void LineController::ascFlatSlopeLeftState()
{
    if (!moveAlongFlatSlope(*this, 1, 0))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_ASC_FLAT_SLOPE_LEFT) {
        if (!isInLowerHalf(position))
            beginFall();
    } else if (type == LINE_ASC_FLAT_SLOPE_RIGHT) {
        beginAscFlatSlopeRight();
    } else if (!isInLeftHalf(position)) {
        crossAscendingSlope();
    } else if (type == LINE_DESC_FLAT_SLOPE_RIGHT) {
        beginDescFlatSlopeRight();
    } else {
        beginFall();
    }
}

void LineController::verticalState()
{
    if (!moveVertically(*this))
        return;
    Vec2 tile(position.x - TILE_SIZE, getLineTileY(position.y));
    s32 type = getLineTile(tile);
    if (type == LINE_VERTICAL)
        return;
    if (isInLowerHalf(position)) {
        crossVerticalBottom();
        return;
    }

    // Down to the next one.
    if (turnDownLeft(*this, type, tile, tile.x + TILE_SIZE - 1, position.y, position.y, -1, EXCEPT_NONE))
        return;
    tile.x += TILE_SIZE;
    if (turnDownRight(*this, getLineTile(tile), tile, position.y, -1, EXCEPT_NONE))
        return;
    tile.y += TILE_SIZE;
    if (!turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, -1, EXCEPT_VERTICAL))
        beginFall();
}

void LineController::horizontalState()
{
    if (!moveHorizontally(*this))
        return;
    if (getLineAt(position) == LINE_HORIZONTAL)
        return;
    if (isInLeftHalf(position)) {
        position.y -= 1;
        crossHorizontalRight();
    } else {
        crossHorizontalLeft();
    }
}

void LineController::horizontalCornerState()
{
    if (!moveHorizontally(*this))
        return;
    s32 type = getLineAt(position);
    if (type == LINE_CORNER)
        return;
    if (isInLeftHalf(position))
        beginVerticalCorner();
    else if (type == LINE_HORIZONTAL)
        beginHorizontal();
    else
        crossHorizontalLeft();
}

void LineController::crossHorizontalLeft()
{
    position.y -= 1;
    crossAscendingSlope();
}

void LineController::verticalCornerState()
{
    if (!moveVertically(*this))
        return;
    Vec2 tile(position.x - TILE_SIZE, getLineTileY(position.y));
    s32 type = getLineTile(tile);
    if (type == LINE_CORNER)
        return;
    if (isInLowerHalf(position)) {
        if (type == LINE_VERTICAL)
            beginVertical();
        else
            crossVerticalBottom();
    } else {
        position.x = tile.x + TILE_SIZE - 1;
        position.y = tile.y;
        beginHorizontalCorner();
    }
}

void LineController::descSlopeState()
{
    if (!moveAlongSlope(*this, -1))
        return;
    if (getLineAt(position) == LINE_DESC_SLOPE)
        return;
    if (isInLeftHalf(position))
        crossHorizontalRight();
    else
        crossDescendingSlope();
}

void LineController::ascSlopeState()
{
    if (!moveAlongSlope(*this, 1))
        return;
    if (getLineAt(position) == LINE_ASC_SLOPE)
        return;
    if (isInLeftHalf(position))
        crossVerticalBottom();
    else
        crossAscendingSlope();
}
