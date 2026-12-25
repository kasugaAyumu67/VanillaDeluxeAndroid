// ov010
#include "Physics/LineTurns.hpp"

#define WHOLE_PIXELS (-FX32(1))

void LineController::attachToLine()
{
    Vec2 from(lastPosition.x & WHOLE_PIXELS, lastPosition.y & WHOLE_PIXELS);
    Vec2 to(position.x & WHOLE_PIXELS, position.y & WHOLE_PIXELS);

    // All tiles around, from below.
    Vec2 first((to.x & -TILE_SIZE) - TILE_SIZE, (to.y - 1) & -TILE_SIZE);
    Vec2 last(first.x + 3 * TILE_SIZE, first.y + 3 * TILE_SIZE);
    Vec2 tile;
    for (tile.y = first.y; tile.y < last.y; tile.y += TILE_SIZE) {
        for (tile.x = first.x; tile.x < last.x; tile.x += TILE_SIZE) {
            bool attached = false;
            switch (getLineTile(tile)) {
            case LINE_ASC_SLOPE:
                attached = attachToAscSlope(tile, from, to);
                break;
            case LINE_DESC_SLOPE:
                attached = attachToDescSlope(tile, from, to);
                break;
            case LINE_CORNER:
                attached = attachToHorizontalCorner(tile, from, to) || attachToVerticalCorner(tile, from, to);
                break;
            case LINE_HORIZONTAL:
                attached = attachToHorizontal(tile, from, to);
                break;
            case LINE_VERTICAL:
                attached = attachToVertical(tile, from, to);
                break;
            case LINE_ASC_FLAT_SLOPE_LEFT:
                attached = attachToAscFlatSlopeLeft(tile, from, to);
                break;
            case LINE_ASC_FLAT_SLOPE_RIGHT:
                attached = attachToAscFlatSlopeRight(tile, from, to);
                break;
            case LINE_DESC_FLAT_SLOPE_LEFT:
                attached = attachToDescFlatSlopeLeft(tile, from, to);
                break;
            case LINE_DESC_FLAT_SLOPE_RIGHT:
                attached = attachToDescFlatSlopeRight(tile, from, to);
                break;
            case LINE_ASC_STEEP_SLOPE_TOP:
                attached = attachToAscSteepSlopeTop(tile, from, to);
                break;
            case LINE_ASC_STEEP_SLOPE_BOTTOM:
                attached = attachToAscSteepSlopeBottom(tile, from, to);
                break;
            case LINE_DESC_STEEP_SLOPE_BOTTOM:
                attached = attachToDescSteepSlopeBottom(tile, from, to);
                break;
            case LINE_DESC_STEEP_SLOPE_TOP:
                attached = attachToDescSteepSlopeTop(tile, from, to);
                break;
            case LINE_SMALL_CIRCLE:
                attached = attachToSmallCircle(tile, from, to);
                break;
            case LINE_MEDIUM_2ND_ARC:
                attached = attachToMedium2ndArc(tile, from, to);
                break;
            case LINE_MEDIUM_1ST_ARC:
                attached = attachToMedium1stArc(tile, from, to);
                break;
            case LINE_MEDIUM_3RD_ARC:
                attached = attachToMedium3rdArc(tile, from, to);
                break;
            case LINE_MEDIUM_4TH_ARC:
                attached = attachToMedium4thArc(tile, from, to);
                break;

            // The big ones take the top left of their four tiles.
            case LINE_BIG_1ST_ARC_BOTTOM_RIGHT:
                attached = attachToBig1stArc(Vec2(tile.x - TILE_SIZE, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_1ST_ARC_TOP_RIGHT:
                attached = attachToBig1stArc(Vec2(tile.x - TILE_SIZE, tile.y), from, to);
                break;
            case LINE_BIG_1ST_ARC_TOP_LEFT:
                attached = attachToBig1stArc(tile, from, to);
                break;
            case LINE_BIG_2ND_ARC_TOP_RIGHT:
                attached = attachToBig2ndArc(Vec2(tile.x - TILE_SIZE, tile.y), from, to);
                break;
            case LINE_BIG_2ND_ARC_TOP_LEFT:
                attached = attachToBig2ndArc(tile, from, to);
                break;
            case LINE_BIG_2ND_ARC_BOTTOM_LEFT:
                attached = attachToBig2ndArc(Vec2(tile.x, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_3RD_ARC_TOP_LEFT:
                attached = attachToBig3rdArc(tile, from, to);
                break;
            case LINE_BIG_3RD_ARC_BOTTOM_LEFT:
                attached = attachToBig3rdArc(Vec2(tile.x, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_3RD_ARC_BOTTOM_RIGHT:
                attached = attachToBig3rdArc(Vec2(tile.x - TILE_SIZE, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_4TH_ARC_BOTTOM_LEFT:
                attached = attachToBig4thArc(Vec2(tile.x, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_4TH_ARC_BOTTOM_RIGHT:
                attached = attachToBig4thArc(Vec2(tile.x - TILE_SIZE, tile.y + TILE_SIZE), from, to);
                break;
            case LINE_BIG_4TH_ARC_TOP_RIGHT:
                attached = attachToBig4thArc(Vec2(tile.x - TILE_SIZE, tile.y), from, to);
                break;
            }
            if (attached)
                return;
        }
    }
}

// Whether it crossed the quarter of a circle that begins at an angle; then curveAngle is where.
static inline bool isAcrossArc(LineController& line, fx32 radius, u16 firstAngle, const Vec2& middle, Vec2& from, Vec2& to)
{
    to -= middle;
    from -= middle;
    if (!line.calculateCurveStep(FX_Mul(radius, radius), from, to))
        return false;
    u16 angle = FX_Atan2Idx(to.y, to.x);
    if ((u16)(angle - firstAngle) >= 0x4000)
        return false;
    line.curveAngle = angle;
    return true;
}

bool LineController::attachToBig4thArc(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossArc(*this, BIG_ARC_RADIUS, 0xC000, tile, from, to))
        return false;
    tile.y -= BIG_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginBig4thArc();
    return true;
}

bool LineController::attachToBig3rdArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += BIG_ARC_RADIUS;
    if (!isAcrossArc(*this, BIG_ARC_RADIUS, 0x8000, tile, from, to))
        return false;
    tile.x -= BIG_ARC_RADIUS;
    tile.y -= BIG_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginBig3rdArc();
    return true;
}

bool LineController::attachToBig2ndArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += BIG_ARC_RADIUS;
    tile.y -= BIG_ARC_RADIUS;
    if (!isAcrossArc(*this, BIG_ARC_RADIUS, 0x4000, tile, from, to))
        return false;
    tile.x -= BIG_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginBig2ndArc();
    return true;
}

bool LineController::attachToBig1stArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= BIG_ARC_RADIUS;
    if (!isAcrossArc(*this, BIG_ARC_RADIUS, 0, tile, from, to))
        return false;
    moveTo(*this, tile.x, tile.y);
    beginBig1stArc();
    return true;
}

bool LineController::attachToMedium4thArc(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossArc(*this, MEDIUM_ARC_RADIUS, 0xC000, tile, from, to))
        return false;
    tile.y -= MEDIUM_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginMedium4thArc();
    return true;
}

bool LineController::attachToMedium3rdArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += MEDIUM_ARC_RADIUS;
    if (!isAcrossArc(*this, MEDIUM_ARC_RADIUS, 0x8000, tile, from, to))
        return false;
    tile.x -= MEDIUM_ARC_RADIUS;
    tile.y -= MEDIUM_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginMedium3rdArc();
    return true;
}

bool LineController::attachToMedium1stArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= MEDIUM_ARC_RADIUS;
    if (!isAcrossArc(*this, MEDIUM_ARC_RADIUS, 0, tile, from, to))
        return false;
    moveTo(*this, tile.x, tile.y);
    beginMedium1stArc();
    return true;
}

bool LineController::attachToMedium2ndArc(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += MEDIUM_ARC_RADIUS;
    tile.y -= MEDIUM_ARC_RADIUS;
    if (!isAcrossArc(*this, MEDIUM_ARC_RADIUS, 0x4000, tile, from, to))
        return false;
    tile.x -= MEDIUM_ARC_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginMedium2ndArc();
    return true;
}

bool LineController::attachToSmallCircle(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += SMALL_CIRCLE_RADIUS;
    tile.y -= SMALL_CIRCLE_RADIUS;
    to -= tile;
    from -= tile;
    if (!calculateCurveStep(FX_Mul(SMALL_CIRCLE_RADIUS, SMALL_CIRCLE_RADIUS), from, to))
        return false;
    curveAngle = FX_Atan2Idx(to.y, to.x);
    tile.x -= SMALL_CIRCLE_RADIUS;
    moveTo(*this, tile.x, tile.y);
    beginSmallCircle();
    return true;
}

// Whether it crossed a line that isn't vertical and begins at start; then it is above or below the place, for the state
// to find its height.
static inline bool isAcrossLine(LineController& line, fx32 slope, fx32 length, const Vec2& start, Vec2& from, Vec2& to)
{
    from -= start;
    to -= start;
    Vec2 met;
    if (!line.calculateHorizontalStep(slope, length, from, to, met))
        return false;
    line.position.x = met.x + start.x;
    return true;
}

bool LineController::attachToDescSteepSlopeTop(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossLine(*this, -FX32(2), HALF_TILE, tile, from, to))
        return false;
    position.y = tile.y - TILE_SIZE;
    beginDescSteepSlopeTop();
    return true;
}

bool LineController::attachToDescSteepSlopeBottom(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += HALF_TILE;
    if (!isAcrossLine(*this, -FX32(2), HALF_TILE, tile, from, to))
        return false;
    position.y = tile.y - TILE_SIZE;
    beginDescSteepSlopeBottom();
    return true;
}

bool LineController::attachToAscSteepSlopeBottom(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, FX32(2), HALF_TILE, tile, from, to))
        return false;
    position.y = tile.y;
    beginAscSteepSlopeBottom();
    return true;
}

bool LineController::attachToAscSteepSlopeTop(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.x += HALF_TILE;
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, FX32(2), HALF_TILE, tile, from, to))
        return false;
    position.y = tile.y;
    beginAscSteepSlopeTop();
    return true;
}

bool LineController::attachToDescFlatSlopeRight(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= HALF_TILE;
    if (!isAcrossLine(*this, -FX32(0.5), TILE_SIZE, tile, from, to))
        return false;
    tile.y += HALF_TILE;
    position.y = tile.y - TILE_SIZE;
    beginDescFlatSlopeRight();
    return true;
}

bool LineController::attachToDescFlatSlopeLeft(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossLine(*this, -FX32(0.5), TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y - TILE_SIZE;
    beginDescFlatSlopeLeft();
    return true;
}

bool LineController::attachToAscFlatSlopeRight(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= HALF_TILE;
    if (!isAcrossLine(*this, FX32(0.5), TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y;
    beginAscFlatSlopeRight();
    return true;
}

bool LineController::attachToAscFlatSlopeLeft(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, FX32(0.5), TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y;
    beginAscFlatSlopeLeft();
    return true;
}

// The same for the vertical ones; it goes on up or down as it fell.
static inline bool isAcrossVertical(LineController& line, Vec2& tile, Vec2& from, Vec2& to)
{
    tile.x += TILE_SIZE;
    tile.y -= TILE_SIZE;
    from -= tile;
    to -= tile;
    fx32 metY;
    if (!line.calculateVerticalStep(TILE_SIZE, from, to, metY))
        return false;
    line.position.x = tile.x;
    line.position.y = metY + tile.y;
    if (line.velocity.y < 0 ? line.speed > 0 : line.speed < 0)
        line.switchDirection();
    return true;
}

bool LineController::attachToVertical(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossVertical(*this, tile, from, to))
        return false;
    beginVertical();
    return true;
}

bool LineController::attachToHorizontal(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, 0, TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y;
    beginHorizontal();
    return true;
}

bool LineController::attachToVerticalCorner(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossVertical(*this, tile, from, to))
        return false;
    beginVerticalCorner();
    return true;
}

bool LineController::attachToHorizontalCorner(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, 0, TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y;
    beginHorizontalCorner();
    return true;
}

bool LineController::attachToDescSlope(Vec2 tile, Vec2 from, Vec2 to)
{
    if (!isAcrossLine(*this, -FX32(1), TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y - TILE_SIZE;
    beginDescSlope();
    return true;
}

bool LineController::attachToAscSlope(Vec2 tile, Vec2 from, Vec2 to)
{
    tile.y -= TILE_SIZE;
    if (!isAcrossLine(*this, FX32(1), TILE_SIZE, tile, from, to))
        return false;
    position.y = tile.y;
    beginAscSlope();
    return true;
}
