#include "Nitro/Cp.hpp"
#include "Nitro/TpInternal.hpp"

#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192
#define RAW_MAX 0x1000                      // the panel's values have 12 bits
#define DOT_SIZE_SHIFT 8                    // of TPCalibrateParam's: raw units for each dot
#define ORIGIN_SHIFT 2
#define FACTOR_SHIFT 22

#define TP_BIT(command) (1 << (command))

u32 TP_CheckError(u32 commands)
{
    return TPi_Work.errors & commands;
}

void TP_WaitBusy(u32 commands)
{
    while (TPi_Work.busy & commands) {
    }
}

static inline u16 toDot(u16 raw, s32 offset, s32 factor, s32 max)
{
    s16 dot = ((s64)((raw << ORIGIN_SHIFT) - offset) * factor) >> FACTOR_SHIFT;
    return dot < 0 ? 0 : dot > max ? max : dot;
}

void TP_GetCalibratedPoint(TPData* point, const TPData* raw)
{
    if (!TPi_Work.isCalibrated) {
        *point = *raw;
        return;
    }
    point->touch = raw->touch;
    point->validity = raw->validity;
    if (raw->touch == 0) {
        point->x = 0;
        point->y = 0;
        return;
    }
    const TPCalibration& calibration = TPi_Work.calibration;
    point->x = toDot(raw->x, calibration.xOffset, calibration.xFactor, SCREEN_WIDTH - 1);
    point->y = toDot(raw->y, calibration.yOffset, calibration.yFactor, SCREEN_HEIGHT - 1);
}

static inline bool fits16Bits(s32 value)
{
    return value < 0x8000 && value >= -0x8000;
}

// How far the screen's edge is from the panel's, from the middle between the two places.
static inline s32 getOrigin(s32 raw1, s32 raw2, s32 dot1, s32 dot2, s32 dotSize)
{
    s32 twice = ((raw1 + raw2) << DOT_SIZE_SHIFT) - dotSize * (dot1 + dot2);
    return twice << (ORIGIN_SHIFT - 1 + 16 - DOT_SIZE_SHIFT) >> 16;
}

u32 TP_CalcCalibrateParam(TPCalibrateParam* calibration, u16 rawX1, u16 rawY1, u16 x1, u16 y1,
                          u16 rawX2, u16 rawY2, u16 x2, u16 y2)
{
    if (rawX1 >= RAW_MAX || rawY1 >= RAW_MAX || rawX2 >= RAW_MAX || rawY2 >= RAW_MAX)
        return 1;
    if (x1 >= SCREEN_WIDTH || x2 >= SCREEN_WIDTH || y1 >= SCREEN_HEIGHT || y2 >= SCREEN_HEIGHT)
        return 1;
    if (x1 == x2 || y1 == y2 || rawX1 == rawX2 || rawY1 == rawY2)
        return 1;

    u32 state = OS_DisableInterrupts();
    CP_SetDiv32_32((rawX1 - rawX2) << DOT_SIZE_SHIFT, x1 - x2);
    CP_WaitDiv();
    s32 xDotSize = CP_GetDivResult32();
    CP_SetDiv32_32((rawY1 - rawY2) << DOT_SIZE_SHIFT, y1 - y2);
    if (!fits16Bits(xDotSize)) {
        OS_RestoreInterrupts(state);
        return 1;
    }
    calibration->xDotSize = xDotSize;
    s32 x0 = getOrigin(rawX1, rawX2, x1, x2, calibration->xDotSize);
    if (!fits16Bits(x0)) {
        OS_RestoreInterrupts(state);
        return 1;
    }
    calibration->x0 = x0;

    CP_WaitDiv();
    s32 yDotSize = CP_GetDivResult32();
    OS_RestoreInterrupts(state);
    if (!fits16Bits(yDotSize))
        return 1;
    calibration->yDotSize = yDotSize;
    s32 y0 = getOrigin(rawY1, rawY2, y1, y2, calibration->yDotSize);
    if (!fits16Bits(y0))
        return 1;
    calibration->y0 = y0;
    return 0;
}

s32 TP_GetLatestIndexInAuto()
{
    return TPi_Work.index;
}

static inline BOOL sendWord(u32 word)
{
    return PXI_SendWordByFifo(PXI_FIFO_TAG_TOUCHPANEL, word, false) >= 0;
}

// The console measures at that line of the screen, so many times for each picture.
void TP_RequestAutoSamplingStartAsync(u16 vcount, u16 frequency, TPData* samples, u16 count)
{
    TPi_Work.samples = samples;
    TPi_Work.index = 0;
    TPi_Work.frequency = frequency;
    TPi_Work.sampleCount = count;
    for (s32 i = 0; i < count; i++)
        TPi_Work.samples[i].touch = 0;

    u32 state = OS_DisableInterrupts();
    if (!sendWord(SPI_PXI_START | SPI_PXI_COMMAND(TP_COMMAND_AUTO_ON) | (u8)frequency)
        || !sendWord(SPI_PXI_END | SPI_PXI_WORD(1, vcount))) {
        OS_RestoreInterrupts(state);
        TPi_Work.errors |= TP_BIT(TP_COMMAND_AUTO_ON);
        if (TPi_Work.callback != NULL)
            TPi_Work.callback(TP_COMMAND_AUTO_ON, TP_RESULT_PXI_BUSY, 0);
        return;
    }
    TPi_Work.busy |= TP_BIT(TP_COMMAND_AUTO_ON);
    TPi_Work.errors &= ~TP_BIT(TP_COMMAND_AUTO_ON);
    OS_RestoreInterrupts(state);
}

static inline void setAxis(s32* offset, s32* dotSize, s32* factor, s16 newOffset, s16 newDotSize)
{
    if (newDotSize == 0) {
        *offset = 0;
        *dotSize = 0;
        *factor = 0;
        return;
    }
    CP_SetDiv32_32(1 << (FACTOR_SHIFT - ORIGIN_SHIFT + DOT_SIZE_SHIFT), newDotSize);
    *offset = newOffset;
    *dotSize = newDotSize;
    CP_WaitDiv();
    *factor = CP_GetDivResult32();
}

// NULL: TP_GetCalibratedPoint leaves the panel's values as they are.
void TP_SetCalibrateParam(const TPCalibrateParam* calibration)
{
    if (calibration == NULL) {
        TPi_Work.isCalibrated = false;
        return;
    }
    TPCalibration& to = TPi_Work.calibration;
    u32 state = OS_DisableInterrupts();
    setAxis(&to.xOffset, &to.xDotSize, &to.xFactor, calibration->x0, calibration->xDotSize);
    setAxis(&to.yOffset, &to.yDotSize, &to.yFactor, calibration->y0, calibration->yDotSize);
    OS_RestoreInterrupts(state);
    TPi_Work.isCalibrated = true;
}
