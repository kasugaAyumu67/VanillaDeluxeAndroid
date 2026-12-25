// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"

// Backgrounds whose parts scroll at different speeds or wave: every line of the screen gets an x of its own.

#define RASTER_LINES GX_LCD_HEIGHT
#define TO_PIXEL(value) ((u16)((value) >> 12))
#define TO_BG3_X(value) ((value) >> 4)      // of an affine background: with 8 bits after the point
#define IS_ABOVE_PICTURE(line) ((line) & 0x8000)

enum BandMovement {
    BAND_SCROLLS,                           // speed times as fast as the whole
    BAND_WAVES,
    BAND_DRIFTS_1,                          // moves by itself, speed pixels in a frame
    BAND_DRIFTS_2,
    BAND_DRIFTS_3,
    BAND_DRIFTS_4
};

// The part of a picture down to a line.
struct RasterBand {
    u16 bottom;                             // less RasterWave::top
    fx32 speed;
    u16 movement;                           // BandMovement
};
CHECK_SIZEOF(RasterBand, 0xC);

#define BAND_END 0x7FFF

enum { RASTER_HEAT = 1, RASTER_6 = 6 };     // the second also waves above the water

static const RasterBand backgroundBands1[] = {
    { 384, FX32(1), BAND_WAVES },
    { BAND_END, FX32(1.625), BAND_SCROLLS }
};

static const RasterBand backgroundBands2[] = {
    { BAND_END, FX32(1), BAND_WAVES }
};

static const RasterBand backgroundBands3[] = {
    { 344, FX32(0.125), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands4[] = {
    { 384, FX32(0.125), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands6[] = {
    { 335, FX32(0.25), BAND_DRIFTS_1 },
    { 351, FX32(0.1875), BAND_DRIFTS_2 },
    { 367, FX32(0.125), BAND_DRIFTS_3 },
    { 375, FX32(0.0625), BAND_DRIFTS_4 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands7[] = {
    { BAND_END, FX32(0.125), BAND_DRIFTS_1 }
};

static const RasterBand backgroundBands9[] = {
    { 360, FX32(0.125), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands10[] = {
    { 231, FX32(0.25), BAND_DRIFTS_1 },
    { 263, FX32(0.1875), BAND_DRIFTS_2 },
    { 335, FX32(0.125), BAND_DRIFTS_3 },
    { 351, FX32(0.0625), BAND_DRIFTS_4 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands11[] = {
    { 327, FX32(0.125), BAND_DRIFTS_3 },
    { 399, FX32(0.0625), BAND_DRIFTS_4 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands12[] = {
    { 327, FX32(0.25), BAND_DRIFTS_1 },
    { 359, FX32(0.125), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands13[] = {
    { 383, FX32(0.25), BAND_DRIFTS_1 },
    { 391, FX32(0.1875), BAND_DRIFTS_2 },
    { 399, FX32(0.125), BAND_DRIFTS_3 },
    { 407, FX32(0.0625), BAND_DRIFTS_4 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands15[] = {
    { 279, FX32(0.0625), BAND_DRIFTS_1 },
    { 335, FX32(0.125), BAND_DRIFTS_2 },
    { 364, FX32(0.25), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands16[] = {
    { 135, FX32(0.0625), BAND_DRIFTS_1 },
    { 247, FX32(0.125), BAND_DRIFTS_2 },
    { 319, FX32(0.1875), BAND_DRIFTS_3 },
    { 343, FX32(0.3125), BAND_DRIFTS_4 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands17[] = {
    { 351, FX32(0.125), BAND_DRIFTS_1 },
    { 391, FX32(0.0625), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands19[] = {
    { 295, FX32(0.375), BAND_DRIFTS_1 },
    { 342, FX32(0.25), BAND_DRIFTS_2 },
    { 375, FX32(0.125), BAND_DRIFTS_3 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand backgroundBands20[] = {
    { BAND_END, -FX32(0.5), BAND_DRIFTS_1 }
};

static const RasterBand backgroundBands21[] = {
    { 215, FX32(0.125), BAND_DRIFTS_1 },
    { 319, FX32(0.25), BAND_DRIFTS_2 },
    { 343, FX32(0.375), BAND_DRIFTS_3 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands2[] = {
    { BAND_END, FX32(1), BAND_WAVES }
};

static const RasterBand foregroundBands3[] = {
    { 344, FX32(0.25), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands5[] = {
    { 440, FX32(0.125), BAND_DRIFTS_1 },
    { BAND_END, FX32(0.3125), BAND_DRIFTS_2 }
};

static const RasterBand foregroundBands6[] = {
    { 304, FX32(0.375), BAND_DRIFTS_1 },
    { 320, FX32(0.3125), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands7[] = {
    { BAND_END, FX32(0.25), BAND_DRIFTS_1 }
};

static const RasterBand foregroundBands8[] = {
    { 312, FX32(0.25), BAND_DRIFTS_1 },
    { 344, FX32(0.125), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands9[] = {
    { 328, FX32(0.25), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands11[] = {
    { 255, FX32(0.25), BAND_DRIFTS_1 },
    { 335, FX32(0.1875), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands12[] = {
    { 319, FX32(0.25), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands14[] = {
    { 39, FX32(0.25), BAND_DRIFTS_1 },
    { 55, FX32(0.125), BAND_DRIFTS_2 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands15[] = {
    { 247, FX32(0.375), BAND_DRIFTS_1 },
    { 311, FX32(0.5), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands17[] = {
    { 327, FX32(0.25), BAND_DRIFTS_1 },
    { BAND_END, FX32(1), BAND_SCROLLS }
};

static const RasterBand foregroundBands18[] = {
    { 359, FX32(0.25), BAND_DRIFTS_1 },
    { BAND_END, FX32(0.4375), BAND_DRIFTS_2 }
};

static const RasterBand* const backgroundBands[] = {
    backgroundBands1, backgroundBands2, backgroundBands3, backgroundBands4,
    NULL, backgroundBands6, backgroundBands7, NULL,
    backgroundBands9, backgroundBands10, backgroundBands11, backgroundBands12,
    backgroundBands13, NULL, backgroundBands15, backgroundBands16,
    backgroundBands17, NULL, backgroundBands19, backgroundBands20,
    backgroundBands21
};

static const RasterBand* const foregroundBands[] = {
    NULL, foregroundBands2, foregroundBands3, NULL,
    foregroundBands5, foregroundBands6, foregroundBands7, foregroundBands8,
    foregroundBands9, NULL, foregroundBands11, foregroundBands12,
    NULL, foregroundBands14, foregroundBands15, NULL,
    foregroundBands17, foregroundBands18, NULL, NULL,
    NULL
};

// The movement of each background and foreground, by the number of its picture.
static const u16 backgroundMovements[StageLayout::TILESET_COUNT] = {
    3, 0, 0, 0, 7, 2, 0, 0, 19, 0, 0, 0, 15, 4, 0, 6,
    1, 10, 16, 0, 0, 20, 0, 0, 9, 9, 11, 0, 16, 0, 0, 0,
    0, 0, 21, 0, 0, 11, 17, 0, 12, 0, 13, 13, 13, 0, 13, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 20, 20, 20, 20, 20, 0, 0, 0
};

static const u16 foregroundMovements[StageLayout::TILESET_COUNT] = {
    3, 0, 0, 0, 7, 2, 0, 0, 0, 8, 8, 0, 15, 0, 0, 6,
    0, 0, 0, 0, 0, 0, 0, 0, 9, 9, 0, 0, 0, 0, 0, 0,
    0, 5, 0, 0, 0, 11, 17, 0, 12, 0, 0, 0, 0, 0, 0, 0,
    14, 0, 5, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 18, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

void StageLayout::startWaves(s32 playerID)
{
    RasterWave& background = backgroundWaves[playerID];
    background.speed = 0xE0;
    background.phase = 0;
    background.amplitude = FX32(2);
    background.step = 0x700;
    background.top = 0;
    background.bottom = 512;
    RasterWave& foreground = foregroundWaves[playerID];
    foreground.speed = 0xE0;
    foreground.phase = 0;
    foreground.amplitude = FX32(2);
    foreground.step = 0x700;
    foreground.top = 0;
    foreground.bottom = 512;
    rasterPage = RASTER_WRITES_A;
}

void StageLayout::buildRaster(s32 playerID)
{
    if (backgroundRasters[playerID] == 0 && foregroundRasters[playerID] == 0) {
        rasterPage = RASTER_OFF;
        return;
    }

    u8 still = 0;
    if (Stage::stageGroup == 7 && (Stage::stageID == 0 || Stage::stageID == 5) && Stage::loadedArea == 1)
        still++;
    if (Stage::actorFreezeFlag & 4)
        still++;

    const RasterWave& backgroundWave = backgroundWaves[playerID];
    const RasterWave& foregroundWave = foregroundWaves[playerID];
    u16 backgroundPhase = backgroundWave.phase;
    u16 foregroundPhase = foregroundWave.phase;
    if (still == 0) {
        backgroundPhase += backgroundWave.speed;
        foregroundPhase += foregroundWave.speed;
    }
    backgroundWaves[playerID].phase = backgroundPhase;
    foregroundWaves[playerID].phase = foregroundPhase;

    u16* backgroundLine;
    u32* foregroundLine;
    if (rasterPage == RASTER_WRITES_A) {
        backgroundLine = backgroundRasterA;
        foregroundLine = foregroundRasterA;
    } else {
        backgroundLine = backgroundRasterB;
        foregroundLine = foregroundRasterB;
    }

    const fx32* scrollX = Stage::scrollX[playerID];
    const fx32* scrollY = Stage::scrollY[playerID];
    u16 backgroundX = TO_PIXEL(scrollX[Stage::BG_BACKGROUND]);
    u32 foregroundX = TO_BG3_X(scrollX[Stage::BG_FOREGROUND]);
    u16 backgroundY = TO_PIXEL(scrollY[Stage::BG_BACKGROUND]);
    u16 foregroundY = TO_PIXEL(scrollY[Stage::BG_FOREGROUND]);

    // Under water the waves begin at its surface.
    fx32 surface = -Stage::liquidPosition[playerID];
    fx32 screenTop = scrollY[Stage::BG_TILES];
    u16 backgroundWaveTop = backgroundWave.top;
    if (screenTop < surface && backgroundRasters[playerID] != RASTER_6)
        backgroundWaveTop = TO_PIXEL(surface - screenTop);
    u16 foregroundWaveTop = foregroundWave.top;
    if (screenTop < surface && foregroundRasters[playerID] != RASTER_6)
        foregroundWaveTop = TO_PIXEL(surface - screenTop);

    const RasterBand* backgroundBand;
    const RasterBand* foregroundBand;
    if (backgroundRasters[playerID] != 0) {
        backgroundBand = backgroundBands[backgroundRasters[playerID] - 1];
        if (!IS_ABOVE_PICTURE(backgroundY)) {
            while (backgroundBand->bottom + backgroundWave.top < backgroundY)
                backgroundBand++;
        }
    }
    if (foregroundRasters[playerID] != 0) {
        foregroundBand = foregroundBands[foregroundRasters[playerID] - 1];
        if (!IS_ABOVE_PICTURE(foregroundY)) {
            while (foregroundBand->bottom + foregroundWave.top < foregroundY)
                foregroundBand++;
        }
    }

    u16 backgroundMoved = 0;                // this band has drifted already
    u16 foregroundMoved = 0;
    for (u16 i = 0; i < RASTER_LINES; i++) {
        if (backgroundRasters[playerID] != 0) {
            u16 movement = backgroundBand->movement;
            switch (movement) {
            case BAND_SCROLLS:
                *backgroundLine = FX_Mul(scrollX[Stage::BG_BACKGROUND], backgroundBand->speed) >> 12;
                break;
            case BAND_WAVES: {
                u16 line = backgroundY - TO_PIXEL(scrollY[Stage::BG_BACKGROUND]);
                if (backgroundWaveTop <= line && backgroundWave.bottom > line)
                    *backgroundLine = backgroundX + TO_PIXEL(FX_Mul(backgroundWave.amplitude, FX_Sin(backgroundPhase)));
                else
                    *backgroundLine = backgroundX;
                backgroundPhase += backgroundWave.step;
                break;
            }
            case BAND_DRIFTS_1:
            case BAND_DRIFTS_2:
            case BAND_DRIFTS_3:
            case BAND_DRIFTS_4: {
                fx32& drift = backgroundDrift[playerID][movement - BAND_DRIFTS_1];
                if (backgroundMoved == 0 && still == 0) {
                    drift += backgroundBand->speed;
                    backgroundMoved++;
                }
                *backgroundLine = (drift + scrollX[Stage::BG_BACKGROUND]) >> 12;
                break;
            }
            }
            backgroundY++;
            if (!IS_ABOVE_PICTURE(backgroundY) && backgroundBand->bottom + backgroundWave.top < backgroundY) {
                backgroundMoved = 0;
                backgroundBand++;
            }
        }
        if (foregroundRasters[playerID] != 0) {
            u16 movement = foregroundBand->movement;
            switch (movement) {
            case BAND_SCROLLS:
                *foregroundLine = TO_BG3_X(FX_Mul(scrollX[Stage::BG_FOREGROUND], foregroundBand->speed));
                break;
            case BAND_WAVES: {
                u16 line = foregroundY - TO_PIXEL(scrollY[Stage::BG_FOREGROUND]);
                if (foregroundWaveTop <= line && foregroundWave.bottom > line)
                    *foregroundLine = foregroundX + TO_BG3_X(FX_Mul(foregroundWave.amplitude, FX_Sin(foregroundPhase)));
                else
                    *foregroundLine = foregroundX;
                foregroundPhase += foregroundWave.step;
                break;
            }
            case BAND_DRIFTS_1:
            case BAND_DRIFTS_2:
            case BAND_DRIFTS_3:
            case BAND_DRIFTS_4: {
                fx32& drift = foregroundDrift[playerID][movement - BAND_DRIFTS_1];
                if (foregroundMoved == 0 && still == 0) {
                    drift += foregroundBand->speed;
                    foregroundMoved++;
                }
                *foregroundLine = TO_BG3_X(drift + scrollX[Stage::BG_FOREGROUND]);
                break;
            }
            }
            foregroundY++;
            if (!IS_ABOVE_PICTURE(foregroundY) && foregroundBand->bottom + foregroundWave.top < foregroundY) {
                foregroundMoved = 0;
                foregroundBand++;
            }
        }
        backgroundLine++;
        foregroundLine++;
    }

    rasterPage++;
    if (rasterPage >= RASTER_PAGE_END)
        rasterPage = RASTER_WRITES_A;
}

void StageLayout::setupForegroundRaster(s32 playerID, u16 screenID)
{
    foregroundRasters[playerID] = 0;
    if (screenID == 0xFFFF)
        return;
    foregroundRasters[playerID] = foregroundMovements[(u8)screenID];
    if (foregroundRasters[playerID] == 0)
        return;
    if (foregroundRasterA == NULL)
        foregroundRasterA = new u32[RASTER_LINES];
    if (foregroundRasterB == NULL)
        foregroundRasterB = new u32[RASTER_LINES];
    foregroundWaves[playerID].top = 0;
    for (u16 i = 0; i < 4; i++)
        foregroundDrift[playerID][i] = 0;
}

void StageLayout::setupBackgroundRaster(s32 playerID, u16 screenID)
{
    backgroundRasters[playerID] = 0;
    if (screenID == 0xFFFF)
        return;
    backgroundRasters[playerID] = backgroundMovements[(u8)screenID];
    if (backgroundRasters[playerID] == 0)
        return;
    if (backgroundRasterA == NULL)
        backgroundRasterA = new u16[RASTER_LINES];
    if (backgroundRasterB == NULL)
        backgroundRasterB = new u16[RASTER_LINES];
    RasterWave& wave = backgroundWaves[playerID];
    wave.top = 0;
    if (backgroundRasters[playerID] == RASTER_HEAT) {
        wave.speed = 0x100;
        wave.phase = 0;
        wave.amplitude = FX32(2.3125);
        wave.step = 0x600;
        wave.bottom = 512;
    }
    for (u16 i = 0; i < 4; i++)
        backgroundDrift[playerID][i] = 0;
}
