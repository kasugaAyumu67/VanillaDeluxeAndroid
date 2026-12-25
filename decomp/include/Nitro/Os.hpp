#pragma once

// The parts of the DS SDK's operating system library the game's code uses.
#include "Types.hpp"

#include <stdarg.h>

typedef u64 OSTick;     // the CPU's clock divided by 64

struct CPContext {          // the registers of the hardware that divides and takes roots, see Cp.hpp
    u32 numerator[2];
    u32 denominator[2];
    u32 sqrtParameter[2];
    u16 divMode;
    u16 sqrtMode;
};
CHECK_SIZEOF(CPContext, 0x1C);

struct OSContext {          // what the CPU held when a thread was stopped
    u32 cpsr;
    u32 r[13];
    u32 sp;
    u32 lr;
    u32 pcPlus4;
    u32 spSvc;              // the stack pointer of the supervisor mode
    CPContext cp;
};
CHECK_SIZEOF(OSContext, 0x64);

typedef struct _OSThread OSThread;
struct OSMutex;

struct OSThreadQueue {      // threads that sleep until something happens
    OSThread* head;
    OSThread* tail;
};

struct OSThreadLink {
    OSThread* prev;
    OSThread* next;
};

struct OSMutexQueue {
    OSMutex* head;
    OSMutex* tail;
};

enum OSThreadState {
    OS_THREAD_STATE_WAITING,
    OS_THREAD_STATE_READY,
    OS_THREAD_STATE_TERMINATED
};

struct _OSThread {
    OSContext context;
    u32 state;              // OSThreadState
    struct _OSThread* next; // in the list of all, the most important first
    u32 id;
    u32 priority;           // a smaller one goes first
    u32 unk74;
    OSThreadQueue* queue;   // where it sleeps
    OSThreadLink link;      // its neighbors there
    OSMutex* mutex;         // the one it waits for
    OSMutexQueue mutexQueue;    // those it holds
    u32 stackTop;           // the lower address
    u32 stackBottom;
    u32 stackWarningOffset;
    OSThreadQueue joinQueue;    // those that wait for its end
    void* specific[3];      // for libraries; nothing sets them
    struct OSAlarm* sleepAlarm;
    void (*destructor)(void* parameter);
    void* parameter;        // the user's
    s32 systemErrno;
};
CHECK_SIZEOF(_OSThread, 0xC0);
#define OS_THREAD_PRIORITY_COUNT 32

typedef void (*OSSwitchThreadCallback)(OSThread* from, OSThread* to);

inline void OS_InitThreadQueue(OSThreadQueue* queue)
{
    queue->head = queue->tail = NULL;
}

struct OSThreadInfo {
    u16 isNeedRescheduling;
    u16 irqDepth;
    OSThread* current;
    OSThread* list;
    OSSwitchThreadCallback switchCallback;
};

struct OSMutexLink {
    OSMutex* next;
    OSMutex* prev;
};

struct OSMutex {
    OSThreadQueue queue;
    OSThread* thread;           // that holds it, count times
    s32 count;
    OSMutexLink link;
};
CHECK_SIZEOF(OSMutex, 0x18);

typedef void* OSMessage;

struct OSMessageQueue {
    OSThreadQueue senders;      // that wait for room
    OSThreadQueue receivers;    // that wait for a message
    OSMessage* messages;
    s32 capacity;
    s32 first;
    s32 count;
};
CHECK_SIZEOF(OSMessageQueue, 0x20);

struct OSOwnerInfo {            // from the console's settings
    u8 language;
    u8 favoriteColor;
    u8 birthMonth;
    u8 birthDay;
    u16 nickName[10];
    u16 nickNameLength;
    u16 comment[26];
    u16 commentLength;
};
CHECK_SIZEOF(OSOwnerInfo, 0x50);

typedef void (*OSExceptionHandler)(void* context);      // and what was set with it, which none here takes

#define OS_PROCMODE_SYS 0x1F
#define OS_LOCK_ID_ERROR (-3)
#define OS_DTCM_SIZE 0x4000
#define OS_MAIN_MEMORY 0x02000000
#define OS_MESSAGE_NOBLOCK 0
#define OS_MESSAGE_BLOCK 1
#define OS_THREAD_MAIN_PRIORITY 16
#define OS_THREAD_PRIORITY_MAX 31
#define OS_BOOT_TYPE_MULTIBOOT 2        // the program came from another console

// The CPU does 33.514 MHz; a tick is 64 of its cycles.
#define OS_SYSTEM_CLOCK 33514
#define OS_MilliSecondsToTicks(ms) (((OSTick)(OS_SYSTEM_CLOCK * (ms))) / 64)
#define OS_SecondsToTicks(s) (((OSTick)(OS_SYSTEM_CLOCK * ((s) * 1000))) / 64)
#define OS_TicksToSeconds(ticks) (((OSTick)(ticks) * 64) / (OS_SYSTEM_CLOCK * 1000))
#define OS_TicksToMicroSeconds(ticks) (((OSTick)(ticks) * (64 * 1000)) / OS_SYSTEM_CLOCK)

#define OS_IE_V_BLANK 1
#define OS_IE_H_BLANK 2
#define OS_IE_TIMER(timer) (1 << (OS_IRQ_TIMER0 + (timer)))
#define OS_IE_DMA(channel) (1 << (OS_IRQ_DMA0 + (channel)))
#define OS_IE_FIFO_RECV (1 << 18)       // words from the other processor
#define OS_IE_CARD_DATA (1 << 19)       // a page has come
#define OS_IE_CARD_IREQ (1 << 20)
#define OS_IE_GXFIFO (1 << 21)

#define OS_IRQ_TIMER0 3                 // the interrupts' numbers
#define OS_IRQ_TIMER3 6
#define OS_IRQ_DMA0 8
#define OS_IRQ_DMA3 11
#define OS_IRQ_COUNT 22
#define OS_IE_ALL ((1 << OS_IRQ_COUNT) - 1)

typedef void (*OSIrqFunction)();
typedef void (*OSIrqCallback)(void* arg);

struct OSIrqCallbackInfo {      // the end of a DMA or a timer calls it once
    OSIrqCallback function;
    u32 stayOn;                 // or the interrupt goes off with it
    void* arg;
};

#define OSi_IRQ_CALLBACK_TIMER0 4       // the four of the DMAs come first
#define OSi_IRQ_CALLBACK_COUNT 8

// In shared memory: a word that a processor swaps for its own to be alone at something.
struct OSLockWord {
    u32 lockFlag;               // 0: free
    u16 ownerID;                // OS_GetLockID
    u16 extension;
};
CHECK_SIZEOF(OSLockWord, 8);
#define OS_CARD_LOCK_WORD ((OSLockWord*)0x027FFFE0)
#define OS_CARTRIDGE_LOCK_WORD ((OSLockWord*)0x027FFFE8)
#define OS_INIT_LOCK_WORD ((OSLockWord*)0x027FFFF0)
#define OS_UNLOCK_NOT_OWNER (-2)

extern "C" {
extern OSThreadInfo OSi_ThreadInfo;
extern OSThread** OSi_CurrentThreadPtr;         // to the one in OSi_ThreadInfo
extern u32 OSi_SchedulerLocks;                  // OS_DisableScheduler: until it is 0 no other thread gets its turn
extern OSSwitchThreadCallback OSi_SystemSwitchCallback;     // goes before OSi_ThreadInfo's
extern u32 OSi_IrqStackWarningOffset;           // 0: not checked
extern volatile OSTick OSi_TickCounter;         // how often the timer ran over
extern volatile u16 OSi_IsResetRequested;      // by the other processor
extern OSIrqFunction OS_IrqTable[OS_IRQ_COUNT];
extern OSIrqCallbackInfo OSi_IrqCallbackInfo[OSi_IRQ_CALLBACK_COUNT];
extern OSThreadQueue OSi_IrqThreadQueue;        // those that sleep until an interrupt

u32 OS_DisableInterrupts();
u32 OS_RestoreInterrupts(u32 state);
u32 OS_GetProcMode();
u32 OS_RestoreInterrupts_IrqAndFiq(u32 state);
void OS_SpinWait(u32 cycles);
BOOL OS_IsRunOnEmulator();
void OSi_KeepSymbol(const void* symbol);         // does nothing
BOOL OS_SaveContext(OSContext* context);        // false, and true when OS_LoadContext goes on there
void OS_LoadContext(const OSContext* context);
OSThread* OS_SelectThread();                    // the first that is ready
void OS_RescheduleThread();
OSThread* OSi_RemoveLinkFromQueue(OSThreadQueue* queue);
void OSi_IdleThreadProc(void* arg);
u32 OS_SetIrqMask(u32 mask);                    // these give the bits before
u32 OS_ResetRequestIrqMask(u32 mask);
OSIrqFunction OS_GetIrqFunction(u32 mask);
void OS_IrqDummy();
void OS_IrqHandler();                           // jumps there when an interrupt comes
void OS_IrqHandler_ThreadSwitch();
void OSi_IrqCallback(s32 index);
void OSi_EnterDmaCallback(u32 channel, OSIrqCallback function, void* arg);
void OSi_EnterTimerCallback(u32 timer, OSIrqCallback function, void* arg);
void OS_SetIrqStackChecker();
void OSi_DoResetSystem();
void OS_Terminate();
void* OS_GetArenaLo(s32 id);
void* OS_GetArenaHi(s32 id);
void* OS_AllocFromArenaLo(s32 id, u32 size, u32 align);
void OS_InitMutex(OSMutex* mutex);
void OS_LockMutex(OSMutex* mutex);
void OS_UnlockMutex(OSMutex* mutex);
BOOL OS_TryLockMutex(OSMutex* mutex);
void OS_SetThreadParameter(OSThread* thread, void* parameter);
void* OS_GetThreadParameter(const OSThread* thread);
OSSwitchThreadCallback OS_SetSwitchThreadCallback(OSSwitchThreadCallback callback);

extern OSThread OSi_LauncherThread;
extern BOOL OSi_MainExArenaEnabled;     // on consoles with more memory (development units)

void OS_Init();
void OS_InitTick();
void OS_InitAlarm();
void OS_InitThread();
void OS_InitIrqTable();
void OS_SetUserExceptionHandler(OSExceptionHandler handler, void* arg);
u32 OS_EnableIrqMask(u32 mask);
void OS_SetIrqFunction(u32 mask, void (*function)());
u32 OS_DisableIrqMask(u32 mask);
u32 OS_EnableInterrupts();
void OS_Halt();
void OS_ResetSystem(u32 parameter);
OSTick OS_GetTick();
u32 OS_GetTickLo();
void OS_GetOwnerInfo(OSOwnerInfo* info);
void OS_GetMacAddress(u8* address);
s32 OS_GetLockID();
void OS_ReleaseLockID(u16 id);

// Between the two processors. The function runs while the word is held for it: it gives the bus to one of them.
s32 OS_LockByWord(u16 id, OSLockWord* word, void (*allocate)());        // waits until it is free
s32 OS_UnlockByWord(u16 id, OSLockWord* word, void (*free)());
s32 OS_TryLockCartridge(u16 id);                // 0, or whose it is
s32 OS_UnlockCartridge(u16 id);
s32 OS_UnLockCartridge(u16 id);
s32 OS_LockCard(u16 id);
s32 OS_UnlockCard(u16 id);
u16 OS_ReadOwnerOfLockWord(const OSLockWord* word);
void SVC_CpuClear(const void* from, void* to, u32 control);
u32 MI_SwapWord(u32 value, volatile u32* word);         // gives what was there
void SVC_WaitByLoop(u32 count);

void OS_CreateThread(OSThread* thread, void (*function)(void*), void* arg, void* stack, u32 stackSize, u32 priority);
BOOL OS_SetThreadPriority(OSThread* thread, u32 priority);           // false: no such thread
void OS_SetThreadStackWarningOffset(OSThread* thread, u32 offset);
void OS_WakeupThreadDirect(OSThread* thread);
void OS_SleepThread(OSThreadQueue* queue);
u32 OS_GetThreadPriority(const OSThread* thread);
BOOL OS_SetThreadPriority(OSThread* thread, u32 priority);
void OS_WakeupThread(OSThreadQueue* queue);
u32 OS_DisableInterrupts_IrqAndFiq();
u32 OS_EnableInterrupts_IrqAndFiq();
void OS_ExitThread();
BOOL OS_IsThreadTerminated(const OSThread* thread);
void OS_JoinThread(OSThread* thread);       // waits for its end
u32 OS_GetStackStatus(const OSThread* thread);      // 0 when it is all right
u32 OS_GetIrqStackStatus();
u32 OS_GetDTCMAddress();
s32 OS_VSNPrintf(char* dest, u32 size, const char* format, va_list args);
s32 OS_SPrintf(char* dest, const char* format, ...);

void OS_InitMessageQueue(OSMessageQueue* queue, OSMessage* messages, s32 count);
BOOL OS_SendMessage(OSMessageQueue* queue, OSMessage message, s32 flags);
BOOL OS_JamMessage(OSMessageQueue* queue, OSMessage message, s32 flags);      // before the others
BOOL OS_ReceiveMessage(OSMessageQueue* queue, OSMessage* message, s32 flags);
}

inline OSThread* OS_GetCurrentThread()
{
    return OSi_ThreadInfo.current;
}

// All interrupts at once, by the hardware's switch.
#define REG_IME (*(volatile u16*)0x04000208)
#define REG_IE (*(volatile u32*)0x04000210)     // each interrupt's switch
#define REG_IF (*(volatile u32*)0x04000214)     // those that came; written bits go off
inline void OS_DisableIrq() { REG_IME = 0; }
inline void OS_EnableIrq() { REG_IME = 1; }

// Tells those that wait for an interrupt that it came.
#define OS_IRQ_CHECK_FLAGS (*(volatile u32*)0x027E3FF8)
inline void OS_SetIrqCheckFlag(u32 mask) { OS_IRQ_CHECK_FLAGS |= mask; }

// How many frames the console has been on; the other processor counts.
inline u32 OS_GetVBlankCount()
{
    return *(volatile u32*)0x027FFC3C;
}

inline u16 OS_GetBootType()
{
    return *(volatile u16*)0x027FFC40;
}

// What the program before this one gave to OS_ResetSystem, 0 at first.
inline u32 OS_GetResetParameter()
{
    return *(volatile u32*)0x027FFC20;
}
