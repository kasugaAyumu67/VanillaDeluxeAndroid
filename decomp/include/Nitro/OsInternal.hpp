#pragma once

// What the parts of the operating system library share.
#include "Nitro/Os.hpp"

// ---------------------------------------------------------------- stacks

// Words at the ends of a stack, and somewhere inside for a warning: when they change, it ran over.
#define OSi_STACK_CHECK_TOP 0x7BF9DD5B
#define OSi_STACK_CHECK_BOTTOM 0xFDDB597D
#define OSi_STACK_CHECK_WARNING 0x597DFBD9

enum OSStackStatus {
    OS_STACK_NO_ERROR,
    OS_STACK_OVERFLOW,
    OS_STACK_ABOUT_TO_OVERFLOW,
    OS_STACK_UNDERFLOW
};

// ---------------------------------------------------------------- memory that nobody has yet

enum OSArenaID {
    OS_ARENA_MAIN,
    OS_ARENA_MAIN_SUBPRIV,                  // the other processor's
    OS_ARENA_MAINEX,                        // what only development units have
    OS_ARENA_ITCM,
    OS_ARENA_DTCM,
    OS_ARENA_SHARED,
    OS_ARENA_WRAM_MAIN,
    OS_ARENA_WRAM_SUBPRIV,
    OS_ARENA_MAX = 9
};

// The CPU's own data memory: variables, then this, which is the main thread's stack, then the stacks of interrupts and BIOS.
#define OS_DTCM_ARENA_START 0x027E0840
#define OS_MAIN_STACK_BOTTOM 0x027E3980

extern "C" {
void OS_InitArena();
void OS_InitArenaEx();
void* OS_GetInitArenaLo(s32 id);
void* OS_GetInitArenaHi(s32 id);
void OS_SetArenaLo(s32 id, void* address);
void OS_SetArenaHi(s32 id, void* address);

// ---------------------------------------------------------------- threads

extern OSThread OSi_IdleThread;             // the least important

s32 OSi_GetUnusedThreadId();
void OSi_InsertThreadToList(OSThread* thread);
void OSi_RemoveThreadFromList(OSThread* thread);
void OSi_InsertLinkToQueue(OSThreadQueue* queue, OSThread* thread);
OSThread* OSi_RemoveSpecifiedLinkFromQueue(OSThreadQueue* queue, OSThread* thread);
OSMutex* OSi_RemoveMutexLinkFromQueue(OSMutexQueue* queue);
void OSi_UnlockAllMutex(OSThread* thread);
void OSi_ExitThread_ArgSpecified(OSThread* thread, void* arg);
void OSi_ExitThread(void* arg);
void OSi_ExitThread_Destroy();
void OS_InitContext(OSContext* context, void (*entry)(void*), void* stack);
u32 OS_DisableScheduler();                  // how often it was before
u32 OS_EnableScheduler();
BOOL OS_SetThreadPriority(OSThread* thread, u32 priority);      // false: no such thread
u32 OS_GetThreadPriority(const OSThread* thread);
void OS_SetThreadDestructor(OSThread* thread, void (*destructor)(void* parameter));
void OS_JoinThread(OSThread* thread);       // waits for its end

// ---------------------------------------------------------------- the rest of OS_Init

u32 OS_GetConsoleType();                    // OS_CONSOLE_...
void OS_InitLock();
void OS_InitException();
void OS_InitVAlarm();
void OSi_InitVramExclusive();
void OS_InitReset();
void OSi_SetTimerReserved(s32 timer);
void OS_EnableProtectionUnit();
void OS_DisableProtectionUnit();
void OS_SetProtectionRegion1(u32 region);
void OS_SetProtectionRegion2(u32 region);
}

#define OSi_TICK_TIMER 0
#define OSi_ALARM_TIMER 1

#define OS_CONSOLE_SIZE_MASK 3
#define OS_CONSOLE_SIZE_4MB 1
#define OS_CONSOLE_DEV_CARD 0x01000000      // how the program was started
#define OS_CONSOLE_CARD 0x02000000
#define OS_CONSOLE_EMULATOR 0x10000000      // on what
#define OS_CONSOLE_DEV_KIT 0x20000000
#define OS_CONSOLE_DEBUGGER 0x40000000
#define OS_CONSOLE_RETAIL 0x80000000

// With 4 megabytes the memory after them must not be used.
inline bool OSi_HasMainEx()
{
    return OSi_MainExArenaEnabled && (OS_GetConsoleType() & OS_CONSOLE_SIZE_MASK) != OS_CONSOLE_SIZE_4MB;
}

// ---------------------------------------------------------------- the unit that says what can be done where

#define OS_PROTECTION_REGION(address, size) ((address) | (size) << 1 | 1)
#define OS_PROTECTION_128KB 0x10
#define OS_PROTECTION_4MB 0x15
