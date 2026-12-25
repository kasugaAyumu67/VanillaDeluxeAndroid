// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#ifdef NSMB_PC
#include "PC/NarrowPlace.hpp"
#include "PC/View.hpp"
#endif

#define TILESET_ZOOMED_FOREGROUND 0x1E  // the foreground belongs to its tiles

#define TO_PIXEL(value) ((s16)((value) >> 12))
#define WHOLE_PIXELS(value) ((value) & ~(FX32(1) - 1))
#define NEXT_WHOLE_PIXEL(value) WHOLE_PIXELS((value) + FX32(1) - 1)

#define HALF_SCREEN_WIDTH (GX_LCD_WIDTH / 2)
#define HALF_SCREEN_HEIGHT (GX_LCD_HEIGHT / 2)

#ifdef NSMB_PC
#define PICTURE_MIDDLE (FX32(HALF_SCREEN_WIDTH) + PC_viewSide(playerID))
#else
#define PICTURE_MIDDLE FX32(HALF_SCREEN_WIDTH)
#endif

#define NO_LOCK_START FX32(0x10000)     // the edge follows the camera right from the start

void StageLayout::updateBackgrounds(s32 playerID)
{
    AffineLayer* layers = affineLayers[playerID];
    Vec2 shaking;
    Vec2 position;
    GFX::bgModes = GFX_BG_MODE(1, GFX::BG_SCROLL) | GFX_BG_MODE(2, GFX::BG_AFFINE) | GFX_BG_MODE(3, GFX::BG_AFFINE);

    getShake(shaking);
    shaking.x += ViewShaker::offsetX[playerID];
    shaking.y += ViewShaker::offsetY[playerID];
    fx32 x = shaking.x + Stage::scrollX[playerID][Stage::BG_TILES];
    fx32 y = shaking.y + Stage::scrollY[playerID][Stage::BG_TILES];
    position.x = x;
    position.y = y;
    if (Stage::cameraZoom[playerID] == FX32(1)) {       // the view's edges don't shake
        fx32 left = Stage::viewSides[playerID].left;
        fx32 right = Stage::viewSides[playerID].right;
        fx32 bottom = Stage::viewEnds[playerID].bottom;
        if (!Stage::hasSetting(STAGE_WRAP_AROUND)) {
            if (left > x) {
                position.x = left;
                shaking.x = 0;
            }
            if (right < x + FX32(GX_LCD_WIDTH)) {
                position.x = right - FX32(GX_LCD_WIDTH);
                shaking.x = 0;
            }
        } else if (wrapMask < GX_LCD_WIDTH && left > x) {
            position.x = left;
            shaking.x = 0;
        }
        if (-bottom < y + FX32(GX_LCD_HEIGHT)) {
            position.y = -FX32(GX_LCD_HEIGHT) - bottom;
            shaking.y = 0;
        }
    }
    GFX::bgMatrices[0] = &layers[0].matrix;
    GFX::bgCenterX[0] = layers[0].centerX;
    GFX::bgCenterY[0] = layers[0].centerY;
    GFX::bgX[2] = position.x;
    GFX::bgY[2] = position.y;

    shaking.x >>= 1;                    // what is further away shakes less
    shaking.y >>= 1;
    if (backgroundRasters[playerID] != 0)
        x = (rasterPage == RASTER_WRITES_A ? backgroundRasterA : backgroundRasterB)[0] << 12;
    else
        x = Stage::scrollX[playerID][Stage::BG_BACKGROUND];
    GFX::bgX[1] = x + shaking.x;
    GFX::bgY[1] = shaking.y + Stage::scrollY[playerID][Stage::BG_BACKGROUND];

    if (foregroundRasters[playerID] != 0)
        x = (rasterPage == RASTER_WRITES_A ? foregroundRasterA : foregroundRasterB)[0] << 4;
    else
        x = Stage::scrollX[playerID][Stage::BG_FOREGROUND];
    GFX::bgMatrices[1] = &layers[1].matrix;
    GFX::bgCenterX[1] = layers[1].centerX;
    GFX::bgCenterY[1] = layers[1].centerY;
    GFX::bgX[3] = x + shaking.x;
    GFX::bgY[3] = shaking.y + Stage::scrollY[playerID][Stage::BG_FOREGROUND];
}

void StageLayout::getShake(Vec2& offset)
{
    offset.x = 0;
    offset.y = 0;
    if (shake.strength == 0)
        return;
    u32 direction = Net::getRandomBelow(8);
    if (Math::lerpFx32(shake.strength, shake.target, shake.factor, shake.maxStep, shake.minStep) == 0)
        return;
    if (shake.target == 0) {
        offset.x = shake.strength * shakeDirections[direction].x;
        offset.y = shake.strength * shakeDirections[direction].y;
    }
}

void StageLayout::startShake()
{
    shake.target = 0;
    shake.strength = FX32(1.5);
    shake.factor = 0x60;
    shake.maxStep = FX32(1.5);
    shake.minStep = 0x60;
}

// Where the camera is: the scrolled place, zoomed around the layer's center.
void StageLayout::updateCamera(s32 playerID)
{
    const AffineLayer& layer = affineLayers[playerID][0];
    s32 x = Stage::scrollX[playerID][Stage::BG_TILES] >> 12;
    s32 centerX = layer.centerX;
    if (Stage::hasSetting(STAGE_WRAP_AROUND)) {
        if (Game::scrollingWrapX != 0) {
            x &= wrapMask;
            centerX &= (s16)wrapMask;
            if ((s16)x >= centerX)
                centerX = (s16)(centerX + (s16)(wrapMask + 1));
        } else {
            centerX &= (s16)wrapMask;
        }
    }
    fx32 zoom = Stage::cameraZoom[playerID];
    fx32 left = FX_Mul((x - centerX) << 12, zoom) + (centerX << 12);
    Stage::steadyCameraX[playerID] = left;
    Stage::cameraX[playerID] = left + ViewShaker::offsetX[playerID];

    fx32 top = FX_Mul(zoom, ((Stage::scrollY[playerID][Stage::BG_TILES] >> 12) - layer.centerY) << 12)
        + (layer.centerY << 12);
    Stage::steadyCameraY[playerID] = top;
    Stage::cameraY[playerID] = top + ViewShaker::offsetY[playerID];

    if (zoom == FX32(1)) {
        if (!Stage::hasSetting(STAGE_WRAP_AROUND)) {
            fx32 bottom = Stage::viewEnds[playerID].bottom;
            if (-bottom < Stage::cameraY[playerID] + FX32(GX_LCD_HEIGHT))
                Stage::cameraY[playerID] = -FX32(GX_LCD_HEIGHT) - bottom;
            fx32 cameraX = Stage::cameraX[playerID];
            if (Stage::viewSides[playerID].left > cameraX)
                Stage::cameraX[playerID] = Stage::viewSides[playerID].left;
            if (Stage::viewSides[playerID].right < cameraX + FX32(GX_LCD_WIDTH))
                Stage::cameraX[playerID] = Stage::viewSides[playerID].right - FX32(GX_LCD_WIDTH);
        } else if (wrapMask < GX_LCD_WIDTH) {
            if (Stage::viewSides[playerID].left > Stage::cameraX[playerID])
                Stage::cameraX[playerID] = Stage::viewSides[playerID].left;
        }
    }
    Stage::inverseZoom[playerID] = FX_Div(FX32(1), zoom);
    Stage::inverseSquareZoom[playerID] = FX_Div(Stage::inverseZoom[playerID], Stage::cameraZoom[playerID]);

    // Scrolling that only goes one way: the edges follow the camera.
    if (Stage::busyFlags & Stage::BUSY_OPENING)
        return;
    u8 locks = Stage::scrollLocks[playerID];
    if (locks == 0 || Stage::cameraFrozen[playerID])
        return;
    if (locks == Stage::SCROLL_LOCK_RIGHT) {
        fx32 right = left + Stage::cameraWidth[playerID];
        if (Stage::scrollLockStartX[playerID] > right) {
            Stage::playerLimitRight[playerID] = WHOLE_PIXELS(right - 1);
            Stage::lockedRight[playerID] = WHOLE_PIXELS(right - 1);
        }
    } else if (locks == Stage::SCROLL_LOCK_LEFT && !stoppedX[playerID]) {
        fx32 look = lookOffset[playerID];
        if (look != 0) {
            if (look > 0 && Stage::lockedLeft[playerID] + look < left) {
                Stage::lockedLeft[playerID] = NEXT_WHOLE_PIXEL(left);
                Stage::playerLimitLeft[playerID] = NEXT_WHOLE_PIXEL(left);
            }
        } else if (Stage::scrollLockStartX[playerID] < left) {
            Stage::playerLimitLeft[playerID] = NEXT_WHOLE_PIXEL(left);
            Stage::lockedLeft[playerID] = NEXT_WHOLE_PIXEL(left);
        }
    }
    if (locks & Stage::SCROLL_LOCK_DOWN) {
        fx32 start = Stage::scrollLockStartY[playerID];
        fx32 bottom = top + Stage::cameraHeight[playerID];
        if (start < NO_LOCK_START)
            bottom += FX32(32);
        else if (lastZoom[playerID] > Stage::cameraZoom[playerID])
            return;
        if (start > bottom) {
            fx32 locked = Stage::lockedBottom[playerID];
            if (locked == 0 || locked > WHOLE_PIXELS(bottom))
                Stage::lockedBottom[playerID] = WHOLE_PIXELS(bottom);
        }
    }
}

#ifdef NSMB_PC
#define VIEW_WIDTH PC_playerViewWidth(playerID)
#else
#define VIEW_WIDTH FX32(GX_LCD_WIDTH)
#endif

void StageLayout::updateCameraSize(s32 playerID)
{
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_CAMERA_FRAMES]++;
#endif
    Stage::cameraWidth[playerID] = FX_Mul(Stage::cameraZoom[playerID], VIEW_WIDTH);
    Stage::cameraHeight[playerID] = FX_Mul(Stage::cameraZoom[playerID], FX32(GX_LCD_HEIGHT));
}

void StageLayout::updateAffineMatrices(s32 playerID)
{
    AffineLayer* layers = affineLayers[playerID];
    MtxFx22& matrix = layers[0].matrix;
    if (turnAngle != 0) {
        matrix.m[0][0] = FX_Cos(turnAngle);
        matrix.m[0][1] = FX_Sin(turnAngle);
        matrix.m[1][0] = -matrix.m[0][1];
        matrix.m[1][1] = matrix.m[0][0];
    } else {
        matrix.m[0][0] = Stage::cameraZoom[playerID];
        matrix.m[0][1] = 0;
        matrix.m[1][0] = 0;
        matrix.m[1][1] = Stage::cameraZoom[playerID];
    }
    Stage::zoomMatrices[playerID].m[0][0] = Stage::cameraZoom[playerID];
    Stage::zoomMatrices[playerID].m[1][1] = Stage::cameraZoom[playerID];
    if (tileset == TILESET_ZOOMED_FOREGROUND) {
        layers[1].centerX = (s16)(layers[0].centerX - TO_PIXEL(Stage::scrollX[playerID][Stage::BG_TILES]))
            + (Stage::scrollX[playerID][Stage::BG_FOREGROUND] >> 12);
        layers[1].matrix.m[0][0] = matrix.m[0][0];
        layers[1].matrix.m[0][1] = matrix.m[0][1];
        layers[1].matrix.m[1][0] = matrix.m[1][0];
        layers[1].matrix.m[1][1] = matrix.m[1][1];
    }
}

void StageLayout::updateAffineCenters(Vec3& focus, s32 playerID)
{
    AffineLayer* layers = affineLayers[playerID];
    AffineLayer& tiles = layers[0];
    if (Stage::zoomCenter == Stage::ZOOM_AROUND_POINT) {
        tiles.centerX = Stage::zoomCenterX >> 12;
        tiles.centerY = Stage::zoomCenterY >> 12;
        return;
    }
    if (Stage::zoomCenter != Stage::ZOOM_AROUND_FOCUS) {
        fx32 left = Stage::scrollLimitLeft[playerID];
        if (Stage::lockedLeft[playerID] != 0)
            left = Stage::lockedLeft[playerID];
        tiles.centerX = (left + ((Stage::scrollLimitRight[playerID] - left) >> 1)) >> 12;

        fx32 bottom = scrollLimitBottom[playerID];
        if (Stage::lockedBottom[playerID] != 0)
            bottom = Stage::lockedBottom[playerID];
        fx32 top = Stage::scrollLimitTop[playerID];
        tiles.centerY = (top + ((bottom - top) >> 1)) >> 12;
        return;
    }

    tiles.centerX = focus.x >> 12;
    tiles.centerY = Stage::scrollY[playerID][Stage::BG_TILES] >> 12;
    tiles.centerY += HALF_SCREEN_HEIGHT;
    if (!Stage::hasSetting(STAGE_WRAP_AROUND)) {
        s16 margin = TO_PIXEL(FX_Mul(lookAheadPixels[playerID] << 12, Stage::cameraZoom[playerID]));
        s16 halfWidth = TO_PIXEL(Stage::cameraWidth[playerID] >> 1);
        s16 centerX = tiles.centerX;
        s16 first = (s16)(TO_PIXEL(Stage::viewSides[playerID].left) + halfWidth) - margin;
        if (centerX < first) {
            tiles.centerX = first;
        } else {
            s16 last = (s16)(TO_PIXEL(Stage::viewSides[playerID].right) - halfWidth) - margin;
            if (centerX > last)
                tiles.centerX = last;
        }

        if (Stage::busyFlags & Stage::BUSY_OPENING) {
            s16 openingMargin = TO_PIXEL(lookAhead[playerID]);
            first = TO_PIXEL(Stage::scrollLimitLeft[playerID] + PICTURE_MIDDLE) - openingMargin;
#ifdef NSMB_PC
            fx32 width = PC_playerViewWidth(playerID);
            if (PC_viewSide(playerID) != 0
                && Stage::scrollLimitRight[playerID] - Stage::scrollLimitLeft[playerID] < width) {
                first = TO_PIXEL(PC_narrowPlaceLeft(Stage::scrollLimitLeft[playerID], width, playerID) + PICTURE_MIDDLE);
                tiles.centerX = first;
                focus.x = first << 12;
            } else
#endif
            if (tiles.centerX < first) {
                tiles.centerX = first;
                focus.x = first << 12;
            } else {
                s16 last = TO_PIXEL(Stage::scrollLimitRight[playerID] - PICTURE_MIDDLE) - openingMargin;
                if (tiles.centerX > last) {
                    tiles.centerX = last;
                    focus.x = last << 12;
                }
            }

            fx32 lowest = scrollLimitBottom[playerID] - FX32(HALF_SCREEN_HEIGHT);
            if (-focus.y > lowest) {
                tiles.centerY = lowest >> 12;
                focus.y = -lowest;
                openingLift[playerID] = 0;
                fx32 lift = FX32(HALF_SCREEN_HEIGHT) - (FX32(32) - cameraRanges[playerID].currentTopOffset);
                if (lift > FX32(HALF_SCREEN_HEIGHT))
                    openingLift[playerID] = lift - FX32(HALF_SCREEN_HEIGHT);
                lift = cameraRanges[playerID].currentBottomOffset + FX32(128);
                if (lift < FX32(HALF_SCREEN_HEIGHT))
                    openingLift[playerID] = FX32(HALF_SCREEN_HEIGHT) - lift;
            } else {
                fx32 highest = Stage::scrollLimitTop[playerID] + FX32(HALF_SCREEN_HEIGHT);
                if (-focus.y < highest) {
                    tiles.centerY = highest >> 12;
                    focus.y = -highest;
                }
            }
        }
    }
    AffineLayer& foreground = layers[1];
    foreground.centerX = Stage::scrollX[playerID][Stage::BG_FOREGROUND] >> 12;
    foreground.centerX += HALF_SCREEN_WIDTH;
    foreground.centerY = Stage::scrollY[playerID][Stage::BG_FOREGROUND] >> 12;
    foreground.centerY += HALF_SCREEN_HEIGHT;
}
