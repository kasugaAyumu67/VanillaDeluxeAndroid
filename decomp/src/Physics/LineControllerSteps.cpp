// ov010
#include "Physics/LineTurns.hpp"

bool LineController::calculateCurveStep(fx32 radiusSquared, Vec2 from, Vec2 to) const
{
    fx32 outsideNow = FX_Mul(to.x, to.x) + FX_Mul(to.y, to.y) - radiusSquared;
    if (outsideNow == 0)
        return true;
    fx32 outsideBefore = FX_Mul(from.x, from.x) + FX_Mul(from.y, from.y) - radiusSquared;
    return (outsideNow ^ outsideBefore) < 0;
}

static inline bool isBetween(fx32 value, fx32 a, fx32 b)
{
    fx32 lower = a < b ? a : b;
    fx32 upper = a < b ? b : a;
    return value >= lower && value <= upper;
}

bool LineController::calculateVerticalStep(fx32 length, Vec2 from, Vec2 to, fx32& metY) const
{
    if (from.x != 0 && to.x != 0 && (from.x ^ to.x) >= 0)
        return false;

    Vec2 step = to.sub(from);
    if (step.x != 0) {
        fx32 slope = FX_Div(step.y, step.x);
        fx32 y = to.y - FX_Mul(slope, to.x);
        if ((u32)y < (u32)length && isBetween(y, to.y, from.y)) {
            metY = y;
            return true;
        }
    } else if (to.x == 0 && (u32)to.y < (u32)length) {
        metY = to.y;
        return true;
    }
    return false;
}

bool LineController::calculateHorizontalStep(fx32 slope, fx32 length, Vec2 from, Vec2 to, Vec2& met) const
{
    Vec2 step = to.sub(from);
    Vec2 crossing;
    if (step.x != 0) {
        fx32 ownSlope = FX_Div(step.y, step.x);
        fx32 yAtStart = to.y - FX_Mul(ownSlope, to.x);
        if (slope != ownSlope) {
            crossing.x = FX_Div(yAtStart, slope - ownSlope);
            crossing.y = FX_Mul(slope, crossing.x);
        } else if (yAtStart == 0) {
            crossing.x = to.x;
            crossing.y = to.y;
        } else {
            return false;
        }
        if ((u32)crossing.x < (u32)length && isBetween(crossing.x, to.x, from.x)) {
            met.x = crossing.x;
            met.y = crossing.y;
            return true;
        }
    } else if ((u32)to.x < (u32)length) {
        crossing.x = to.x;
        crossing.y = FX_Mul(slope, to.x);
        if (isBetween(crossing.y, to.y, from.y)) {
            met.x = crossing.x;
            met.y = crossing.y;
            return true;
        }
    }
    return false;
}

bool LineController::checkEndTile()
{
    for (s32 i = 0; i < OFFSET_COUNT; i++) {
        Vec2 tile(position.x + offsets[i].x, getLineTileY(position.y + offsets[i].y));
        if (getLineTile(tile) == LINE_END) {
            if (!stopOnEnd)
                switchDirection();
            reachedEnd |= true;
            return true;
        }
    }
    return false;
}

void LineController::clearOffsets()
{
    for (s32 i = 0; i < OFFSET_COUNT; i++) {
        offsets[i].x = 0;
        offsets[i].y = 0;
    }
}

void LineController::switchDirection()
{
    speed = -speed;
    direction ^= true;
}
