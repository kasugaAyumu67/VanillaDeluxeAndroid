#include "Nitro/Ctrdg.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Pm.hpp"
#include "Nitro/Spi.hpp"

enum PMCommand {
    PM_COMMAND_SLEEP_START = 0x60,
    PM_COMMAND_SLEEP,
    PM_COMMAND_SLEEP_END,               // only comes
    PM_COMMAND_UTILITY,
    PM_COMMAND_WRITE_REGISTER,
    PM_COMMAND_READ_REGISTER,
    PM_COMMAND_LED_STATUS = 0x67,
    PM_COMMAND_REGISTER = 0x70          // only comes: the first register's content, then the others'
};

enum PMUtility {
    PM_UTILITY_NONE,
    PM_UTILITY_LED_ON,
    PM_UTILITY_LED_BLINK_FAST,
    PM_UTILITY_LED_BLINK_SLOW,
    PM_UTILITY_BACKLIGHT_BOTTOM_ON,
    PM_UTILITY_BACKLIGHT_BOTTOM_OFF,
    PM_UTILITY_BACKLIGHT_TOP_ON,
    PM_UTILITY_BACKLIGHT_TOP_OFF,
    PM_UTILITY_BACKLIGHTS_ON,
    PM_UTILITY_BACKLIGHTS_OFF,
    PM_UTILITY_POWER_OFF = 14
};

enum PMLED { PM_LED_NONE, PM_LED_ON, PM_LED_BLINK_SLOW, PM_LED_BLINK_FAST };

// The registers of the chip.
enum PMRegister { PM_REGISTER_CONTROL, PM_REGISTER_BATTERY, PM_REGISTER_AMP, PM_REGISTER_AMP_GAIN, PM_REGISTER_COUNT = 5 };
#define PM_CONTROL_BACKLIGHT_BOTTOM 4
#define PM_CONTROL_BACKLIGHT_TOP 8

#define PM_TRIGGER_BACKLIGHT_TOP 0x20       // what is on after the sleep
#define PM_TRIGGER_BACKLIGHT_BOTTOM 0x40

#define POWCNT_LCD_ON 1
#define DISPCNT_DISPLAY_MODE 0x30000
#define DISPCNT_DB_DISPLAY_ON 0x10000
#define LCD_POWER_WAIT 7                    // frames from off to on
#define WAKE_UP_CYCLES 0x332340             // 0.1 seconds

struct PMRegisterRead {
    u16 isDone;
    u16* to;
};

struct PMWork {
    volatile BOOL isBusy;
    PMCallback callback;
    void* callbackArg;
    u32* ledStatus;
    OSMutex mutex;
    PMRegisterRead reads[PM_REGISTER_COUNT];
};
CHECK_SIZEOF(PMWork, 0x50);

extern "C" {
u16 PMi_IsInitialized;
volatile BOOL PMi_IsSleepAllowed;
volatile BOOL PMi_IsSleepOver;
PMSleepCallbackInfo* PMi_PreSleepCallbacks;
u32 PMi_LCDPowerOffTime;
PMSleepCallbackInfo* PMi_PostSleepCallbacks;
PMWork PMi_Work;

void PMi_ExecuteList(PMSleepCallbackInfo* list);
void PMi_DeleteList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info);
void PMi_AppendList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info);
void PMi_PrependList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info);
BOOL PMi_SetLCDPower(PMLCDPower state, PMLED led, BOOL now, BOOL isSync);
void PMi_SendPxiData(u32 word);
u32 PM_ForceToPowerOffAsync(PMCallback callback, void* arg);
u32 PM_SetBackLightAsync(PMLCDTarget target, PMBackLightSwitch state, PMCallback callback, void* arg);
u32 PMi_SetLED(PMLED led);
u32 PMi_SetLEDAsync(PMLED led, PMCallback callback, void* arg);
u32 PMi_WriteRegister(u16 number, u16 value);
u32 PMi_WriteRegisterAsync(u16 number, u16 value, PMCallback callback, void* arg);
u32 PMi_ReadRegister(u16 number, u16* to);
u32 PMi_ReadRegisterAsync(u16 number, u16* to, PMCallback callback, void* arg);
u32 PM_SendUtilityCommandAsync(u32 utility, PMCallback callback, void* arg);
u32 PMi_SendSleepStart(u16 triggers, u16 keys);
void PMi_CommonCallback(s32 tag, u32 data, BOOL error);
void PMi_CallCallbackAndUnlock(u32 result);
void PMi_DummyCallback_2(u32 result, void* arg);
void PMi_WaitBusy();
BOOL PMi_Lock();
}

// ---------------------------------------------------------------- what is called before and after the console sleeps

void PM_DeletePostSleepCallback(PMSleepCallbackInfo* info)
{
    PMi_DeleteList(&PMi_PostSleepCallbacks, info);
}

void PM_DeletePreSleepCallback(PMSleepCallbackInfo* info)
{
    PMi_DeleteList(&PMi_PreSleepCallbacks, info);
}

void PM_AppendPostSleepCallback(PMSleepCallbackInfo* info)
{
    PMi_AppendList(&PMi_PostSleepCallbacks, info);
}

void PM_PrependPreSleepCallback(PMSleepCallbackInfo* info)
{
    PMi_PrependList(&PMi_PreSleepCallbacks, info);
}

void PMi_ExecuteList(PMSleepCallbackInfo* list)
{
    for (PMSleepCallbackInfo* info = list; info != NULL; info = info->next)
        info->function(info->arg);
}

void PMi_DeleteList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info)
{
    if (list == NULL)
        return;
    PMSleepCallbackInfo* previous = *list;
    for (PMSleepCallbackInfo* i = *list; i != NULL; i = i->next) {
        if (i == info) {
            if (i == previous)
                *list = i->next;
            else
                previous->next = i->next;
            return;
        }
        previous = i;
    }
}

void PMi_AppendList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info)
{
    if (list == NULL)
        return;
    PMSleepCallbackInfo* last = *list;
    if (last == NULL) {
        info->next = NULL;
        *list = info;
        return;
    }
    while (last->next != NULL)
        last = last->next;
    info->next = NULL;
    last->next = info;
}

void PMi_PrependList(PMSleepCallbackInfo** list, PMSleepCallbackInfo* info)
{
    if (list == NULL)
        return;
    info->next = *list;
    *list = info;
}

// ---------------------------------------------------------------- the screens

PMLCDPower PM_GetLCDPower()
{
    return REG_POWCNT1 & POWCNT_LCD_ON ? PM_LCD_POWER_ON : PM_LCD_POWER_OFF;
}

BOOL PM_SetLCDPower(PMLCDPower state)
{
    return PMi_SetLCDPower(state == PM_LCD_POWER_ON ? PM_LCD_POWER_ON : PM_LCD_POWER_OFF, PM_LED_NONE, false, true);
}

BOOL PMi_SetLCDPower(PMLCDPower state, PMLED led, BOOL now, BOOL isSync)
{
    switch (state) {
    case PM_LCD_POWER_ON:
        if (!now && OS_GetVBlankCount() - PMi_LCDPowerOffTime <= LCD_POWER_WAIT)
            return false;
        if (led != PM_LED_NONE) {
            if (isSync)
                PMi_SetLED(led);
            else
                PMi_SetLEDAsync(led, NULL, NULL);
        }
        REG_POWCNT1 |= POWCNT_LCD_ON;
        break;
    case PM_LCD_POWER_OFF:
        REG_POWCNT1 &= ~POWCNT_LCD_ON;
        PMi_LCDPowerOffTime = OS_GetVBlankCount();
        if (led != PM_LED_NONE) {
            if (isSync)
                PMi_SetLED(led);
            else
                PMi_SetLEDAsync(led, NULL, NULL);
        }
        break;
    }
    return true;
}

static inline void waitForVBlank()
{
    u32 count = OS_GetVBlankCount();
    while (count == OS_GetVBlankCount()) {
    }
}

// Returns when a trigger has come. logic and keys: the buttons that wake it, and whether all are needed.
void PM_GoSleepMode(u32 triggers, u32 logic, u16 keys)
{
    BOOL isCardGone = false;
    PMi_ExecuteList(PMi_PreSleepCallbacks);

    u16 ime = REG_IME;
    OS_DisableIrq();
    u32 irq = OS_DisableInterrupts();
    u32 irqMask = OS_DisableIrqMask(OS_IE_ALL);
    OS_SetIrqMask(OS_IE_FIFO_RECV);
    OS_RestoreInterrupts(irq);
    OS_EnableIrq();

    if ((triggers & PM_TRIGGER_CARD) && OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT)
        triggers &= ~PM_TRIGGER_CARD;
    if ((triggers & PM_TRIGGER_CARTRIDGE) && !CTRDG_IsExisting())
        triggers &= ~PM_TRIGGER_CARTRIDGE;

    u32 displayControl = REG_DISPCNT;
    u32 displayControlSub = REG_DB_DISPCNT;
    PMLCDPower lcdPower = PM_GetLCDPower();
    PMBackLightSwitch top;
    PMBackLightSwitch bottom;
    PM_GetBackLight(&top, &bottom);
    PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF);
    waitForVBlank();
    u32 count = OS_GetVBlankCount();
    REG_DISPCNT &= ~DISPCNT_DISPLAY_MODE;
    REG_DB_DISPCNT &= ~DISPCNT_DB_DISPLAY_ON;
    while (count == OS_GetVBlankCount()) {
    }
    waitForVBlank();

    u16 sleepTriggers = triggers | top << 5 | bottom << 6;
    while (PMi_SendSleepStart(sleepTriggers, logic | keys) != PM_SUCCESS) {
    }
    OS_Halt();
    OS_SpinWait(WAKE_UP_CYCLES);

    if ((triggers & PM_TRIGGER_CARD) && (REG_IF & OS_IE_CARD_IREQ))
        isCardGone = true;
    if (!isCardGone) {
        if (lcdPower == PM_LCD_POWER_ON)
            PMi_SetLCDPower(PM_LCD_POWER_ON, PM_LED_ON, true, false);
        else
            PMi_SetLED(PM_LED_ON);
        REG_DISPCNT = displayControl;
        REG_DB_DISPCNT = displayControlSub;
    }

    OS_DisableInterrupts();
    OS_SetIrqMask(irqMask);
    OS_RestoreInterrupts(irq);
    REG_IME = ime;
    if (isCardGone)
        PM_ForceToPowerOff();
    PMi_ExecuteList(PMi_PostSleepCallbacks);
}

// ---------------------------------------------------------------- requests to the other processor

void PMi_SendPxiData(u32 word)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_PM, word, false) != PXI_FIFO_SUCCESS) {
    }
}

u32 PM_GetBackLight(PMBackLightSwitch* top, PMBackLightSwitch* bottom)
{
    u16 control;
    u32 result = PMi_ReadRegister(PM_REGISTER_CONTROL, &control);
    if (result == PM_SUCCESS) {
        if (top != NULL)
            *top = control & PM_CONTROL_BACKLIGHT_TOP ? PM_BACKLIGHT_ON : PM_BACKLIGHT_OFF;
        if (bottom != NULL)
            *bottom = control & PM_CONTROL_BACKLIGHT_BOTTOM ? PM_BACKLIGHT_ON : PM_BACKLIGHT_OFF;
    }
    return result;
}

u32 PM_SetAmpGain(u32 gain)
{
    return PMi_WriteRegister(PM_REGISTER_AMP_GAIN, gain);
}

u32 PM_SetAmp(BOOL isOn)
{
    return PMi_WriteRegister(PM_REGISTER_AMP, isOn);
}

u32 PM_ForceToPowerOff()
{
    u32 result;
    u32 sent = PM_ForceToPowerOffAsync(PMi_DummyCallback_2, &result);
    if (sent != PM_SUCCESS)
        return sent;
    PMi_WaitBusy();
    return result;
}

u32 PM_ForceToPowerOffAsync(PMCallback callback, void* arg)
{
    return PM_SendUtilityCommandAsync(PM_UTILITY_POWER_OFF, callback, arg);
}

u32 PM_SetBackLight(PMLCDTarget target, PMBackLightSwitch state)
{
    u32 result;
    u32 sent = PM_SetBackLightAsync(target, state, PMi_DummyCallback_2, &result);
    if (sent != PM_SUCCESS)
        return sent;
    PMi_WaitBusy();
    return result;
}

u32 PM_SetBackLightAsync(PMLCDTarget target, PMBackLightSwitch state, PMCallback callback, void* arg)
{
    PMUtility utility = PM_UTILITY_NONE;
    switch (target) {
    case PM_LCD_TOP:
        if (state == PM_BACKLIGHT_ON)
            utility = PM_UTILITY_BACKLIGHT_TOP_ON;
        if (state == PM_BACKLIGHT_OFF)
            utility = PM_UTILITY_BACKLIGHT_TOP_OFF;
        break;
    case PM_LCD_BOTTOM:
        if (state == PM_BACKLIGHT_ON)
            utility = PM_UTILITY_BACKLIGHT_BOTTOM_ON;
        if (state == PM_BACKLIGHT_OFF)
            utility = PM_UTILITY_BACKLIGHT_BOTTOM_OFF;
        break;
    case PM_LCD_ALL:
        if (state == PM_BACKLIGHT_ON)
            utility = PM_UTILITY_BACKLIGHTS_ON;
        if (state == PM_BACKLIGHT_OFF)
            utility = PM_UTILITY_BACKLIGHTS_OFF;
        break;
    }
    if (utility == PM_UTILITY_NONE)
        return PM_INVALID_COMMAND;
    return PM_SendUtilityCommandAsync(utility, callback, arg);
}

u32 PMi_SetLED(PMLED led)
{
    u32 result;
    u32 sent = PMi_SetLEDAsync(led, PMi_DummyCallback_2, &result);
    if (sent != PM_SUCCESS)
        return sent;
    PMi_WaitBusy();
    return result;
}

u32 PMi_SetLEDAsync(PMLED led, PMCallback callback, void* arg)
{
    PMUtility utility;
    switch (led) {
    case PM_LED_ON:
        utility = PM_UTILITY_LED_ON;
        break;
    case PM_LED_BLINK_FAST:
        utility = PM_UTILITY_LED_BLINK_FAST;
        break;
    case PM_LED_BLINK_SLOW:
        utility = PM_UTILITY_LED_BLINK_SLOW;
        break;
    default:
        utility = PM_UTILITY_NONE;
        break;
    }
    if (utility == PM_UTILITY_NONE)
        return PM_INVALID_COMMAND;
    return PM_SendUtilityCommandAsync(utility, callback, arg);
}

u32 PMi_WriteRegister(u16 number, u16 value)
{
    u32 result;
    u32 sent = PMi_WriteRegisterAsync(number, value, PMi_DummyCallback_2, &result);
    if (sent != PM_SUCCESS)
        return sent;
    PMi_WaitBusy();
    return result;
}

u32 PMi_WriteRegisterAsync(u16 number, u16 value, PMCallback callback, void* arg)
{
    if (!PMi_Lock())
        return PM_BUSY;
    PMi_Work.callback = callback;
    PMi_Work.callbackArg = arg;
    PMi_SendPxiData(SPI_PXI_START | SPI_PXI_COMMAND(PM_COMMAND_WRITE_REGISTER) | (number & 0xFF));
    PMi_SendPxiData(SPI_PXI_END | SPI_PXI_WORD(1, value));
    return PM_SUCCESS;
}

u32 PMi_ReadRegister(u16 number, u16* to)
{
    u32 result;
    u32 sent = PMi_ReadRegisterAsync(number, to, PMi_DummyCallback_2, &result);
    if (sent != PM_SUCCESS)
        return sent;
    PMi_WaitBusy();
    return result;
}

u32 PMi_ReadRegisterAsync(u16 number, u16* to, PMCallback callback, void* arg)
{
    if (!PMi_Lock())
        return PM_BUSY;
    PMi_Work.reads[number].isDone = false;
    PMi_Work.callback = callback;
    PMi_Work.callbackArg = arg;
    PMi_Work.reads[number].to = to;
    PMi_SendPxiData(SPI_PXI_START | SPI_PXI_END | SPI_PXI_COMMAND(PM_COMMAND_READ_REGISTER) | (number & 0xFF));
    return PM_SUCCESS;
}

u32 PM_SendUtilityCommandAsync(u32 utility, PMCallback callback, void* arg)
{
    if (!PMi_Lock())
        return PM_BUSY;
    PMi_Work.callback = callback;
    PMi_Work.callbackArg = arg;
    PMi_SendPxiData(SPI_PXI_START | SPI_PXI_COMMAND(PM_COMMAND_UTILITY) | (SPI_PXI_HIGH(utility) & 0xFF));
    PMi_SendPxiData(SPI_PXI_END | SPI_PXI_WORD(1, utility));
    return PM_SUCCESS;
}

u32 PMi_SendSleepStart(u16 triggers, u16 keys)
{
    if (!PMi_Lock())
        return PM_BUSY;
    PMi_IsSleepAllowed = false;
    PMi_SendPxiData(SPI_PXI_START | SPI_PXI_END | SPI_PXI_COMMAND(PM_COMMAND_SLEEP_START));
    while (!PMi_IsSleepAllowed) {
    }
    PMi_IsSleepAllowed = false;
    PMi_IsSleepOver = false;
    PMi_SetLCDPower(PM_LCD_POWER_OFF, PM_LED_BLINK_SLOW, false, false);
    PMi_SendPxiData(SPI_PXI_START | SPI_PXI_COMMAND(PM_COMMAND_SLEEP) | (triggers & 0xFF));
    PMi_SendPxiData(SPI_PXI_END | SPI_PXI_WORD(1, keys));
    return PM_SUCCESS;
}

void PMi_CommonCallback(s32 tag, u32 data, BOOL error)
{
    if (error) {
        PMi_CallCallbackAndUnlock(PM_ERROR);
        return;
    }
    u16 result = SPI_PXI_ANSWER_RESULT(data);
    u16 command = SPI_PXI_ANSWER_COMMAND(data);
    if (command >= PM_COMMAND_REGISTER && command < PM_COMMAND_REGISTER + PM_REGISTER_COUNT) {
        PMRegisterRead* read = &PMi_Work.reads[command - PM_COMMAND_REGISTER];
        if (read->to != NULL)
            *read->to = result;
        read->isDone = true;
        result = PM_SUCCESS;
    } else if (command == PM_COMMAND_SLEEP_START) {
        PMi_IsSleepAllowed = true;
    } else if (command == PM_COMMAND_SLEEP_END) {
        PMi_IsSleepOver = true;
    } else if (command == PM_COMMAND_LED_STATUS) {
        if (PMi_Work.ledStatus != NULL)
            *PMi_Work.ledStatus = result;
        result = PM_SUCCESS;
    }
    PMi_CallCallbackAndUnlock(result);
}

void PM_Init()
{
    if (PMi_IsInitialized)
        return;
    PMi_IsInitialized = true;
    PMi_Work.isBusy = false;
    PMi_Work.callback = NULL;
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_PM, MI_PROCESSOR_ARM7)) {
    }
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_PM, PMi_CommonCallback);
    for (s32 i = 0; i < PM_REGISTER_COUNT; i++)
        PMi_Work.reads[i].isDone = false;
    OS_InitMutex(&PMi_Work.mutex);
    PMi_LCDPowerOffTime = OS_GetVBlankCount();
}

void PMi_CallCallbackAndUnlock(u32 result)
{
    PMCallback callback = PMi_Work.callback;
    void* arg = PMi_Work.callbackArg;
    if (PMi_Work.isBusy)
        PMi_Work.isBusy = false;
    if (callback != NULL) {
        PMi_Work.callback = NULL;
        callback(result, arg);
    }
}

// For the functions that wait.
void PMi_DummyCallback_2(u32 result, void* arg)
{
    *(u32*)arg = result;
}

void PMi_WaitBusy()
{
    while (PMi_Work.isBusy) {
    }
}

BOOL PMi_Lock()
{
    u32 irq = OS_DisableInterrupts();
    if (PMi_Work.isBusy) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    PMi_Work.isBusy = true;
    OS_RestoreInterrupts(irq);
    return true;
}
