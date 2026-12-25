// ov010
#include "Game/StageZoom.hpp"
#include "Game/Game.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageView.hpp"
#include "Math/Math.hpp"
#include "Nitro/Fx.hpp"
#include "Player/Player.hpp"

#define REQUEST_STEP FX32(0.015625)
#define REQUEST_BACK_STEP FX32(0.0078125)
#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192

#define POINT_MARGIN FX32(16)           // from the screen's edge
#define MAX_POINTS_ZOOM FX32(1.3125)
#define MAX_PUSH FX32(96)
#define PUSH_STEP FX32(0.5)
#define PUSH_BACK_STEP FX32(0.0625)
#define ZOOM_OUT_ACCEL 0x600
#define ZOOM_IN_ACCEL 0x200
#define MAX_ZOOM_OUT_SPEED 0x30000
#define MAX_ZOOM_IN_SPEED 0x10000
#define GO_BACK_STEP FX32(0.00390625)
enum { ZOOM_BACK_DELAY = 60 };

#define NEAR_DISTANCE FX32(128)
#define FAR_DISTANCE FX32(256)
#define MAX_FOCUS_DISTANCE FX32(104)
#define FOCUS_SPEED FX32(3)

namespace Stage {

u8 zoomClamped[2];
u8 zoomUnused[2];
u8 focusedBetween[2];
u16 zoomBackDelay;
s32 zoomInSpeed;
s32 zoomOutSpeed;
fx32 zoomPushX;
s32 zoomMode;
s32 zoomTime[2];
fx32 focusX[2];
fx32 lastCameraZoom[2];
u8 zoomRequests[2][ZOOM_REQUEST_COUNT];
fx32 baseZoom[2];
fx32 zoomStep[2];
fx32 targetZoom[2];
fx32 requestedZoom[2];
fx32 zoomPoints[2];

const s16 requestZooms[ZOOM_REQUEST_COUNT] = { FX32(1.25), FX32(1.25), FX32(1.25), FX32(1.25) };

void addZoomPoint(fx32 x)
{
    maxCameraZoom[0] = FX32(1.5);
    for (s32 i = 0; i < 2; i++) {
        if (zoomPoints[i] == 0) {
            zoomPoints[i] = x;
            zoomMode = ZOOM_FITS_POINTS;
            return;
        }
    }
}

void focusBetween(const Vec3& point, u32 flags, s32 viewID)
{
    for (u8 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player == NULL)
            continue;
        if (viewID != player->viewID) {
            if (focusedBetween[i]) {
                jumpToZoom(FX32(1), i);
                focusedBetween[i] = false;
            }
            continue;
        }
        focusedBetween[i] = true;
        fx32 playerX = player->position.x;
        fx32 way = point.x - playerX;
        fx32 distance = MATH_ABS(way);
        fx32 zoom = cameraZoom[i];
        if (!(flags & FOCUS_ON_PLAYER) && !(flags & (FOCUS_MOVES_SLOWLY | FOCUS_KEEPS_ZOOM))) {
            if (flags & FOCUS_LITTLE_ZOOM) {
                setZoom(FX32(1.125), 16, i, true);
            } else if (zoom >= FX32(1)) {
                fx32 zoomDistance = distance;
                if (zoomDistance < NEAR_DISTANCE)
                    zoomDistance = NEAR_DISTANCE;
                else if (zoomDistance > FAR_DISTANCE)
                    zoomDistance = FAR_DISTANCE;
                zoomDistance -= NEAR_DISTANCE;
                s32 time = (FX_Div(zoomDistance, FAR_DISTANCE - NEAR_DISTANCE) << 4) / FX32(1);
                if (time == 0)
                    time = 1;
                Math::lerpFx32(zoom, zoomDistance / 256 + FX32(1), FX32(0.5), FX32(1), FX32(0.0625));
                setZoom(zoom, time, i, true);
            }
        }

        distance /= 2;
        fx32 maxDistance = FX_Mul(zoom, MAX_FOCUS_DISTANCE);
        if (distance > maxDistance)
            distance = maxDistance;
        if (way < 0)
            distance = -distance;
        fx32 x = playerX + distance;
        Vec3 focus = player->position;
        if (flags & (FOCUS_ON_PLAYER | FOCUS_MOVES_SLOWLY)) {
            if (flags & FOCUS_ON_PLAYER)
                x = focus.x;
            Math::stepFx(focusX[i], x, FOCUS_SPEED);
        } else {
            focusX[i] = x;
        }
        focus.x = focusX[i];
        cameraFocus[i].x = focus.x;
        cameraFocus[i].y = focus.y;
        cameraFocus[i].z = focus.z;
        cameraSpeed[i].x = 0;
        cameraSpeed[i].y = 0;
        cameraSpeed[i].z = 0;
    }
}

void resetFocus()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            focusX[i] = player->position.x;
    }
    zoomBackDelay = 0;
}

void clearZoomRequests(s32 playerID)
{
    for (s32 i = 0; i < ZOOM_REQUEST_COUNT; i++)
        zoomRequests[playerID][i] = 0;
}

void resetPlayerZoom(fx32 zoom, u8 playerID)
{
    if (zoom == 0)
        return;
    zoom = StageLayout::clampZoom(zoom);
    baseZoom[playerID] = zoom;
    requestedZoom[playerID] = FX32(1);
    targetZoom[playerID] = zoom;
    cameraZoom[playerID] = zoom;
    lastCameraZoom[playerID] = zoom;
    zoomTime[playerID] = 1;
    zoomStep[playerID] = 0;
    zoomUnused[playerID] = 0;
    zoomClamped[playerID] = true;
    focusedBetween[playerID] = false;
    clearZoomRequests(playerID);
}

void jumpToZoom(fx32 zoom, u8 playerID)
{
    if (zoom == 0)
        return;
    zoom = StageLayout::clampZoom(zoom);
    baseZoom[playerID] = zoom;
    targetZoom[playerID] = zoom;
    zoomTime[playerID] = 1;
    zoomStep[playerID] = 0;
    zoomClamped[playerID] = true;
    cameraZoom[playerID] = zoom;
    lastCameraZoom[playerID] = zoom;
}

void setZoom(fx32 zoom, u32 delay, u8 playerID, u8 clamped)
{
    if (zoom == 0)
        return;
    if (clamped)
        zoom = StageLayout::clampZoom(zoom);
    if (zoom == targetZoom[playerID])
        return;
    baseZoom[playerID] = cameraZoom[playerID];
    targetZoom[playerID] = zoom;
    zoomTime[playerID] = delay;
    zoomStep[playerID] = (zoom - baseZoom[playerID]) / (s32)delay;
    zoomClamped[playerID] = clamped;
}

static void updateLinearZoom();
static void updateZoomBack();
static void updatePointsZoom();
static bool pushToPoints(fx32 left, fx32 right);

void updateZoom()
{
    switch (zoomMode) {
    case ZOOM_PLAYERS:
        break;
    case ZOOM_FITS_POINTS:
        updatePointsZoom();
        return;
    case ZOOM_GOES_BACK:
        updateZoomBack();
        return;
    case ZOOM_LINEAR:
        updateLinearZoom();
        return;
    default:
        return;
    }

    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        bool changed = false;
        fx32 step = zoomStep[i];
        if (step != 0) {
            baseZoom[i] += step;
            if (step > 0) {
                if (baseZoom[i] >= targetZoom[i]) {
                    baseZoom[i] = targetZoom[i];
                    zoomStep[i] = 0;
                }
            } else {
                if (baseZoom[i] <= targetZoom[i]) {
                    baseZoom[i] = targetZoom[i];
                    zoomStep[i] = 0;
                }
            }
            changed = true;
        }

        s32 request;
        for (request = 0; request < ZOOM_REQUEST_COUNT; request++) {
            if (zoomRequests[i][request] != 0)
                break;
        }
        if (request < ZOOM_REQUEST_COUNT) {
            fx32 zoom = requestZooms[request];
            u8 viewID = Game::getPlayer(i)->viewID;
            if (StageView::getWidth(viewID) <= SCREEN_WIDTH || StageView::getHeight(viewID) <= SCREEN_HEIGHT)
                zoom = FX32(1);
            if (zoom > maxCameraZoom[i])
                zoom = maxCameraZoom[i];
            if (zoom != requestedZoom[i]) {
                Math::stepFx(requestedZoom[i], zoom, REQUEST_STEP);
                changed = true;
                if (requestedZoom[i] == FX32(1))
                    zoomRequests[i][request] = 0;
            }
        } else if (requestedZoom[i] != FX32(1)) {
            Math::stepFx(requestedZoom[i], FX32(1), REQUEST_BACK_STEP);
            changed = true;
        }

        lastCameraZoom[i] = cameraZoom[i];
        if (changed) {
            fx32 zoom = FX_Mul(baseZoom[i], requestedZoom[i]);
            if (zoomClamped[i])
                zoom = StageLayout::clampZoom(zoom);
            cameraZoom[i] = zoom;
        }
    }
}

static void updateLinearZoom()
{
    fx32 step = zoomStep[0];
    fx32 zoom = cameraZoom[0] + step;
    if (step > 0) {
        if (zoom >= targetZoom[0]) {
            zoom = targetZoom[0];
            zoomStep[0] = 0;
            zoomMode = ZOOM_PLAYERS;
        }
    } else {
        if (zoom <= targetZoom[0]) {
            zoom = targetZoom[0];
            zoomStep[0] = 0;
            zoomMode = ZOOM_PLAYERS;
        }
    }
    cameraZoom[0] = zoom;
}

static inline void clearZoomPoints()
{
    for (s32 i = 0; i < 2; i++)
        zoomPoints[i] = 0;
}

static void updateZoomBack()
{
    if (actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY) {
        zoomMode = ZOOM_FITS_POINTS;
        return;
    }
    StageLayout::cameraPushX = stageLayout->approachZero(StageLayout::cameraPushX, PUSH_STEP);
    fx32 zoom = cameraZoom[0] - GO_BACK_STEP;
    if (zoom < FX32(1))
        zoom = FX32(1);
    cameraZoom[0] = zoom;
    if (zoom == FX32(1) && StageLayout::cameraPushX == 0)
        zoomMode = ZOOM_PLAYERS;
    clearZoomPoints();
}

static void updatePointsZoom()
{
    if (actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY) {
        clearZoomPoints();
        return;
    }
    if (Game::getPlayer(0) != NULL) {
        fx32 right = zoomPoints[1];
        fx32 left = zoomPoints[0];
        if (right == 0)
            right = left;
        if (left == 0)
            left = right;
        fx32 zoom = cameraZoom[0];
        if (pushToPoints(left, right)) {
            zoom += zoomOutSpeed >> 12;
            zoomBackDelay = ZOOM_BACK_DELAY;
            if (zoom > MAX_POINTS_ZOOM)
                zoom = MAX_POINTS_ZOOM;
            zoomOutSpeed += ZOOM_OUT_ACCEL;
            if (zoomOutSpeed > MAX_ZOOM_OUT_SPEED)
                zoomOutSpeed = MAX_ZOOM_OUT_SPEED;
        } else {
            if (zoomBackDelay != 0) {
                zoomBackDelay--;
                zoomInSpeed = 0;
            } else {
                zoomOutSpeed = 0;
                zoomPushX = stageLayout->approachZero(zoomPushX, PUSH_BACK_STEP);
                zoom -= zoomInSpeed >> 12;
                if (zoom < FX32(1))
                    zoom = FX32(1);
                zoomInSpeed += ZOOM_IN_ACCEL;
                if (zoomInSpeed > MAX_ZOOM_IN_SPEED)
                    zoomInSpeed = MAX_ZOOM_IN_SPEED;
            }
            StageLayout::cameraPushX = zoomPushX - (scrollX[0][BG_TILES] - cameraX[0]);
        }
        cameraZoom[0] = zoom;
    }
    clearZoomPoints();
    zoomMode = ZOOM_GOES_BACK;
}

// Moves the camera when a point is too far to the left. true when one of them isn't on the screen.
static bool pushToPoints(fx32 left, fx32 right)
{
    fx32 screenLeft = cameraX[0];
    fx32 minX = screenLeft + POINT_MARGIN;
    fx32 screenRight = screenLeft + cameraWidth[0];
    fx32 offset = scrollX[0][BG_TILES] - screenLeft;
    if (left < minX || screenRight - POINT_MARGIN < left) {
        if (left < screenLeft + POINT_MARGIN) {
            zoomPushX -= PUSH_STEP;
            if (zoomPushX < -MAX_PUSH)
                zoomPushX = -MAX_PUSH;
        }
        StageLayout::cameraPushX = zoomPushX - offset;
        return true;
    }
    if (right < minX || screenRight - POINT_MARGIN < right) {
        if (right < screenLeft + POINT_MARGIN) {
            zoomPushX -= PUSH_STEP;
            if (zoomPushX < -MAX_PUSH)
                zoomPushX = -MAX_PUSH;
        }
        StageLayout::cameraPushX = zoomPushX - offset;
        return true;
    }
    StageLayout::cameraPushX = zoomPushX - offset;
    return false;
}

void resetZoom(fx32 zoom)
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        targetZoom[i] = zoom;
        lastCameraZoom[i] = zoom;
        zoomStep[i] = 0;
        baseZoom[i] = targetZoom[i];
        cameraZoom[i] = zoom;
        zoomUnused[i] = 0;
        requestedZoom[i] = FX32(1);
        zoomClamped[i] = true;
        focusedBetween[i] = false;
        clearZoomRequests(i);
    }
    clearZoomPoints();
    zoomPushX = 0;
    zoomInSpeed = 0;
    zoomOutSpeed = 0;
    zoomMode = ZOOM_PLAYERS;
}

}
