#pragma once

// The parts of the DS SDK's power management library the game's code uses.
#include "Nitro/Os.hpp"

enum PMBackLightSwitch { PM_BACKLIGHT_OFF, PM_BACKLIGHT_ON };
enum PMLCDTarget { PM_LCD_TOP, PM_LCD_BOTTOM, PM_LCD_ALL };
enum PMLCDPower { PM_LCD_POWER_OFF, PM_LCD_POWER_ON };

#define PM_TRIGGER_KEY 1
#define PM_TRIGGER_RTC_ALARM 2
#define PM_TRIGGER_COVER_OPEN 4
#define PM_TRIGGER_CARD 8
#define PM_TRIGGER_CARTRIDGE 0x10

#define PM_SUCCESS 0                // what the functions that give a u32 return
#define PM_BUSY 1
#define PM_ERROR 2
#define PM_INVALID_COMMAND 0xFFFF

struct PMSleepCallbackInfo {        // in a list; it stays the caller's
    void (*function)(void* arg);
    void* arg;
    PMSleepCallbackInfo* next;
};

typedef void (*PMCallback)(u32 result, void* arg);

extern "C" {
void PM_Init();
void PM_PrependPreSleepCallback(PMSleepCallbackInfo* info);     // before the console sleeps
void PM_AppendPostSleepCallback(PMSleepCallbackInfo* info);     // after it
void PM_DeletePreSleepCallback(PMSleepCallbackInfo* info);
void PM_DeletePostSleepCallback(PMSleepCallbackInfo* info);
void PM_GoSleepMode(u32 triggers, u32 logic, u16 keys);
u32 PM_SetBackLight(PMLCDTarget target, PMBackLightSwitch state);           // 0 is success
u32 PM_GetBackLight(PMBackLightSwitch* top, PMBackLightSwitch* bottom);
BOOL PM_SetLCDPower(PMLCDPower state);                                      // false: too soon after the last change
PMLCDPower PM_GetLCDPower();
u32 PM_SetAmp(BOOL isOn);                       // of the microphone
u32 PM_SetAmpGain(u32 gain);                    // 0 to 3: 20, 40, 80, 160 times
u32 PM_ForceToPowerOff();
}
