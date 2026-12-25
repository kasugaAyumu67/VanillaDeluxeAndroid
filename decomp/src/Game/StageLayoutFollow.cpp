// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Math/Vec.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#ifdef NSMB_PC
#include "PC/NarrowPlace.hpp"
#include "PC/View.hpp"
#endif

#define SFX_LOOK_ENDS 0xEA
#define SFX_LOOK 0xEC

#define HALF_WIDTH FX32(GX_LCD_WIDTH / 2)
#define HALF_HEIGHT FX32(GX_LCD_HEIGHT / 2)

// Where the player is in the picture without a look to the sides: in its middle, on a wide one as well.
#ifdef NSMB_PC
#define PICTURE_MIDDLE (HALF_WIDTH + PC_viewSide(playerID))
#else
#define PICTURE_MIDDLE HALF_WIDTH
#endif

#define WHOLE_PIXELS(value) ((value) & ~(FX32(1) - 1))
#define NEXT_WHOLE_PIXEL(value) WHOLE_PIXELS((value) + FX32(1) - 1)

#define TILE_PIXELS 16

#define MAX_LOOK_AHEAD FX32(32)
#define MAX_LOOK FX32(48)
#define LOOK_ACCEL FX32(0.1)

void StageLayout::addCameraSlope(const CameraSlope& slope, u8 viewID)
{
    const StageView& view = *StageView::get(viewID, NULL);
    u16 index = cameraSlopeCount;
    if (index >= CAMERA_SLOPE_COUNT)
        return;
    CameraSlope& added = cameraSlopes[index];
    added.top = slope.top;
    added.bottom = slope.bottom != slope.top ? slope.bottom : (s16)(view.rect.y + view.rect.height);
    added.left = slope.left;
    added.right = slope.right != slope.left ? slope.right : (s16)(view.rect.x + view.rect.width);
    added.height = slope.height;
    added.slope = slope.slope;
    added.lift = 0;
    cameraSlopeCount = index + 1;
}

void StageLayout::addScrollStop(fx32 x, u16 isLeft, u8 viewID, s32 playerID)
{
    ScrollStops& stops = scrollStops[viewID];
    s16 i;
    if (isLeft) {
        for (i = 0; i < ScrollStops::COUNT; i++) {
            if (x <= stops.lefts[i][playerID])
                break;
        }
        if (i >= ScrollStops::COUNT)
            return;
        for (s16 j = ScrollStops::COUNT - 1; j != i; j--)
            stops.lefts[j][playerID] = stops.lefts[j - 1][playerID];
        stops.lefts[i][playerID] = x;
        stops.leftCounts[playerID]++;
    } else {
        for (i = 0; i < ScrollStops::COUNT; i++) {
            if (x >= stops.rights[i][playerID])
                break;
        }
        if (i >= ScrollStops::COUNT)
            return;
        for (s16 j = ScrollStops::COUNT - 1; j != i; j--)
            stops.rights[j][playerID] = stops.rights[j - 1][playerID];
        stops.rights[i][playerID] = x;
        stops.rightCounts[playerID]++;
    }
}

// The lift is kept in the slope with the player's number, whichever slope the player is on.
void StageLayout::updateSlopeLift(s32 x, s32 y, s32 playerID)
{
    u32 index = findCameraSlope(x, y);
    if (index != NO_CAMERA_SLOPE)
        cameraSlopes[playerID].lift = FX_Mul((x - cameraSlopes[index].left) << 12, cameraSlopes[index].slope);
    fx32 lift = 0;
    for (u16 i = 0; i < cameraSlopeCount; i++)
        lift += cameraSlopes[i].lift;
    slopeLift[playerID] = lift;
}

u32 StageLayout::findCameraSlope(s32 x, s32 y)
{
    for (u16 i = 0; i < cameraSlopeCount; i++) {
        const CameraSlope& slope = cameraSlopes[i];
        if (slope.top < y && slope.bottom >= y && slope.left <= x && slope.right > x)
            return i;
    }
    return NO_CAMERA_SLOPE;
}

void StageLayout::updateScroll(Vec3& focus, const Vec3& speed, s32 playerID)
{
    AffineLayer& layer = affineLayers[playerID][0];
    fx32& x = Stage::scrollX[playerID][Stage::BG_TILES];
    fx32& y = Stage::scrollY[playerID][Stage::BG_TILES];
    if (Stage::cameraHeld[playerID]) {
        if (Stage::cameraZoom[playerID] > FX32(1))
            y = clampScrollY(layer, y, playerID);
    } else if (Stage::cameraFrozen[playerID]) {
        if (!Stage::hasSetting(STAGE_WRAP_AROUND) || wrapMask < GX_LCD_WIDTH)
            x = clampScrollX(layer, x, playerID);
        y = clampScrollY(layer, y, playerID);
        if (Stage::cameraZoom[playerID] == FX32(1))
            unk5A4[playerID] = 0;
        else if (Stage::cameraZoom[playerID] >= FX32(1.125))
            unk5A4[playerID] >>= 1;
    } else if (autoScrollNodes[playerID] >= AUTO_SCROLL_FIRST) {
        updateAutoScroll(layer, focus, speed, playerID);
    } else {
        if (goalSet) {
            scrollToGoal(focus, playerID);
        } else {
            updateScrollX(layer, speed, focus, playerID);
            if (autoScrollNodes[playerID] != AUTO_SCROLL_OFF)
                continueAutoScroll(focus, playerID);
        }
        updateScrollY(layer, focus, playerID);
    }

    updateCamera(playerID);
    if (Stage::zoomCenter != Stage::ZOOM_AROUND_POINT) {
        u16 scrollSpeed = backgrounds[playerID].scrollSpeedX;
        if (scrollSpeed != SCREEN_STANDS) {
            if (scrollSpeed >= SCREEN_STREAMS)
                streamBackgroundX(playerID);
            else
                scrollBackgroundX(playerID);
        }
        scrollSpeed = backgrounds[playerID].scrollSpeedY;
        if (scrollSpeed != SCREEN_STANDS)
            (this->*backgroundScrollsY[scrollSpeed >> SCREEN_SCROLL_FUNCTION_SHIFT])(playerID);
        if (foregrounds[playerID].scrollSpeedX != SCREEN_STANDS)
            scrollForegroundX(playerID);
        scrollSpeed = foregrounds[playerID].scrollSpeedY;
        if (scrollSpeed != SCREEN_STANDS)
            (this->*foregroundScrollsY[scrollSpeed >> SCREEN_SCROLL_FUNCTION_SHIFT])(playerID);
    }
    scrolledY[playerID] = -FX32(256) - y;
}

// ---------------------------------------------------------------- up and down

void StageLayout::updateScrollY(AffineLayer& layer, const Vec3& focus, s32 playerID)
{
    fx32& scrollY = Stage::scrollY[playerID][Stage::BG_TILES];
    fx32 limit = scrollLimitBottom[playerID] - Stage::cameraHeight[playerID];
    if (Stage::lockedBottom[playerID] != 0)
        limit = Stage::lockedBottom[playerID] - Stage::cameraHeight[playerID];
    if (Stage::endFlags & Stage::END_WALKS_PLAYER_0 << playerID && scrollY >= limit)
        return;
    if (turningCameraY != 0) {
        scrollY = turningCameraY;
        return;
    }
    fx32 y = followY(layer, -focus.y, playerID);
    if (cameraReturns[playerID].stateY != CameraReturn::DONE)
        y = returnY(y, playerID);
    y = clampScrollY(layer, y, playerID);
    if (!(Stage::busyFlags & Stage::BUSY_OPENING) && Stage::zoomCenter == Stage::ZOOM_AROUND_FOCUS) {
        layer.centerY = y >> 12;
        layer.centerY += GX_LCD_HEIGHT / 2;
    }
    scrollY = y;
}

// Where the camera is when the player at y has to be this far from its upper edge.
static inline fx32 placeCamera(fx32 y, fx32 distance, fx32 zoom)
{
    if (zoom >= FX32(1))
        return y - distance + FX_Mul(zoom, HALF_HEIGHT) - HALF_HEIGHT;
    return y - FX_Div(distance, zoom);
}

// The player can move between two lines without the camera.
fx32 StageLayout::followY(AffineLayer& layer, fx32 y, s32 playerID)
{
    fx32 scrollY = Stage::scrollY[playerID][Stage::BG_TILES];
    fx32 zoom = Stage::cameraZoom[playerID];
    fx32 centerY = layer.centerY << 12;
    fx32 top = FX_Mul(scrollY - centerY, zoom) + centerY;
    updateCameraRange(playerID);

    CameraRange& range = cameraRanges[playerID];
    bool opening = (Stage::busyFlags & Stage::BUSY_OPENING) != 0;
    fx32 distance = FX_Mul((opening ? openingLift[playerID] : range.currentTopOffset) + FX32(64), zoom);
    range.topLine = top + distance;
    if (range.topLine < y) {
        distance = FX_Mul((opening ? openingLift[playerID] : range.currentBottomOffset) + FX32(128), zoom);
        range.bottomLine = top + distance;
        y = range.bottomLine <= y ? placeCamera(y, distance, zoom) : scrollY;
        if (Stage::zoomCenter == Stage::ZOOM_AROUND_ROOM && y < scrollY)
            y = scrollY;
    } else {
        if (Stage::zoomCenter == Stage::ZOOM_AROUND_ROOM)
            return scrollY;
        y = placeCamera(y, distance, zoom);
    }

    y -= Stage::endingLift[playerID];
    if (Stage::endFlags & Stage::END_WALKS_PLAYER_0 << playerID)
        y = WHOLE_PIXELS(y);
    return y;
}

#define RANGE_SPEED FX32(0.5)
#define MEGA_RANGE FX32(48)             // a mega player needs more room above
#define SMALLEST_RANGE FX32(32)

void StageLayout::updateCameraRange(s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    bool isMega = player != NULL && player->isMega();
    CameraRange& range = cameraRanges[playerID];
    bool special = Stage::cameraOffsetSpecial[playerID];

    fx32 offset = special ? range.topOffsetSpecial : range.topOffset;
    if (isMega) {
        offset += MEGA_RANGE;
        if (offset < SMALLEST_RANGE)
            offset = -SMALLEST_RANGE;
    }
    if (offset != range.currentTopOffset)
        range.currentTopOffset = approach(range.currentTopOffset, offset, RANGE_SPEED);

    offset = special ? range.bottomOffsetSpecial : range.bottomOffset;
    if (isMega) {
        offset += MEGA_RANGE;
        if (offset < -SMALLEST_RANGE)
            offset = SMALLEST_RANGE;
    }
    if (offset != range.currentBottomOffset)
        range.currentBottomOffset = approach(range.currentBottomOffset, offset, RANGE_SPEED);
}

fx32 StageLayout::returnY(fx32 y, s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    CameraReturn& back = cameraReturns[playerID];
    switch (back.stateY) {
    case CameraReturn::BEGINS:
        if (player->transitioningFlag)
            return back.y;
        back.stateY = CameraReturn::MOVES;
        back.distanceY = NEXT_WHOLE_PIXEL(y - back.y);
        // fall through
    case CameraReturn::MOVES: {
        fx32 distance = back.distanceY;
        y -= distance;
        if (distance > 0) {
            distance -= FX32(1);
            if (distance <= 0) {
                distance = 0;
                back.stateY = CameraReturn::DONE;
            }
        } else {
            distance += FX32(1);
            if (distance >= 0) {
                distance = 0;
                back.stateY = CameraReturn::DONE;
            }
        }
        back.distanceY = distance;
        break;
    }
    }
    return y;
}

fx32 StageLayout::clampScrollY(AffineLayer& layer, fx32 y, s32 playerID)
{
    Stage::playerGrounded[playerID] = false;
    fx32 zoom = Stage::cameraZoom[playerID];
    fx32 centerY = layer.centerY << 12;
    fx32 top = FX_Mul(y - centerY, zoom) + centerY;
    fx32 limit = scrollLimitBottom[playerID] - Stage::cameraHeight[playerID];
    if (Stage::lockedBottom[playerID] != 0)
        limit = Stage::lockedBottom[playerID] - Stage::cameraHeight[playerID];
    if (top >= limit) {
        y -= FX_Div(top - limit, zoom);
        if (Stage::cameraZoom[playerID] == FX32(1.25) && y >= Stage::scrollY[playerID][Stage::BG_TILES])
            y = Stage::scrollY[playerID][Stage::BG_TILES];
    } else if (Stage::zoomCenter != Stage::ZOOM_AROUND_ROOM && top < Stage::scrollLimitTop[playerID]) {
        y += FX_Div(Stage::scrollLimitTop[playerID] - top, zoom);
    }
    return y;
}

// ---------------------------------------------------------------- to the sides

void StageLayout::scrollToGoal(const Vec3& focus, s32 playerID)
{
    fx32 x = Stage::scrollX[playerID][Stage::BG_TILES];
    if (x < cameraGoalX) {
        fx32 speed = cameraStops[playerID].goalSpeed;
#ifdef NSMB_PC
        if (x + PC_viewSide(playerID) + FX32(64) < focus.x) {
#else
        if (x + FX32(64) < focus.x) {
#endif
            speed += FX32(1.0 / 16);
            if (speed >= FX32(3))
                speed = FX32(3);
        } else if (speed != FX32(1)) {
            speed = approach(speed, FX32(1), 0x180);
        }
        cameraStops[playerID].goalSpeed = speed;
        x = approach(x, cameraGoalX, speed);
        if (x >= cameraGoalX)
            x = cameraGoalX;
    } else {
        x = cameraGoalX;
    }
    Stage::scrollX[playerID][Stage::BG_TILES] = x;
}

void StageLayout::updateScrollX(AffineLayer& layer, const Vec3& speed, const Vec3& focus, s32 playerID)
{
    fx32& scrollX = Stage::scrollX[playerID][Stage::BG_TILES];
    if (turningCameraX != 0) {
        scrollX = turningCameraX;
        return;
    }
    if (Stage::endFlags & Stage::END_CAMERA_STOPS)
        return;
    if (Stage::zoomCenter == Stage::ZOOM_AROUND_POINT) {
        scrollX += cameraGoalX;
        cameraGoalX = 0;
        return;
    }
    const CameraReturn& back = cameraReturns[playerID];
    bool isNarrow = Stage::hasSetting(STAGE_WRAP_AROUND) && wrapMask < GX_LCD_WIDTH;
    if (!isNarrow && turn == TURN_NONE && !(Stage::busyFlags & Stage::BUSY_OPENING)
        && back.stateX == CameraReturn::DONE && back.distanceX == 0) {
        updateLook(playerID);
        updateLookAhead(focus.x, speed, playerID);
    }

    fx32 look = lookOffset[playerID] + lookAhead[playerID] + slopeLift[playerID];
    if (look <= -HALF_WIDTH)
        look = -HALF_WIDTH;
    else if (look >= HALF_WIDTH)
        look = HALF_WIDTH;
    fx32 x = focus.x - (PICTURE_MIDDLE - look) + cameraPushX;
    if (look < 0)
        look += FX32(32);
    else if (look != 0)
        look -= FX32(16);
    lookShifts[playerID] = look >> 12 & ~(TILE_PIXELS - 1);

    if (back.stateX != CameraReturn::DONE)
        x = returnX(x, focus.x, playerID);
    if (!Stage::hasSetting(STAGE_WRAP_AROUND) || wrapMask < GX_LCD_WIDTH)
        x = clampScrollX(layer, x, playerID);
    scrollX = x;
}

fx32 StageLayout::returnX(fx32 x, fx32 focusX, s32 playerID)
{
    CameraReturn& back = cameraReturns[playerID];
    switch (back.stateX) {
    case CameraReturn::BEGINS:
        back.stateX = CameraReturn::MOVES;
        back.distanceX = NEXT_WHOLE_PIXEL(x - back.x);
        // fall through
    case CameraReturn::MOVES: {
        fx32 distance = back.distanceX;
        x -= distance;
        // What is left of the way becomes the look ahead.
        if (distance > -MAX_LOOK_AHEAD && distance < MAX_LOOK_AHEAD) {
            distance = 0;
            lookAhead[playerID] = PICTURE_MIDDLE - (focusX - Stage::scrollX[playerID][Stage::BG_TILES]);
            back.stateX = CameraReturn::DONE;
        } else if (distance <= -MAX_LOOK_AHEAD) {
            distance += FX32(1);
            if (distance >= -MAX_LOOK_AHEAD || stoppedX[playerID]) {
                distance = 0;
                back.stateX = CameraReturn::DONE;
                lookAhead[playerID] = MAX_LOOK_AHEAD;
            }
        } else {
            distance -= FX32(1);
            if (distance <= MAX_LOOK_AHEAD || stoppedX[playerID]) {
                distance = 0;
                back.stateX = CameraReturn::DONE;
                lookAhead[playerID] = -MAX_LOOK_AHEAD;
            }
        }
        back.distanceX = distance;
        break;
    }
    }
    return x;
}

void StageLayout::updateLookAhead(fx32 focusX, const Vec3& speed, s32 playerID)
{
    fx32 look = lookAhead[playerID];
    if (Stage::endFlags & Stage::END_WALKS_PLAYER_0 << playerID) {
        if (look < FX32(40))
            look = approach(look, FX32(40), FX32(1));
    } else {
        if (Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
            return;
        if (focusX != lastFocusX[playerID]) {
            if (stoppedX[playerID] || lookLocked & 1) {
                if (look != 0)
                    look = approachZero(look, FX32(0.5));
            } else {
                fx32 step = (speed.x & ~0x1FF) >> 1;
                if (step < 0 && look > -MAX_LOOK_AHEAD) {
                    if (look > 0)
                        look += step >> 1;
                    look += step;
                    if (look < -MAX_LOOK_AHEAD)
                        look = -MAX_LOOK_AHEAD;
                } else if (step > 0 && look < MAX_LOOK_AHEAD) {
                    if (look < 0)
                        look += step >> 1;
                    look += step;
                    if (look > MAX_LOOK_AHEAD)
                        look = MAX_LOOK_AHEAD;
                }
            }
        }
        lastFocusX[playerID] = focusX;
    }
    lookAhead[playerID] = look;
    lookAheadPixels[playerID] = look >> 12;
}

static inline bool isLocal(s32 playerID) { return playerID == (s32)Game::localPlayerID; }

static inline void endLookSound(StageLayout& layout, s32 playerID)
{
    if (isLocal(playerID) && layout.lookSoundPlays[playerID]) {
        SND::playSFX(SFX_LOOK_ENDS);
        layout.lookSoundPlays[playerID] = false;
    }
}

void StageLayout::updateLook(s32 playerID)
{
    fx32 offset = lookOffset[playerID];
    if (Stage::endFlags & Stage::END_WALKS_PLAYER_0 << playerID || Stage::endFlags & Stage::END_LOOK_DISABLED << playerID
        || Stage::lookDisabled[playerID] || lookLocked & 1) {
        if (offset != 0) {
            lookOffset[playerID] = approachZero(offset, FX32(2));
            endLookSound(*this, playerID);
        } else {
            lookSpeed[playerID] = 0;
        }
        return;
    }
    if (Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
        return;

    fx32 speed = lookSpeed[playerID];
    u16 keys = Input::consoleKeys[playerID].held;
    if (keys & PAD_BUTTON_L && Stage::scrollLocks[playerID] != Stage::SCROLL_LOCK_LEFT) {
        speed -= LOOK_ACCEL;
        if (speed <= -FX32(1)) {
            speed = -FX32(1);
            offset -= FX32(1);
            if (offset <= -MAX_LOOK) {
                offset = -MAX_LOOK;
            } else if (isLocal(playerID) && !stoppedX[playerID]) {
                lookSoundPlays[playerID] = true;
                SND::playSFXContinuous(SFX_LOOK);
            }
        }
    } else if (keys & PAD_BUTTON_R) {
        speed += LOOK_ACCEL;
        if (speed >= FX32(1)) {
            speed = FX32(1);
            offset += FX32(1);
            if (offset >= MAX_LOOK) {
                offset = MAX_LOOK;
            } else if (isLocal(playerID) && !stoppedX[playerID]) {
                lookSoundPlays[playerID] = true;
                SND::playSFXContinuous(SFX_LOOK);
            }
        }
    } else if (offset != 0) {
        offset = approachZero(offset, FX32(2));
        endLookSound(*this, playerID);
    } else {
        speed = 0;
    }
    lookSpeed[playerID] = speed;
    lookOffset[playerID] = offset;
}

fx32 StageLayout::clampScrollX(AffineLayer& layer, fx32 x, s32 playerID)
{
    Vec2 corner;
    stoppedX[playerID] = false;
    zoomAround(x, Stage::scrollY[playerID][Stage::BG_TILES], corner, layer);
    fx32 limit = Stage::scrollLimitLeft[playerID];
    if (Stage::lockedLeft[playerID] != 0)
        limit = Stage::lockedLeft[playerID];
#ifdef NSMB_PC
    // A place that is narrower than a wide view is in its middle, as far as the area goes on at both sides.
    if (PC_playerViewWidth(playerID) > FX32(GX_LCD_WIDTH)
        && Stage::scrollLimitRight[playerID] - limit < Stage::cameraWidth[playerID]) {
        stoppedX[playerID] = true;
        x += FX_Div(PC_narrowPlaceLeft(limit, Stage::cameraWidth[playerID], playerID) - corner.x, Stage::cameraZoom[playerID]);
        return Stage::cameraZoom[playerID] != FX32(1) ? NEXT_WHOLE_PIXEL(x) : x;
    }
#endif
    if (corner.x <= limit) {
        stoppedX[playerID] = true;
        x += FX_Div(limit - corner.x, Stage::cameraZoom[playerID]);
        if (Stage::cameraZoom[playerID] != FX32(1))
            x = NEXT_WHOLE_PIXEL(x);
    }
    limit = Stage::scrollLimitRight[playerID];
    corner.x += Stage::cameraWidth[playerID];
    if (corner.x > limit) {
        stoppedX[playerID] = true;
        x -= FX_Div(corner.x - limit, Stage::cameraZoom[playerID]);
        if (Stage::cameraZoom[playerID] != FX32(1))
            x = NEXT_WHOLE_PIXEL(x);
    }
    return x;
}
