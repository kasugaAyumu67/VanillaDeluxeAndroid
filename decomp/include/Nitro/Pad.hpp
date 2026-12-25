#pragma once

// The buttons and the touch screen (the PAD and TP libraries of the DS SDK).
#include "Nitro/Os.hpp"

#define PAD_BUTTON_A 0x0001
#define PAD_BUTTON_B 0x0002
#define PAD_BUTTON_SELECT 0x0004
#define PAD_BUTTON_START 0x0008
#define PAD_KEY_RIGHT 0x0010
#define PAD_KEY_LEFT 0x0020
#define PAD_KEY_UP 0x0040
#define PAD_KEY_DOWN 0x0080
#define PAD_BUTTON_R 0x0100
#define PAD_BUTTON_L 0x0200
#define PAD_BUTTON_X 0x0400
#define PAD_BUTTON_Y 0x0800
#define PAD_BUTTON_DEBUG 0x2000             // only the consoles of developers have it
#define PAD_PLUS_KEY_MASK (PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP | PAD_KEY_DOWN)
#define PAD_ALL_MASK 0x2FFF
#define PAD_LID_CLOSED 0x8000

#define reg_PAD_KEYINPUT (*(volatile u16*)0x04000130)

// X, Y, the lid and others come from the other processor.
#define HW_BUTTON_XY_BUF (*(volatile u16*)0x027FFFA8)

inline u16 PAD_Read()
{
    return ((reg_PAD_KEYINPUT | HW_BUTTON_XY_BUF) ^ PAD_ALL_MASK) & PAD_ALL_MASK;
}

inline BOOL PAD_DetectFold()
{
    return (HW_BUTTON_XY_BUF & PAD_LID_CLOSED) >> 15;
}

struct TPData {
    u16 x;
    u16 y;
    u16 touch;                  // 1 when touched
    u16 validity;               // 0 is good, 1: x isn't, 2: y isn't
};
CHECK_SIZEOF(TPData, 8);

#define TP_VALIDITY_VALID 0
#define TP_VALIDITY_INVALID_XY 3
#define TP_REQUEST_AUTO_ON 2    // bit of a command

struct TPCalibrateParam {
    s16 x0;
    s16 y0;
    s16 xDotSize;
    s16 yDotSize;
    s16 dummy[2];
};

extern "C" {
void TP_Init();
BOOL TP_GetUserInfo(TPCalibrateParam* calibration);
void TP_SetCalibrateParam(const TPCalibrateParam* calibration);
void TP_RequestAutoSamplingStartAsync(u16 vcount, u16 frequency, TPData* samples, u16 count);
void TP_WaitBusy(u32 commands);
u32 TP_CheckError(u32 commands);
s32 TP_GetLatestIndexInAuto();
void TP_GetCalibratedPoint(TPData* point, const TPData* raw);
}
