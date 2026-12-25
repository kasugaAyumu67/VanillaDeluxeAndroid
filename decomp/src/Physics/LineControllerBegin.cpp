// ov010
#include "Physics/LineTurns.hpp"

static inline void setState(LineController& line, LineController::State state, LineController::StateFunction function)
{
    line.stateID = state;
    line.updateFunction = function;
}

// middleX and middleY: where the curve's middle is, from the bottom left of the tiles it is in.
static inline void beginCurve(LineController& line, fx32 radius, fx32 middleX, fx32 middleY)
{
    line.position.x &= -TILE_SIZE;
    line.position.y &= -TILE_SIZE;
    line.curveSource.x = line.position.x;
    line.curveSource.y = line.position.y;
    line.curveOrigin.x = line.position.x + middleX;
    line.curveOrigin.y = line.position.y + middleY;
    line.position.x = line.curveOrigin.x + FX_Mul(FX_Cos(line.curveAngle), radius);
    line.position.y = line.curveOrigin.y + FX_Mul(FX_Sin(line.curveAngle), radius);
}

void LineController::beginBig4thArc()
{
    beginCurve(*this, BIG_ARC_RADIUS, 0, BIG_ARC_RADIUS);
    setState(*this, BIG_4TH_ARC, &LineController::big4thArcState);
}

void LineController::beginBig3rdArc()
{
    beginCurve(*this, BIG_ARC_RADIUS, BIG_ARC_RADIUS, BIG_ARC_RADIUS);
    setState(*this, BIG_3RD_ARC, &LineController::big3rdArcState);
}

void LineController::beginBig2ndArc()
{
    beginCurve(*this, BIG_ARC_RADIUS, BIG_ARC_RADIUS, 0);
    setState(*this, BIG_2ND_ARC, &LineController::big2ndArcState);
}

void LineController::beginBig1stArc()
{
    beginCurve(*this, BIG_ARC_RADIUS, 0, 0);
    setState(*this, BIG_1ST_ARC, &LineController::big1stArcState);
}

void LineController::beginMedium4thArc()
{
    beginCurve(*this, MEDIUM_ARC_RADIUS, 0, MEDIUM_ARC_RADIUS);
    setState(*this, MEDIUM_4TH_ARC, &LineController::medium4thArcState);
}

void LineController::beginMedium3rdArc()
{
    beginCurve(*this, MEDIUM_ARC_RADIUS, MEDIUM_ARC_RADIUS, MEDIUM_ARC_RADIUS);
    setState(*this, MEDIUM_3RD_ARC, &LineController::medium3rdArcState);
}

void LineController::beginMedium1stArc()
{
    beginCurve(*this, MEDIUM_ARC_RADIUS, 0, 0);
    setState(*this, MEDIUM_1ST_ARC, &LineController::medium1stArcState);
}

void LineController::beginMedium2ndArc()
{
    beginCurve(*this, MEDIUM_ARC_RADIUS, MEDIUM_ARC_RADIUS, 0);
    setState(*this, MEDIUM_2ND_ARC, &LineController::medium2ndArcState);
}

void LineController::beginSmallCircle()
{
    beginCurve(*this, SMALL_CIRCLE_RADIUS, SMALL_CIRCLE_RADIUS, SMALL_CIRCLE_RADIUS);
    setState(*this, SMALL_CIRCLE, &LineController::smallCircleState);
}

void LineController::beginDescSteepSlopeTop()
{
    position.y = (position.y & -TILE_SIZE) + TILE_SIZE - 1 - ((position.x & (HALF_TILE - 1)) << 1);
    setState(*this, DESC_STEEP_SLOPE_TOP, &LineController::descSteepSlopeTopState);
}

void LineController::beginDescSteepSlopeBottom()
{
    position.y = (position.y & -TILE_SIZE) + TILE_SIZE - 1 - ((position.x & (HALF_TILE - 1)) << 1);
    setState(*this, DESC_STEEP_SLOPE_BOTTOM, &LineController::descSteepSlopeBottomState);
}

void LineController::beginAscSteepSlopeBottom()
{
    position.y = (position.y & -TILE_SIZE) + ((position.x & (HALF_TILE - 1)) << 1);
    setState(*this, ASC_STEEP_SLOPE_BOTTOM, &LineController::ascSteepSlopeBottomState);
}

void LineController::beginAscSteepSlopeTop()
{
    position.y = (position.y & -TILE_SIZE) + ((position.x & (HALF_TILE - 1)) << 1);
    setState(*this, ASC_STEEP_SLOPE_TOP, &LineController::ascSteepSlopeTopState);
}

void LineController::beginDescFlatSlopeRight()
{
    position.y = (position.y & -TILE_SIZE) + HALF_TILE - 1 - ((position.x & (TILE_SIZE - 1)) >> 1);
    setState(*this, DESC_FLAT_SLOPE_RIGHT, &LineController::descFlatSlopeRightState);
}

void LineController::beginDescFlatSlopeLeft()
{
    position.y = (position.y & -TILE_SIZE) + TILE_SIZE - 1 - ((position.x & (TILE_SIZE - 1)) >> 1);
    setState(*this, DESC_FLAT_SLOPE_LEFT, &LineController::descFlatSlopeLeftState);
}

void LineController::beginAscFlatSlopeRight()
{
    position.y = (position.y & -TILE_SIZE) + HALF_TILE + ((position.x & (TILE_SIZE - 1)) >> 1);
    setState(*this, ASC_FLAT_SLOPE_RIGHT, &LineController::ascFlatSlopeRightState);
}

void LineController::beginAscFlatSlopeLeft()
{
    position.y = (position.y & -TILE_SIZE) + ((position.x & (TILE_SIZE - 1)) >> 1);
    setState(*this, ASC_FLAT_SLOPE_LEFT, &LineController::ascFlatSlopeLeftState);
}

void LineController::beginVertical()
{
    position.x &= -TILE_SIZE;
    setState(*this, VERTICAL, &LineController::verticalState);
}

void LineController::beginHorizontal()
{
    position.y &= -TILE_SIZE;
    setState(*this, HORIZONTAL, &LineController::horizontalState);
}

void LineController::beginHorizontalCorner()
{
    position.y &= -TILE_SIZE;
    setState(*this, HORIZONTAL_CORNER, &LineController::horizontalCornerState);
}

void LineController::beginVerticalCorner()
{
    position.x &= -TILE_SIZE;
    setState(*this, VERTICAL_CORNER, &LineController::verticalCornerState);
}

void LineController::beginDescSlope()
{
    position.y = (position.y & -TILE_SIZE) + TILE_SIZE - 1 - (position.x & (TILE_SIZE - 1));
    setState(*this, DESC_SLOPE, &LineController::descSlopeState);
}

void LineController::beginAscSlope()
{
    position.y = (position.y & -TILE_SIZE) + (position.x & (TILE_SIZE - 1));
    setState(*this, ASC_SLOPE, &LineController::ascSlopeState);
}

void LineController::beginFall()
{
    setState(*this, FALL, &LineController::fallState);
}

void LineController::beginIdle()
{
    setState(*this, IDLE, &LineController::idleState);
}
