#include "Nitro/OsInternal.hpp"

#define OS_IRQ_STACK_TOP 0x027E3980             // the lower address
#define OS_IRQ_STACK_BOTTOM 0x027E3F80
#define OS_IRQ_STACK_CHECK_TOP (*(u32*)OS_IRQ_STACK_TOP)
#define OS_IRQ_STACK_CHECK_BOTTOM (*(u32*)(OS_IRQ_STACK_BOTTOM - 4))
#define OS_IRQ_STACK_CHECK_WARNING (*(u32*)(OS_IRQ_STACK_TOP + OSi_IrqStackWarningOffset))
#define REG_IME_WORD (*(volatile u32*)0x04000208)       // the upper half is always 0

extern "C" {
void OSi_IrqDma0();
void OSi_IrqDma1();
void OSi_IrqDma2();
void OSi_IrqDma3();
void OSi_IrqTimer0();
void OSi_IrqTimer1();
void OSi_IrqTimer2();
void OSi_IrqTimer3();

u32 OSi_IrqStackWarningOffset;

// These are in the CPU's own data memory.
OSIrqFunction OS_IrqTable[OS_IRQ_COUNT] = {
    OS_IrqDummy,                        // vertical blank
    OS_IrqDummy,                        // horizontal blank
    OS_IrqDummy,                        // the line asked for
    OSi_IrqTimer0,
    OSi_IrqTimer1,
    OSi_IrqTimer2,
    OSi_IrqTimer3,
    OS_IrqDummy,
    OSi_IrqDma0,
    OSi_IrqDma1,
    OSi_IrqDma2,
    OSi_IrqDma3,
    OS_IrqDummy,                        // buttons
    OS_IrqDummy,                        // the cartridge
    OS_IrqDummy,
    OS_IrqDummy,
    OS_IrqDummy,                        // from the other processor
    OS_IrqDummy,                        // its queue is empty
    OS_IrqDummy,                        // or ours isn't any more
    OS_IrqDummy,                        // the card
    OS_IrqDummy,
    OS_IrqDummy                         // the geometry engine's queue
};
OSIrqCallbackInfo OSi_IrqCallbackInfo[OSi_IRQ_CALLBACK_COUNT] = { { NULL, 0, NULL } };
extern const u16 OSi_IrqCallbackIrqs[OSi_IRQ_CALLBACK_COUNT] = { 8, 9, 10, 11, 3, 4, 5, 6 };
OSThreadQueue OSi_IrqThreadQueue = { NULL, NULL };
}

// Changes a register while no interrupt can come, and gives what was in it.
static inline u32 exchange(volatile u32& reg, u32 keep, u32 set)
{
    u16 before = REG_IME;
    REG_IME = 0;
    u32 value = reg;
    reg = (value & keep) | set;
    REG_IME = before;
    return value;
}

u32 OS_DisableIrqMask(u32 mask)
{
    return exchange(REG_IE, ~mask, 0);
}

u32 OS_EnableIrqMask(u32 mask)
{
    return exchange(REG_IE, 0xFFFFFFFF, mask);
}

void OS_IrqDummy()
{
}

u32 OS_ResetRequestIrqMask(u32 mask)
{
    return exchange(REG_IF, 0, mask);
}

u32 OS_SetIrqMask(u32 mask)
{
    return exchange(REG_IE, 0, mask);
}

void OSi_IrqCallback(s32 index)
{
    OSIrqCallbackInfo& info = OSi_IrqCallbackInfo[index];
    u32 mask = 1 << OSi_IrqCallbackIrqs[index];
    OSIrqCallback function = info.function;
    info.function = NULL;
    if (function != NULL)
        function(info.arg);
    OS_SetIrqCheckFlag(mask);
    if (!info.stayOn)
        OS_DisableIrqMask(mask);
}

void OSi_IrqDma0() { OSi_IrqCallback(0); }
void OSi_IrqDma1() { OSi_IrqCallback(1); }
void OSi_IrqDma2() { OSi_IrqCallback(2); }
void OSi_IrqDma3() { OSi_IrqCallback(3); }
void OSi_IrqTimer0() { OSi_IrqCallback(OSi_IRQ_CALLBACK_TIMER0); }
void OSi_IrqTimer1() { OSi_IrqCallback(OSi_IRQ_CALLBACK_TIMER0 + 1); }
void OSi_IrqTimer2() { OSi_IrqCallback(OSi_IRQ_CALLBACK_TIMER0 + 2); }
void OSi_IrqTimer3() { OSi_IrqCallback(OSi_IRQ_CALLBACK_TIMER0 + 3); }

// The entry of a DMA or a timer, whose function in the table stays OSi_IrqCallback. NULL for the others.
static inline OSIrqCallbackInfo* getCallbackInfo(s32 irq)
{
    if (irq >= OS_IRQ_DMA0 && irq <= OS_IRQ_DMA3)
        return &OSi_IrqCallbackInfo[irq - OS_IRQ_DMA0];
    if (irq >= OS_IRQ_TIMER0 && irq <= OS_IRQ_TIMER3)
        return &OSi_IrqCallbackInfo[irq - OS_IRQ_TIMER0 + OSi_IRQ_CALLBACK_TIMER0];
    return NULL;
}

// The first one's in mask.
OSIrqFunction OS_GetIrqFunction(u32 mask)
{
    for (s32 irq = 0; irq < OS_IRQ_COUNT; irq++, mask >>= 1) {
        if (mask & 1) {
            OSIrqCallbackInfo* info = getCallbackInfo(irq);
            return info != NULL ? (OSIrqFunction)info->function : OS_IrqTable[irq];
        }
    }
    return NULL;
}

void OS_SetIrqFunction(u32 mask, void (*function)())
{
    for (s32 irq = 0; irq < OS_IRQ_COUNT; irq++, mask >>= 1) {
        if (!(mask & 1))
            continue;
        OSIrqCallbackInfo* info = getCallbackInfo(irq);
        if (info == NULL) {
            OS_IrqTable[irq] = function;
        } else {
            info->function = (OSIrqCallback)function;
            info->arg = NULL;
            info->stayOn = true;
        }
    }
}

void OSi_EnterDmaCallback(u32 channel, OSIrqCallback function, void* arg)
{
    u32 mask = OS_IE_DMA(channel);
    OSi_IrqCallbackInfo[channel].function = function;
    OSi_IrqCallbackInfo[channel].arg = arg;
    OSi_IrqCallbackInfo[channel].stayOn = OS_EnableIrqMask(mask) & mask;
}

void OSi_EnterTimerCallback(u32 timer, OSIrqCallback function, void* arg)
{
    OSIrqCallbackInfo& info = OSi_IrqCallbackInfo[OSi_IRQ_CALLBACK_TIMER0 + timer];
    info.function = function;
    info.arg = arg;
    OS_EnableIrqMask(OS_IE_TIMER(timer));
    info.stayOn = true;
}

void OS_InitIrqTable()
{
    OS_InitThreadQueue(&OSi_IrqThreadQueue);
}

void OS_SetIrqStackChecker()
{
    OS_IRQ_STACK_CHECK_BOTTOM = OSi_STACK_CHECK_BOTTOM;
    OS_IRQ_STACK_CHECK_TOP = OSi_STACK_CHECK_TOP;
}

u32 OS_GetIrqStackStatus()
{
    if (OS_IRQ_STACK_CHECK_TOP != OSi_STACK_CHECK_TOP)
        return OS_STACK_OVERFLOW;
    if (OSi_IrqStackWarningOffset != 0 && OS_IRQ_STACK_CHECK_WARNING != OSi_STACK_CHECK_WARNING)
        return OS_STACK_ABOUT_TO_OVERFLOW;
    if (OS_IRQ_STACK_CHECK_BOTTOM != OSi_STACK_CHECK_BOTTOM)
        return OS_STACK_UNDERFLOW;
    return OS_STACK_NO_ERROR;
}

#ifndef NSMB_PC         // there it is in pc/game/System.cpp
// Takes the interrupt with the lowest number. -1 when there is none.
static s32 takeIrq()
{
    if (REG_IME_WORD == 0)
        return -1;
    u32 requests = REG_IE & REG_IF;
    if (requests == 0)
        return -1;
    s32 irq = 0;
    while (!(requests & 1 << irq))
        irq++;
    REG_IF = 1 << irq;
    return irq;
}

// The interrupt's function returns right into OS_IrqHandler_ThreadSwitch, with this one's return address on the stack.
// That is only assembly: it wakes the threads in OSi_IrqThreadQueue, and when another thread has its turn now, it saves the
// registers of the one that was interrupted (its own mode's stack pointer and return address, and what the BIOS put on the
// interrupt stack) and loads the other's.
__attribute__((naked)) void OS_IrqHandler()
{
    asm("push {lr}\n"
        "bl %c0\n"
        "cmp r0, #0\n"
        "poplt {pc}\n"
        "ldr r1, =OS_IrqTable\n"
        "ldr r0, [r1, r0, lsl #2]\n"
        "ldr lr, =OS_IrqHandler_ThreadSwitch\n"
        "bx r0"
        : : "i"(takeIrq));
}
#endif
