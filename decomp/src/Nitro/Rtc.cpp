#include "Nitro/Pxi.hpp"
#include "Nitro/Rtc.hpp"

enum RTCCommand {
    RTC_COMMAND_READ_TIME = 0x12,
    RTC_COMMAND_WRITE_STATUS2 = 0x27,
    RTC_COMMAND_ALARM = 0x30            // only comes
};
#define RTC_PXI_COMMAND(command) ((command) << 8 & 0x7F00)
#define RTC_PXI_ANSWER_COMMAND(data) (u8)(((data) & 0x7F00) >> 8)
#define RTC_PXI_ANSWER_RESULT(data) (u8)(data)

enum RTCPXIResult {
    RTC_PXI_RESULT_SUCCESS,
    RTC_PXI_RESULT_INVALID_COMMAND,
    RTC_PXI_RESULT_ILLEGAL_STATUS,
    RTC_PXI_RESULT_BUSY,
    RTC_PXI_RESULT_FATAL_ERROR
};

enum RTCSequence {                      // what was asked for
    RTC_SEQUENCE_GET_DATE,
    RTC_SEQUENCE_GET_TIME,
    RTC_SEQUENCE_GET_DATE_TIME,
    RTC_SEQUENCE_SET_DATE,
    RTC_SEQUENCE_SET_TIME,
    RTC_SEQUENCE_SET_DATE_TIME,
    RTC_SEQUENCE_GET_ALARM1_STATUS,
    RTC_SEQUENCE_GET_ALARM2_STATUS,
    RTC_SEQUENCE_GET_ALARM,
    RTC_SEQUENCE_SET_ALARM1_STATUS,     // these two: read the status, then write it
    RTC_SEQUENCE_SET_ALARM2_STATUS,
    RTC_SEQUENCE_SET_ALARM1,
    RTC_SEQUENCE_SET_ALARM2,
    RTC_SEQUENCE_13,
    RTC_SEQUENCE_14,
    RTC_SEQUENCE_15
};

#define RTC_ALARM_OFF 0
#define RTC_ALARM_ON 1

struct RTCAlarm {
    u32 week;
    u32 hour;
    u32 minute;
    u32 enabled;                        // which of them count
};
#define RTC_ALARM_WEEK 1
#define RTC_ALARM_HOUR 2
#define RTC_ALARM_MINUTE 4

// The clock's registers, which the other processor puts in shared memory. Numbers have a decimal digit in 4 bits.
struct RTCRawDate {
    u32 year : 8;
    u32 month : 5;
    u32 : 3;
    u32 day : 6;
    u32 : 2;
    u32 week : 3;
    u32 : 5;
};
struct RTCRawTime {
    u32 hour : 6;
    u32 isAfternoon : 1;
    u32 : 1;
    u32 minute : 7;
    u32 : 1;
    u32 second : 7;
    u32 : 1;
    u32 : 8;
};
struct RTCRawStatus2 {
    u16 alarm1Mode : 4;
    u16 : 2;
    u16 isAlarm2On : 1;
    u16 isTesting : 1;
    u16 : 8;
};
struct RTCRawAlarm {
    u32 week : 3;
    u32 : 4;
    u32 hasWeek : 1;
    u32 hour : 6;
    u32 isAfternoon : 1;
    u32 hasHour : 1;
    u32 minute : 7;
    u32 hasMinute : 1;
    u32 : 8;
};
#define RTC_RAW_DATE ((RTCRawDate*)0x027FFDE8)
#define RTC_RAW_TIME ((RTCRawTime*)0x027FFDEC)
#define RTC_RAW_STATUS2 ((RTCRawStatus2*)0x027FFDEA)
#define RTC_RAW_ALARM ((RTCRawAlarm*)0x027FFDEC)
#define RTC_ALARM1_MODE_OFF 0
#define RTC_ALARM1_MODE_ALARM 4

struct RTCWork {
    volatile BOOL isBusy;
    RTCCallback callback;
    void* to[2];
    void* callbackArg;
    u32 sequence;                       // RTCSequence
    u32 step;                           // not 0: another answer is to come
    void (*alarmCallback)();
    volatile RTCResult result;          // for the functions that wait
};
CHECK_SIZEOF(RTCWork, 0x24);

extern "C" {
u16 RTCi_IsInitialized;
RTCWork RTCi_Work;

void RtcWaitBusy();
void RtcGetResultCallback(RTCResult result, void* arg);
u32 RtcBCD2HEX(u32 value);
void RtcCommonCallback(s32 tag, u32 data, BOOL error);
BOOL RtcSendPxiCommand(u32 command);
BOOL RTCi_WriteRawStatus2Async();
BOOL RTCi_ReadRawTimeAsync();
}

static inline void unlockAndCall(RTCResult result)
{
    RTCCallback callback = RTCi_Work.callback;
    if (RTCi_Work.isBusy)
        RTCi_Work.isBusy = false;
    if (callback != NULL) {
        RTCi_Work.callback = NULL;
        callback(result, RTCi_Work.callbackArg);
    }
}

static inline void readDate(RTCDate* date)
{
    date->year = RtcBCD2HEX(RTC_RAW_DATE->year);
    date->month = RtcBCD2HEX(RTC_RAW_DATE->month);
    date->day = RtcBCD2HEX(RTC_RAW_DATE->day);
    date->week = RTC_GetDayOfWeek(date);
}

static inline void readTime(RTCTime* time)
{
    time->hour = RtcBCD2HEX(RTC_RAW_TIME->hour);
    time->minute = RtcBCD2HEX(RTC_RAW_TIME->minute);
    time->second = RtcBCD2HEX(RTC_RAW_TIME->second);
}

static inline void readAlarm(RTCAlarm* alarm)
{
    alarm->week = RTC_RAW_ALARM->week;
    alarm->hour = RtcBCD2HEX(RTC_RAW_ALARM->hour);
    alarm->minute = RtcBCD2HEX(RTC_RAW_ALARM->minute);
    alarm->enabled = 0;
    if (RTC_RAW_ALARM->hasWeek)
        alarm->enabled += RTC_ALARM_WEEK;
    if (RTC_RAW_ALARM->hasHour)
        alarm->enabled += RTC_ALARM_HOUR;
    if (RTC_RAW_ALARM->hasMinute)
        alarm->enabled += RTC_ALARM_MINUTE;
}

static inline RTCResult writeStatus2()
{
    if (RTCi_WriteRawStatus2Async())
        return RTC_RESULT_SUCCESS;
    RTCi_Work.step = 0;
    return RTC_RESULT_SEND_ERROR;
}

static inline RTCResult setAlarm1Mode(u32 mode)
{
    if (RTC_RAW_STATUS2->alarm1Mode == mode)
        return RTC_RESULT_SUCCESS;
    RTCi_Work.step++;
    RTC_RAW_STATUS2->alarm1Mode = mode;
    return writeStatus2();
}

static inline RTCResult setAlarm2On(u32 isOn)
{
    if (RTC_RAW_STATUS2->isAlarm2On == isOn)
        return RTC_RESULT_SUCCESS;
    RTCi_Work.step++;
    RTC_RAW_STATUS2->isAlarm2On = isOn;
    return writeStatus2();
}

void RtcWaitBusy()
{
    while (RTCi_Work.isBusy == true) {
    }
}

void RtcGetResultCallback(RTCResult result, void* arg)
{
    RTCi_Work.result = result;
}

// 0x12345678 to 12345678; 0 when it has a digit above 9.
u32 RtcBCD2HEX(u32 value)
{
    for (s32 i = 0; i < 8; i++) {
        if ((value >> i * 4 & 0xF) >= 10)
            return 0;
    }
    u32 result = 0;
    u32 unit = 1;
    for (s32 i = 0; i < 8; i++) {
        result += (value >> i * 4 & 0xF) * unit;
        unit *= 10;
    }
    return result;
}

void RtcCommonCallback(s32 tag, u32 data, BOOL error)
{
    if (error) {
        if (RTCi_Work.step != 0)
            RTCi_Work.step = 0;
        unlockAndCall(RTC_RESULT_FATAL_ERROR);
        return;
    }
    if (RTC_PXI_ANSWER_COMMAND(data) == RTC_COMMAND_ALARM) {
        if (RTCi_Work.alarmCallback != NULL)
            RTCi_Work.alarmCallback();
        return;
    }

    RTCResult result = RTC_RESULT_SUCCESS;
    if (RTC_PXI_ANSWER_RESULT(data) == RTC_PXI_RESULT_SUCCESS) {
        switch (RTCi_Work.sequence) {
        case RTC_SEQUENCE_GET_DATE:
            readDate((RTCDate*)RTCi_Work.to[0]);
            break;
        case RTC_SEQUENCE_GET_TIME:
            readTime((RTCTime*)RTCi_Work.to[0]);
            break;
        case RTC_SEQUENCE_GET_DATE_TIME:
            readDate((RTCDate*)RTCi_Work.to[0]);
            readTime((RTCTime*)RTCi_Work.to[1]);
            break;
        case RTC_SEQUENCE_GET_ALARM1_STATUS:
            *(u32*)RTCi_Work.to[0] = RTC_RAW_STATUS2->alarm1Mode == RTC_ALARM1_MODE_ALARM ? RTC_ALARM_ON : RTC_ALARM_OFF;
            break;
        case RTC_SEQUENCE_GET_ALARM2_STATUS:
            *(u32*)RTCi_Work.to[0] = RTC_RAW_STATUS2->isAlarm2On ? RTC_ALARM_ON : RTC_ALARM_OFF;
            break;
        case RTC_SEQUENCE_GET_ALARM:
            readAlarm((RTCAlarm*)RTCi_Work.to[0]);
            break;
        case RTC_SEQUENCE_SET_ALARM1_STATUS:
            if (RTCi_Work.step == 0) {
                u32 status = *(u32*)RTCi_Work.to[0];
                result = setAlarm1Mode(status == RTC_ALARM_ON ? RTC_ALARM1_MODE_ALARM : RTC_ALARM1_MODE_OFF);
            } else {
                RTCi_Work.step = 0;
            }
            break;
        case RTC_SEQUENCE_SET_ALARM2_STATUS:
            if (RTCi_Work.step == 0)
                result = setAlarm2On(*(u32*)RTCi_Work.to[0] == RTC_ALARM_ON);
            else
                RTCi_Work.step = 0;
            break;
        case RTC_SEQUENCE_SET_DATE:
        case RTC_SEQUENCE_SET_TIME:
        case RTC_SEQUENCE_SET_DATE_TIME:
        case RTC_SEQUENCE_SET_ALARM1:
        case RTC_SEQUENCE_SET_ALARM2:
        case RTC_SEQUENCE_13:
        case RTC_SEQUENCE_14:
        case RTC_SEQUENCE_15:
            break;
        default:
            RTCi_Work.step = 0;
            result = RTC_RESULT_INVALID_COMMAND;
            break;
        }
    } else {
        RTCi_Work.step = 0;
        switch (RTC_PXI_ANSWER_RESULT(data)) {
        case RTC_PXI_RESULT_INVALID_COMMAND:
            result = RTC_RESULT_INVALID_COMMAND;
            break;
        case RTC_PXI_RESULT_ILLEGAL_STATUS:
            result = RTC_RESULT_ILLEGAL_STATUS;
            break;
        case RTC_PXI_RESULT_BUSY:
            result = RTC_RESULT_BUSY;
            break;
        case RTC_PXI_RESULT_FATAL_ERROR:
        default:
            result = RTC_RESULT_FATAL_ERROR;
            break;
        }
    }
    if (RTCi_Work.step == 0)
        unlockAndCall(result);
}

RTCResult RTC_GetTime(RTCTime* time)
{
    RTCi_Work.result = RTC_GetTimeAsync(time, RtcGetResultCallback, NULL);
    if (RTCi_Work.result == RTC_RESULT_SUCCESS)
        RtcWaitBusy();
    return RTCi_Work.result;
}

RTCResult RTC_GetTimeAsync(RTCTime* time, RTCCallback callback, void* arg)
{
    u32 irq = OS_DisableInterrupts();
    if (RTCi_Work.isBusy) {
        OS_RestoreInterrupts(irq);
        return RTC_RESULT_BUSY;
    }
    RTCi_Work.isBusy = true;
    OS_RestoreInterrupts(irq);

    RTCi_Work.sequence = RTC_SEQUENCE_GET_TIME;
    RTCi_Work.step = 0;
    RTCi_Work.to[0] = time;
    RTCi_Work.callback = callback;
    RTCi_Work.callbackArg = arg;
    return RTCi_ReadRawTimeAsync() ? RTC_RESULT_SUCCESS : RTC_RESULT_SEND_ERROR;
}

void RTC_Init()
{
    if (RTCi_IsInitialized)
        return;
    RTCi_IsInitialized = true;
    RTCi_Work.isBusy = false;
    RTCi_Work.callback = NULL;
    RTCi_Work.alarmCallback = NULL;
    RTCi_Work.to[0] = NULL;
    RTCi_Work.to[1] = NULL;
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_RTC, MI_PROCESSOR_ARM7)) {
    }
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_RTC, RtcCommonCallback);
}

BOOL RtcSendPxiCommand(u32 command)
{
    return PXI_SendWordByFifo(PXI_FIFO_TAG_RTC, RTC_PXI_COMMAND(command), false) >= 0;
}

BOOL RTCi_WriteRawStatus2Async()
{
    return RtcSendPxiCommand(RTC_COMMAND_WRITE_STATUS2);
}

BOOL RTCi_ReadRawTimeAsync()
{
    return RtcSendPxiCommand(RTC_COMMAND_READ_TIME);
}

// Zeller's formula: the year begins in March.
u32 RTC_GetDayOfWeek(const RTCDate* date)
{
    s32 year = 2000 + date->year;
    s32 month = date->month - 2;
    s32 day = date->day;
    if (month < 1) {
        month += 12;
        year--;
    }
    s32 century = year / 100;
    year %= 100;
    return (day + (26 * month - 2) / 10 + year + year / 4 + century / 4 + 5 * century) % 7;
}
