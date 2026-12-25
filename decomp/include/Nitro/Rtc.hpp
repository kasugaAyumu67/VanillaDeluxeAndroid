#pragma once

// The DS SDK's clock library.
#include "Nitro/Os.hpp"

struct RTCDate {
    u32 year;                   // since 2000
    u32 month;
    u32 day;
    u32 week;                   // 0: Sunday
};

struct RTCTime {
    u32 hour;
    u32 minute;
    u32 second;
};

enum RTCResult {
    RTC_RESULT_SUCCESS,
    RTC_RESULT_BUSY,
    RTC_RESULT_ILLEGAL_PARAMETER,
    RTC_RESULT_SEND_ERROR,
    RTC_RESULT_INVALID_COMMAND,
    RTC_RESULT_ILLEGAL_STATUS,
    RTC_RESULT_FATAL_ERROR
};

typedef void (*RTCCallback)(RTCResult result, void* arg);

extern "C" {
void RTC_Init();
RTCResult RTC_GetTime(RTCTime* time);
RTCResult RTC_GetTimeAsync(RTCTime* time, RTCCallback callback, void* arg);
u32 RTC_GetDayOfWeek(const RTCDate* date);
}
