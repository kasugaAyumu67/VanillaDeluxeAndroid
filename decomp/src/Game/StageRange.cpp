#include "Game/Game.hpp"
#include "Game/Stage.hpp"

#define PLAYER_RANGE_X FX32(80)
#define PLAYER_RANGE_Y FX32(256)
#define PLAYER_RANGE_Y_SHORT FX32(192)      // in stages with STAGE_SHORT_PIPE_CANNONS

// Whether two spans touch, with one unsigned comparison: start is measured from where the other one begins.
static inline bool overlaps(fx32 start, fx32 halfSize, fx32 otherSize)
{
    return (u32)(start + halfSize * 2) <= (u32)(otherSize + halfSize * 2);
}

static inline bool overlapsCameraX(fx32 left, fx32 halfWidth, s8 playerID)
{
    return overlaps(left - Stage::cameraX[playerID], halfWidth, Stage::cameraWidth[playerID]);
}

// In a stage that goes around the box can show one round further to either side.
static inline bool overlapsCameraXWrap(fx32 left, fx32 halfWidth, s8 playerID)
{
    fx32 round = Game::wrapX + 1;
    fx32 camera = Stage::cameraX[playerID];
    fx32 width = Stage::cameraWidth[playerID];
    fx32 before = (left & Game::wrapX) - round;
    fx32 inside = before & Game::wrapX;
    u8 count = 0;
    if (overlaps(before - camera, halfWidth, width))
        count++;
    if (overlaps(inside - camera, halfWidth, width))
        count++;
    if (overlaps(inside - (camera + round), halfWidth, width))
        count++;
    if (overlaps(inside - (camera - round), halfWidth, width))
        count++;
    return count != 0;
}

static inline bool overlapsCameraY(fx32 center, fx32 halfHeight, s8 playerID)
{
    fx32 top = -(center + halfHeight + Stage::cameraY[playerID]);
    return overlaps(top, halfHeight, Stage::cameraHeight[playerID]);
}

static inline bool alwaysInRangeX(u8 viewID)
{
    return (Stage::requests & Stage::STAGE_WRAPS_AT_FULL_WIDTH) != 0
        || Stage::getForegroundScreenID(viewID) == Stage::SCREEN_ANY_WIDTH;
}

static inline fx32 getPlayerRangeY(const FxRect& boundingBox)
{
    if (Stage::hasSetting(STAGE_SHORT_PIPE_CANNONS))
        return boundingBox.halfHeight + PLAYER_RANGE_Y_SHORT;
    return boundingBox.halfHeight + PLAYER_RANGE_Y;
}

fx32 Stage::getCameraCenterY(s8 playerID)
{
    return -(cameraY[playerID] + (cameraHeight[playerID] >> 1));
}

fx32 Stage::getCameraCenterX(s8 playerID)
{
    return cameraX[playerID] + (cameraWidth[playerID] >> 1);
}

bool Stage::isOutsideCameraWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID)
{
    if (!overlapsCameraXWrap(position.x + boundingBox.x - boundingBox.halfWidth, boundingBox.halfWidth, playerID))
        return true;
    return !overlapsCameraY(position.y + boundingBox.y, boundingBox.halfHeight, playerID);
}

bool Stage::isOutsideCameraNoWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID)
{
    if (!overlapsCameraX(position.x + boundingBox.x - boundingBox.halfWidth, boundingBox.halfWidth, playerID))
        return true;
    return !overlapsCameraY(position.y + boundingBox.y, boundingBox.halfHeight, playerID);
}

bool Stage::isOutsideCamera(const Vec3& position, const FxRect& boundingBox, s8 playerID)
{
    if (hasSetting(STAGE_WRAP_AROUND))
        return isOutsideCameraWrap(position, boundingBox, playerID);
    return isOutsideCameraNoWrap(position, boundingBox, playerID);
}

bool Stage::isOutsidePlayerRange(const Vec3& position, const FxRect& boundingBox, u8 viewID)
{
    if (Game::getPlayerCount() < 2) {
        if (hasSetting(STAGE_WRAP_AROUND))
            return isOutsidePlayerRangeWrap(position, boundingBox, Game::localPlayerID, viewID);
        return isOutsidePlayerRangeNoWrap(position, boundingBox, Game::localPlayerID, viewID);
    }
    bool outside0, outside1;
    if (hasSetting(STAGE_WRAP_AROUND)) {
        outside0 = isOutsidePlayerRangeWrap(position, boundingBox, 0, viewID);
        outside1 = isOutsidePlayerRangeWrap(position, boundingBox, 1, viewID);
    } else {
        outside0 = isOutsidePlayerRangeNoWrap(position, boundingBox, 0, viewID);
        outside1 = isOutsidePlayerRangeNoWrap(position, boundingBox, 1, viewID);
    }
    return outside0 && outside1;
}

bool Stage::isOutsidePlayerRangeNoWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID, u8 viewID)
{
    fx32 rangeX = boundingBox.halfWidth + PLAYER_RANGE_X;
    if (!alwaysInRangeX(viewID) && !overlapsCameraX(position.x + boundingBox.x - rangeX, rangeX, playerID))
        return true;
    return !overlapsCameraY(position.y + boundingBox.y, getPlayerRangeY(boundingBox), playerID);
}

u32 Stage::getForegroundScreenID(u32 foregroundID)
{
    return foregroundScreenIDs[foregroundID];
}

bool Stage::isOutsidePlayerRangeWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID, u8 viewID)
{
    fx32 rangeX = boundingBox.halfWidth + PLAYER_RANGE_X;
    if (!alwaysInRangeX(viewID) && !overlapsCameraXWrap(position.x + boundingBox.x - rangeX, rangeX, playerID))
        return true;
    return !overlapsCameraY(position.y + boundingBox.y, getPlayerRangeY(boundingBox), playerID);
}
