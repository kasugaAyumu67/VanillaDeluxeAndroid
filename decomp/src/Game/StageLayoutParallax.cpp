// ov000
#include "Entity/Actor.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

#define TILESET_ZOOMED_FOREGROUND 0x1E  // the foreground belongs to its tiles
#define FOREGROUND_GRASSLAND 8          // twice as wide as a BG

#define PICTURE_HEIGHT 512
#define SCREEN_LINES GX_LCD_HEIGHT
#define LOWEST_Y FX32(PICTURE_HEIGHT - GX_LCD_HEIGHT)

#define HALF_BG 0x800                   // map entries: 32 rows of 64
#define BG_ROW 64

const fx32 StageLayout::screenScrollSpeeds[16] = {
    FX32(1), FX32(0.5), FX32(0.25), FX32(0.125), FX32(1.2), FX32(0.75), FX32(1.0 / 16), 0x180,
    0x340, FX32(1), FX32(1), FX32(1), FX32(1), FX32(2), FX32(4), FX32(8)
};

StageLayout::ScreenScroll StageLayout::backgroundScrollsY[6] = {
    &StageLayout::scrollBackgroundFromBottom2, &StageLayout::scrollBackgroundFromTop2,
    &StageLayout::scrollBackgroundFromBottom, &StageLayout::scrollBackgroundFromTop,
    &StageLayout::scrollBackgroundTallFromBottom, &StageLayout::scrollBackgroundTallFromTop
};

StageLayout::ScreenScroll StageLayout::foregroundScrollsY[6] = {
    &StageLayout::scrollForegroundFromBottom2, &StageLayout::scrollForegroundFromTop2,
    &StageLayout::scrollForegroundFromBottom, &StageLayout::scrollForegroundFromTop,
    &StageLayout::scrollForegroundTallFromBottom, &StageLayout::scrollForegroundTallFromTop
};

fx32 StageLayout::getOpeningLift(s32 playerID)
{
    if (!(Stage::busyFlags & Stage::BUSY_OPENING))
        return 0;
    fx32 y = Stage::scrollY[playerID][Stage::BG_TILES];
    fx32 zoom = Stage::cameraZoom[playerID];
    fx32 centerY = y + FX32(GX_LCD_HEIGHT / 2);
    return FX_Mul(FX_Mul(y - centerY, zoom) + centerY - y, zoom);
}

fx32 StageLayout::getDistanceFromTop(s32 playerID)
{
    return Stage::scrollY[playerID][Stage::BG_TILES] + Stage::viewEnds[playerID].top;
}

fx32 StageLayout::getDistanceFromBottom(s32 playerID)
{
    return -(Stage::viewEnds[playerID].bottom + Stage::cameraHeight[playerID] + Stage::cameraY[playerID]);
}

void StageLayout::zoomAround(fx32 x, fx32 y, Vec2& corner, const AffineLayer& layer)
{
    fx32 zoom = Stage::cameraZoom[Game::localPlayerID];
    fx32 distanceX = x - (layer.centerX << 12);
    fx32 distanceY = y - (layer.centerY << 12);
    corner.x = FX_Mul(zoom, distanceX) + (layer.centerX << 12);
    corner.y = FX_Mul(zoom, distanceY) + (layer.centerY << 12);
}

// How far down a picture is scrolled that is at its upper edge when the view is...
static inline fx32 scrollFromTop(StageLayout& layout, const StageLayer& layer, s32 playerID)
{
    fx32 speed = StageLayout::screenScrollSpeeds[layer.scrollSpeedY & StageLayout::SCREEN_SCROLL_SPEED_MASK];
    return FX_Mul(layout.getDistanceFromTop(playerID), speed) + layer.verticalOffset;
}

// ...and one that is at its lower edge.
static inline fx32 scrollFromBottom(StageLayout& layout, const StageLayer& layer, s32 playerID)
{
    fx32 speed = StageLayout::screenScrollSpeeds[layer.scrollSpeedY & StageLayout::SCREEN_SCROLL_SPEED_MASK];
    return LOWEST_Y - FX_Mul(layout.getDistanceFromBottom(playerID), speed) + layer.verticalOffset;
}

// ---------------------------------------------------------------- the foreground

// Where the picture would repeat itself, the BG's half that isn't seen shows the half before instead.
void StageLayout::scrollForegroundTallFromTop(s32 playerID)
{
    u16* map = (u16*)G2_GetBG3ScrPtr();
    fx32 y = scrollFromTop(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
    const u16* picture = tallScreens[playerID];
    Stage::scrollY[playerID][Stage::BG_FOREGROUND] = y;
    if (picture == NULL)
        return;
    if (y + FX32(SCREEN_LINES) > FX32(PICTURE_HEIGHT - 16)) {
        if (!tallHalfSwapped[playerID]) {
            MIi_CpuCopy16(map + HALF_BG, map, HALF_BG * sizeof(u16));
            tallHalfSwapped[playerID] = true;
        }
    } else if (tallHalfSwapped[playerID]) {
        MIi_CpuCopy16(picture, map, HALF_BG * sizeof(u16));
        tallHalfSwapped[playerID] = false;
    }
}

void StageLayout::scrollForegroundTallFromBottom(s32 playerID)
{
    u16* map = (u16*)G2_GetBG3ScrPtr();
    fx32 y = scrollFromBottom(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
    const u16* picture = tallScreens[playerID];
    Stage::scrollY[playerID][Stage::BG_FOREGROUND] = y;
    if (picture == NULL)
        return;
    if (y < FX32(16)) {
        if (!tallHalfSwapped[playerID]) {
            MIi_CpuCopy16(map, map + HALF_BG, HALF_BG * sizeof(u16));
            tallHalfSwapped[playerID] = true;
        }
    } else if (tallHalfSwapped[playerID]) {
        MIi_CpuCopy16(picture, map + HALF_BG, HALF_BG * sizeof(u16));
        tallHalfSwapped[playerID] = false;
    }
    if (y + FX32(SCREEN_LINES) > FX32(PICTURE_HEIGHT))
        Stage::scrollY[playerID][Stage::BG_FOREGROUND] -= y - LOWEST_Y;
}

void StageLayout::scrollForegroundFromTop(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_FOREGROUND]
        = scrollFromTop(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollForegroundFromBottom(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_FOREGROUND]
        = scrollFromBottom(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollForegroundFromTop2(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_FOREGROUND]
        = scrollFromTop(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollForegroundFromBottom2(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_FOREGROUND]
        = scrollFromBottom(*this, foregrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollForegroundX(s32 playerID)
{
    fx32 speed = screenScrollSpeeds[foregrounds[playerID].scrollSpeedX & SCREEN_SCROLL_SPEED_MASK];
    fx32 x = FX_Mul(Stage::scrollX[playerID][Stage::BG_TILES] - Stage::viewSides[playerID].left, speed);
    if (tileset != TILESET_ZOOMED_FOREGROUND && !Stage::hasSetting(STAGE_WRAP_AROUND)) {
        if (x < 0)
            x = 0;
        else if (x >= foregroundScrollWidth[playerID])
            x = foregroundScrollWidth[playerID];
    }
    Stage::scrollX[playerID][Stage::BG_FOREGROUND] = x;
    if (foregrounds[playerID].screenID != FOREGROUND_GRASSLAND)
        return;

    // Its right half is another one once the left one is out of sight.
    u16* map = (u16*)G2_GetBG3ScrPtr() + HALF_BG;
    const u16* picture = tallScreens[playerID];
    if (x > FX32(256)) {
        if (!tallHalfSwapped[playerID]) {
            for (u16 row = 0; row < 32; row++)
                MIi_CpuCopy16(picture + BG_ROW / 2 + row * BG_ROW, map + row * BG_ROW, BG_ROW / 2 * sizeof(u16));
            tallHalfSwapped[playerID] = true;
        }
    } else if (tallHalfSwapped[playerID]) {
        for (u16 row = 0; row < 32; row++)
            MIi_CpuCopy16(picture + row * BG_ROW, map + row * BG_ROW, BG_ROW / 2 * sizeof(u16));
        tallHalfSwapped[playerID] = false;
    }
}

// ---------------------------------------------------------------- the background

enum { BG_SIZE_512_X_256 = 1, BG_SIZE_256_X_512, BG_SIZE_512_X_512 };

static inline void setBackgroundSize(s32 size, u16 control, s32 mapBase)
{
    G2_SetBG1Control(GX_BGCNT(size, control & GX_BGCNT_256_COLORS, mapBase, control >> 2 & 0xF, control >> 13 & 1));
}

// Where the picture would repeat itself, only one half of it is shown.
void StageLayout::scrollBackgroundTallFromTop(s32 playerID)
{
    fx32 y = scrollFromTop(*this, backgrounds[playerID], playerID) - getOpeningLift(playerID);
    Stage::scrollY[playerID][Stage::BG_BACKGROUND] = y;
    u16 control = REG_BG1CNT;
    if (y + FX32(SCREEN_LINES) > FX32(PICTURE_HEIGHT - 16)) {
        if (control >> 14 == BG_SIZE_512_X_512)
            setBackgroundSize(BG_SIZE_256_X_512, control, (control >> 8 & 0x1F) + 2);
    } else if (control >> 14 != BG_SIZE_512_X_512) {
        setBackgroundSize(BG_SIZE_512_X_512, control, backgroundMapBase[playerID]);
    }
}

void StageLayout::scrollBackgroundTallFromBottom(s32 playerID)
{
    fx32 y = scrollFromBottom(*this, backgrounds[playerID], playerID);
    u16 control = REG_BG1CNT;
    if (y < FX32(16)) {
        if (control >> 14 == BG_SIZE_512_X_512)
            setBackgroundSize(BG_SIZE_512_X_256, control, control >> 8 & 0x1F);
    } else if (control >> 14 != BG_SIZE_512_X_512) {
        setBackgroundSize(BG_SIZE_512_X_512, control, control >> 8 & 0x1F);
    }
    y -= getOpeningLift(playerID);
    Stage::scrollY[playerID][Stage::BG_BACKGROUND] = y;
    if (y + FX32(SCREEN_LINES) > FX32(PICTURE_HEIGHT))
        Stage::scrollY[playerID][Stage::BG_BACKGROUND] -= y - LOWEST_Y;
}

void StageLayout::scrollBackgroundFromTop(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_BACKGROUND]
        = scrollFromTop(*this, backgrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollBackgroundFromBottom(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_BACKGROUND]
        = scrollFromBottom(*this, backgrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollBackgroundFromTop2(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_BACKGROUND]
        = scrollFromTop(*this, backgrounds[playerID], playerID) - getOpeningLift(playerID);
}

void StageLayout::scrollBackgroundFromBottom2(s32 playerID)
{
    Stage::scrollY[playerID][Stage::BG_BACKGROUND]
        = scrollFromBottom(*this, backgrounds[playerID], playerID) - getOpeningLift(playerID);
}

// It moves on by itself, faster and faster, while something says so.
void StageLayout::streamBackgroundX(s32 playerID)
{
    scrollBackgroundX(playerID);
    Stage::scrollX[playerID][Stage::BG_BACKGROUND] += backgroundStream[playerID];
    if (Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
        return;
    fx32 speed = backgroundStreamSpeed[playerID];
    if (backgroundStreams[playerID]) {
        speed += FX32(1);
        if (speed >= FX32(8))
            speed = FX32(8);
    } else if (speed != 0) {
        speed = approachZero(speed, FX32(1));
    }
    backgroundStreamSpeed[playerID] = speed;
    backgroundStream[playerID] += speed;
}

void StageLayout::scrollBackgroundX(s32 playerID)
{
    fx32 speed = screenScrollSpeeds[backgrounds[playerID].scrollSpeedX & SCREEN_SCROLL_SPEED_MASK];
    fx32 x = FX_Mul(Stage::scrollX[playerID][Stage::BG_TILES] - Stage::viewSides[playerID].left, speed);
    if (!Stage::hasSetting(STAGE_WRAP_AROUND)) {
        if (x < 0)
            x = 0;
        else if (x >= backgroundScrollWidth[playerID])
            x = backgroundScrollWidth[playerID];
    }
    Stage::scrollX[playerID][Stage::BG_BACKGROUND] = x;
}
