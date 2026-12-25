#include "Nitro/TpInternal.hpp"

struct TPUserCalibration {              // in the console's settings
    u16 rawX1;
    u16 rawY1;
    u8 x1;
    u8 y1;
    u16 rawX2;
    u16 rawY2;
    u8 x2;
    u8 y2;
};
#define TP_USER_CALIBRATION ((const volatile TPUserCalibration*)0x027FFCD8)
#define TP_SHARED_SAMPLE ((const volatile u16*)0x027FFFAA)      // the other processor writes them here

u16 TPi_IsInitialized;
TPWork TPi_Work;

static inline void readSharedSample(TPData* to)
{
    union {
        TPSample sample;
        u16 halves[2];
    } shared;
    shared.halves[0] = TP_SHARED_SAMPLE[0];
    shared.halves[1] = TP_SHARED_SAMPLE[1];
    to->x = shared.sample.x;
    to->y = shared.sample.y;
    to->touch = shared.sample.touch;
    to->validity = shared.sample.validity;
}

// The calibration from the console's settings, or none.
BOOL TP_GetUserInfo(TPCalibrateParam* calibration)
{
    u16 rawX1 = TP_USER_CALIBRATION->rawX1;
    u16 rawY1 = TP_USER_CALIBRATION->rawY1;
    u16 x1 = TP_USER_CALIBRATION->x1;
    u16 y1 = TP_USER_CALIBRATION->y1;
    u16 rawX2 = TP_USER_CALIBRATION->rawX2;
    u16 rawY2 = TP_USER_CALIBRATION->rawY2;
    u16 x2 = TP_USER_CALIBRATION->x2;
    u16 y2 = TP_USER_CALIBRATION->y2;
    if ((rawX1 == 0 && rawX2 == 0 && rawY1 == 0 && rawY2 == 0)
        || TP_CalcCalibrateParam(calibration, rawX1, rawY1, x1, y1, rawX2, rawY2, x2, y2) != 0) {
        calibration->x0 = 0;
        calibration->y0 = 0;
        calibration->xDotSize = 0;
        calibration->yDotSize = 0;
    }
    return true;
}

void TP_Init()
{
    if (TPi_IsInitialized)
        return;
    TPi_IsInitialized = true;
    PXI_Init();
    TPi_Work.state = TP_STATE_READY;
    TPi_Work.busy = 0;
    TPi_Work.index = 0;
    TPi_Work.callback = NULL;
    TPi_Work.samples = NULL;
    TPi_Work.isCalibrated = false;
    TPi_Work.errors = 0;
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_TOUCHPANEL, MI_PROCESSOR_ARM7)) {
    }
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_TOUCHPANEL, TPi_TpCallback);
}

void TPi_TpCallback(s32 tag, u32 data, BOOL error)
{
    u16 result = SPI_PXI_ANSWER_RESULT(data);
    u16 command = SPI_PXI_ANSWER_COMMAND(data);
    if (error) {
        TPi_Work.errors |= 1 << command;
        if (TPi_Work.callback != NULL)
            TPi_Work.callback((TPCommand)command, TP_RESULT_PXI_BUSY, 0);
        return;
    }
    if (command == TP_COMMAND_AUTO_SAMPLING) {
        TPi_Work.index++;
        if (TPi_Work.index >= TPi_Work.sampleCount)
            TPi_Work.index = 0;
        readSharedSample(&TPi_Work.samples[TPi_Work.index]);
        if (TPi_Work.callback != NULL)
            TPi_Work.callback((TPCommand)command, TP_RESULT_SUCCESS, TPi_Work.index);
        return;
    }
    if (!(data & SPI_PXI_END))
        return;

    TPResult reason;
    switch (result) {
    case SPI_PXI_RESULT_SUCCESS:
        switch (command) {
        case TP_COMMAND_SAMPLING:
            readSharedSample(&TPi_Work.sample);
            TPi_Work.state = TP_STATE_READY;
            break;
        case TP_COMMAND_AUTO_ON:
            TPi_Work.state = TP_STATE_AUTO_SAMPLING;
            break;
        case TP_COMMAND_AUTO_OFF:
            TPi_Work.state = TP_STATE_READY;
            break;
        }
        TPi_Work.busy &= ~(1 << command);
        if (TPi_Work.callback != NULL)
            TPi_Work.callback((TPCommand)command, TP_RESULT_SUCCESS, 0);
        return;
    case SPI_PXI_RESULT_EXCLUSIVE:
        reason = TP_RESULT_EXCLUSIVE;
        break;
    case SPI_PXI_RESULT_INVALID_PARAMETER:
        reason = TP_RESULT_INVALID_PARAMETER;
        break;
    case SPI_PXI_RESULT_ILLEGAL_STATUS:
        reason = TP_RESULT_ILLEGAL_STATUS;
        break;
    case SPI_PXI_RESULT_INVALID_COMMAND:
    default:
        OS_Terminate();
        return;
    }
    TPi_Work.errors |= 1 << command;
    TPi_Work.busy &= ~(1 << command);
    if (TPi_Work.callback != NULL)
        TPi_Work.callback((TPCommand)command, reason, 0);
}
