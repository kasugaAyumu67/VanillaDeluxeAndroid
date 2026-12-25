#include "Host.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/OsInternal.hpp"
#include "Nitro/Pm.hpp"
#include "Nitro/Pxi.hpp"
#include "Runtime/Exception.hpp"
#include "Runtime/Stdio.hpp"
#include "System/App.hpp"

// In the place of what the SDK does with the ARM9's own registers: decomp/src/Nitro/{Init,OsCache,OsException,OsProtection,OsReset,
// OsSystem,Svc}.cpp and decomp/src/Runtime/Console.cpp.

#define PROCMODE_IRQ 0x12
#define STATUS_MODE_MASK 0x1F

#define PALETTES 0x05000000
#define SPRITES 0x07000000
#define SPRITE_OFF 0x200

extern "C" {
void _fp_init();
void NitroStartUp();
void NitroMain();
void PC_runInitializers(u32 module);
void OSi_CommonCallback(s32 tag, u32 data, BOOL error);
void OSi_SendToPxi(u16 command);

volatile u16 OSi_IsResetRequested;
u16 OSi_IsResetInitialized;
OSExceptionHandler OSi_UserExceptionHandler;
void* OSi_UserExceptionHandlerArg;
}

// ---------------------------------------------------------------- the start

// On the main thread's stack; the memory is as pc/host has set it up: the variables have their first values.
extern "C" void PC_start()
{
    PC_status = OS_PROCMODE_SYS;
    REG_IME = 0;
    MIi_CpuClear32(0, (void*)PALETTES, 0x400);
    MIi_CpuClear32(SPRITE_OFF, (void*)SPRITES, 0x400);
    _fp_init();
    NitroStartUp();
    PC_runInitializers(0);
    NitroMain();
    PC_stop("NitroMain came back");
}

// ---------------------------------------------------------------- the status register

static inline u32 setInterruptBits(u32 bits)
{
    u32 before = PC_status & PC_STATUS_IRQ_OFF;
    PC_status = (PC_status & ~PC_STATUS_IRQ_OFF) | (bits & PC_STATUS_IRQ_OFF);
    PC_poll();
    return before;
}

u32 OS_DisableInterrupts() { return setInterruptBits(PC_STATUS_IRQ_OFF); }
u32 OS_DisableInterrupts_IrqAndFiq() { return setInterruptBits(PC_STATUS_IRQ_OFF); }
u32 OS_EnableInterrupts() { return setInterruptBits(0); }
u32 OS_EnableInterrupts_IrqAndFiq() { return setInterruptBits(0); }
u32 OS_RestoreInterrupts(u32 state) { return setInterruptBits(state); }
u32 OS_RestoreInterrupts_IrqAndFiq(u32 state) { return setInterruptBits(state); }
u32 OS_GetProcMode() { return PC_status & STATUS_MODE_MASK; }
void OS_Halt() { PC_halt(); }
BOOL OS_IsRunOnEmulator() { return false; }
void OS_SpinWait(u32 cycles) { PC_wait(cycles); }
void SVC_WaitByLoop(u32 count) { PC_wait(count * 4); }

void SVC_CpuClear(const void* from, void* to, u32 control)
{
    bool isFill = control & 1 << 24;
    bool isWords = control & 1 << 26;
    u32 size = (control & 0x1FFFFF) * (isWords ? 4 : 2);
    if (isFill && isWords)
        MIi_CpuClear32(*(const u32*)from, to, size);
    else if (isFill)
        MIi_CpuClear16(*(const u16*)from, to, size);
    else if (isWords)
        MIi_CpuCopy32(from, to, size);
    else
        MIi_CpuCopy16(from, to, size);
}

// ---------------------------------------------------------------- interrupts

// Takes the one with the lowest number. -1 when there is none.
static s32 takeIrq()
{
    if (!(REG_IME & 1))
        return -1;
    u32 requests = REG_IE & REG_IF & OS_IE_ALL;
    if (requests == 0)
        return -1;
    s32 irq = __builtin_ctz(requests);
    REG_IF = 1 << irq;
    return irq;
}

// What the BIOS, OS_IrqHandler and OS_IrqHandler_ThreadSwitch do. It goes on in another thread when a handler has woken one
// that is more important, and comes back here when the first has its turn again.
void PC_takeInterrupts()
{
    u32 before = PC_status;
    if (before & PC_STATUS_IRQ_OFF)
        return;
    PC_status = PROCMODE_IRQ | PC_STATUS_IRQ_OFF;
    s32 irq;
    while ((irq = takeIrq()) >= 0)
        OS_IrqTable[irq]();

    if (OSi_IrqThreadQueue.head != NULL) {
        for (OSThread* thread = OSi_IrqThreadQueue.head; thread != NULL;) {
            OSThread* next = thread->link.next;
            thread->state = OS_THREAD_STATE_READY;
            thread->queue = NULL;
            thread->link.prev = thread->link.next = NULL;
            thread = next;
        }
        OS_InitThreadQueue(&OSi_IrqThreadQueue);
        OSi_ThreadInfo.isNeedRescheduling = true;
    }
    PC_status = OS_PROCMODE_SYS | PC_STATUS_IRQ_OFF;
    if (OSi_ThreadInfo.isNeedRescheduling) {
        OSi_ThreadInfo.isNeedRescheduling = false;
        OS_RescheduleThread();
    }
    PC_status = before;
}

// ---------------------------------------------------------------- stacks
// The compiler for the PC needs more room than the DS's stacks have, so each thread gets one of these. They are below 4 GB.

#define STACK_COUNT 32
#define STACK_SIZE 0x40000

extern "C" {
void PC_startThread(void*);
u8 PC_stacks[STACK_COUNT][STACK_SIZE] __attribute__((section(".stacks"), aligned(4096)));
u8 PC_scratch[0x80000] __attribute__((section(".stacks"), aligned(4096)));
OSContext* PC_stackOwners[STACK_COUNT];             // the first is the main thread's
}

static u32 takeStack(OSContext* context)
{
    s32 free = -1;
    for (s32 i = STACK_COUNT - 1; i > 0; i--) {
        if (PC_stackOwners[i] == context)
            return (u32)PC_stacks[i + 1];
        if (PC_stackOwners[i] == NULL)
            free = i;
    }
    if (free < 0)
        PC_stop("too many threads");
    PC_stackOwners[free] = context;
    return (u32)PC_stacks[free + 1];
}

void PC_releaseStack(void* context)
{
    for (s32 i = 1; i < STACK_COUNT; i++) {
        if (PC_stackOwners[i] == context)
            PC_stackOwners[i] = NULL;
    }
}

void OS_InitContext(OSContext* context, void (*entry)(void*), void*)
{
    for (s32 i = 0; i < 13; i++)
        context->r[i] = 0;
    context->r[1] = (u32)entry;
    context->cpsr = OS_PROCMODE_SYS;
    context->sp = takeStack(context) - 16;
    context->lr = 0;
    context->pcPlus4 = (u32)PC_startThread;
}

// ---------------------------------------------------------------- caches, protection unit, exceptions: the PC has its own

void DC_InvalidateAll() {}
void DC_StoreAll() {}
void DC_FlushAll() {}
void DC_InvalidateRange(void*, u32) {}
void DC_StoreRange(const void*, u32) {}
void DC_FlushRange(const void*, u32) {}
void DC_WaitWriteBufferEmpty() {}
void IC_InvalidateAll() {}
void IC_InvalidateRange(void*, u32) {}

u32 OS_GetDTCMAddress() { return 0x027E0000; }
void OS_EnableProtectionUnit() {}
void OS_DisableProtectionUnit() {}
void OS_SetProtectionRegion1(u32) {}
void OS_SetProtectionRegion2(u32) {}
void OSi_KeepSymbol(const void*) {}
extern "C" void INITi_AutoloadDone() {}

void OS_InitException() { OSi_UserExceptionHandler = NULL; }

void OS_SetUserExceptionHandler(OSExceptionHandler handler, void* arg)
{
    OSi_UserExceptionHandler = handler;
    OSi_UserExceptionHandlerArg = arg;
}

// ---------------------------------------------------------------- a new start

void OS_InitReset() { OSi_IsResetInitialized = true; }
void OS_ResetSystem(u32 parameter) { PC_reset(parameter); }

void App::terminateWithContext() { PC_stop("the game has stopped itself"); }

// ---------------------------------------------------------------- the compiler's library

extern "C" {
void _ExitProcess() { PC_stop("the program is over"); }
void __TransferControl(void*, void*, const u8*) { PC_stop("an exception was thrown"); }
extern const u32 __exception_table_start__[1] = { 0 };
extern const StaticInitializer staticInitializers[1] = { NULL };
void __cxa_pure_virtual() { PC_stop("a function without a body was called"); }

s32 __close_console(u32) { return 0; }

s32 __write_console(u32, char* buffer, u32* size, void*)
{
    char line[256];
    u32 count = *size < sizeof(line) - 1 ? *size : sizeof(line) - 1;
    for (u32 i = 0; i < count; i++)
        line[i] = buffer[i];
    line[count] = 0;
    PC_log(line);
    return 0;
}

s32 __read_console(u32, char*, u32* size, void*)
{
    *size = 0;
    return 0;
}

#ifdef __wasm__
// No rep movsb on wasm: a byte loop. optnone keeps the optimiser from turning it back into a call of memcpy.
__attribute__((optnone, noinline)) static void copyBytes(void* to, const void* from, u32 size)
{
    u8* d = (u8*)to;
    const u8* s = (const u8*)from;
    while (size--)
        *d++ = *s++;
}
void* memcpy(void* to, const void* from, u32 size)
{
    copyBytes(to, from, size);
    return to;
}
#else
void* memcpy(void* to, const void* from, u32 size)
{
    void* start = to;
    asm volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(size) : : "memory");
    return start;
}
#endif

void* memmove(void* to, const void* from, u32 size)
{
    if ((u32)to - (u32)from >= size)
        return memcpy(to, from, size);
    for (u32 i = size; i-- > 0;)
        ((u8*)to)[i] = ((const u8*)from)[i];
    return to;
}
}
