#pragma once

// What the touch panel library keeps.
#include "Nitro/Pad.hpp"
#include "Nitro/Spi.hpp"

enum TPCommand {                // TP_REQUEST_AUTO_ON and so on have the bit of each
    TP_COMMAND_SAMPLING,
    TP_COMMAND_AUTO_ON,
    TP_COMMAND_AUTO_OFF,
    TP_COMMAND_SETUP_STABILITY,
    TP_COMMAND_AUTO_SAMPLING = 16       // only comes: there is a new sample
};

enum TPResult {
    TP_RESULT_SUCCESS,
    TP_RESULT_INVALID_PARAMETER,
    TP_RESULT_ILLEGAL_STATUS,
    TP_RESULT_EXCLUSIVE,
    TP_RESULT_PXI_BUSY
};

enum TPState { TP_STATE_READY, TP_STATE_SAMPLING, TP_STATE_AUTO_SAMPLING };

typedef void (*TPRecvCallback)(TPCommand command, TPResult result, u8 index);

struct TPSample {               // as the other processor gives it
    u32 x : 12;
    u32 y : 12;
    u32 touch : 1;
    u32 validity : 2;
    u32 : 5;
};

// Raw values to dots: ((raw << 2) - offset) * factor >> 22.
struct TPCalibration {
    s32 xOffset;
    s32 xDotSize;
    s32 xFactor;
    s32 yOffset;
    s32 yDotSize;
    s32 yFactor;
};

struct TPWork {
    TPRecvCallback callback;
    TPData sample;              // of a single request
    u16 index;                  // the latest of samples
    u16 frequency;
    TPData* samples;            // automatic sampling writes them in a circle
    u16 sampleCount;
    TPCalibration calibration;
    u16 isCalibrated;
    u16 state;                  // TPState
    u16 errors;                 // these two: a bit for each command
    volatile u16 busy;
};
CHECK_SIZEOF(TPWork, 0x38);

extern "C" {
extern u16 TPi_IsInitialized;
extern TPWork TPi_Work;

void TPi_TpCallback(s32 tag, u32 data, BOOL error);
// Two places of the panel: what it measures there and the dot of the screen. 0 is success.
u32 TP_CalcCalibrateParam(TPCalibrateParam* calibration, u16 rawX1, u16 rawY1, u16 x1, u16 y1, u16 rawX2, u16 rawY2, u16 x2,
                          u16 y2);
}
