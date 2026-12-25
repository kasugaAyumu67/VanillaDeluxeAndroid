#include "Nitro/OsInternal.hpp"
#include "Nitro/Mi.hpp"
#ifdef NSMB_PC
#include "PC/Port.hpp"
#endif

#define IDLE_THREAD_STACK_SIZE 0xC8
#define SVC_STACK_SIZE 0x40             // of each thread's stack
#define OS_THREAD_INFO_POINTER (*(OSThreadInfo**)0x027FFFA0)        // for the debugger

#define PSR_IRQ_OFF 0x80
#define PSR_THUMB 0x20

extern "C" {
void* OSi_DestructorStack;              // where a thread's destructor runs; NULL: on the thread's own. Nothing sets it
u32 OSi_SchedulerLocks;
s32 OSi_LastThreadId;
OSThread** OSi_CurrentThreadPtr;
BOOL OSi_IsThreadInitialized;
OSThreadInfo OSi_ThreadInfo;
OSThread OSi_IdleThread;
OSThread OSi_LauncherThread;            // that runs NitroMain
u32 OSi_IdleThreadStack[IDLE_THREAD_STACK_SIZE / 4];
}

static inline u32& getStackTopWord(const OSThread* thread) { return *(u32*)thread->stackTop; }
static inline u32& getStackBottomWord(const OSThread* thread) { return ((u32*)thread->stackBottom)[-1]; }
static inline u32& getStackWarningWord(const OSThread* thread) { return *(u32*)(thread->stackTop + thread->stackWarningOffset); }

void* OS_GetThreadParameter(const OSThread* thread)
{
    return thread->parameter;
}

void OS_SetThreadParameter(OSThread* thread, void* parameter)
{
    thread->parameter = parameter;
}

void OS_SetThreadDestructor(OSThread* thread, void (*destructor)(void* parameter))
{
    thread->destructor = destructor;
}

u32 OS_EnableScheduler()
{
    u32 state = OS_DisableInterrupts();
    u32 before = OSi_SchedulerLocks;
    if (before != 0)
        OSi_SchedulerLocks = before - 1;
    OS_RestoreInterrupts(state);
    return before;
}

u32 OS_DisableScheduler()
{
    u32 state = OS_DisableInterrupts();
    u32 before = OSi_SchedulerLocks;
    if (before < 0xFFFFFFFF)
        OSi_SchedulerLocks = before + 1;
    OS_RestoreInterrupts(state);
    return before;
}

OSSwitchThreadCallback OS_SetSwitchThreadCallback(OSSwitchThreadCallback callback)
{
    u32 state = OS_DisableInterrupts();
    OSSwitchThreadCallback before = OSi_ThreadInfo.switchCallback;
    OSi_ThreadInfo.switchCallback = callback;
    OS_RestoreInterrupts(state);
    return before;
}

u32 OS_GetThreadPriority(const OSThread* thread)
{
    return thread->priority;
}

BOOL OS_SetThreadPriority(OSThread* thread, u32 priority)
{
    OSThread* found = OSi_ThreadInfo.list;
    OSThread* previous = NULL;
    u32 state = OS_DisableInterrupts();
    while (found != NULL && found != thread) {
        previous = found;
        found = found->next;
    }
    if (found == NULL || found == &OSi_IdleThread) {
        OS_RestoreInterrupts(state);
        return false;
    }
    if (found->priority != priority) {
        if (previous == NULL)
            OSi_ThreadInfo.list = thread->next;
        else
            previous->next = thread->next;
        thread->priority = priority;
        OSi_InsertThreadToList(thread);
        OS_RescheduleThread();
    }
    OS_RestoreInterrupts(state);
    return true;
}

void OS_SetThreadStackWarningOffset(OSThread* thread, u32 offset)
{
    thread->stackWarningOffset = offset;
    if (offset != 0)
        getStackWarningWord(thread) = OSi_STACK_CHECK_WARNING;
}

u32 OS_GetStackStatus(const OSThread* thread)
{
    if (getStackTopWord(thread) != OSi_STACK_CHECK_TOP)
        return OS_STACK_OVERFLOW;
    if (thread->stackWarningOffset != 0 && getStackWarningWord(thread) != OSi_STACK_CHECK_WARNING)
        return OS_STACK_ABOUT_TO_OVERFLOW;
    if (getStackBottomWord(thread) != OSi_STACK_CHECK_BOTTOM)
        return OS_STACK_UNDERFLOW;
    return OS_STACK_NO_ERROR;
}

void OS_WakeupThreadDirect(OSThread* thread)
{
    u32 state = OS_DisableInterrupts();
    thread->state = OS_THREAD_STATE_READY;
    OS_RescheduleThread();
    OS_RestoreInterrupts(state);
}

// The current one, until OS_WakeupThread or, without a queue, OS_WakeupThreadDirect.
void OS_SleepThread(OSThreadQueue* queue)
{
    u32 state = OS_DisableInterrupts();
    OSThread* thread = *OSi_CurrentThreadPtr;
    if (queue != NULL) {
        thread->queue = queue;
        OSi_InsertLinkToQueue(queue, thread);
    }
    thread->state = OS_THREAD_STATE_WAITING;
    OS_RescheduleThread();
    OS_RestoreInterrupts(state);
}

BOOL OS_IsThreadTerminated(const OSThread* thread)
{
    return thread->state == OS_THREAD_STATE_TERMINATED;
}

void OS_JoinThread(OSThread* thread)
{
    u32 state = OS_DisableInterrupts();
    if (thread->state != OS_THREAD_STATE_TERMINATED)
        OS_SleepThread(&thread->joinQueue);
    OS_RestoreInterrupts(state);
}

void OSi_ExitThread_Destroy()
{
    OSThread* thread = *OSi_CurrentThreadPtr;
    OS_DisableScheduler();
    OSi_UnlockAllMutex(thread);
    if (thread->queue != NULL)
        OSi_RemoveSpecifiedLinkFromQueue(thread->queue, thread);
    OSi_RemoveThreadFromList(thread);
    thread->state = OS_THREAD_STATE_TERMINATED;
    OS_WakeupThread(&thread->joinQueue);
#ifdef NSMB_PC
    PC_releaseStack(&thread->context);
#endif
    OS_EnableScheduler();
    OS_RescheduleThread();
    OS_Terminate();                     // it never has its turn again
}

void OSi_ExitThread(void* arg)
{
    OSThread* thread = *OSi_CurrentThreadPtr;
    void (*destructor)(void*) = thread->destructor;
    if (destructor != NULL) {
        thread->destructor = NULL;
        destructor(arg);
        OS_DisableInterrupts();
    }
    OSi_ExitThread_Destroy();
}

void OSi_ExitThread_ArgSpecified(OSThread* thread, void* arg)
{
    if (OSi_DestructorStack != NULL) {
        OS_InitContext(&thread->context, OSi_ExitThread, OSi_DestructorStack);
        thread->context.r[0] = (u32)arg;
        thread->context.cpsr |= PSR_IRQ_OFF;
        thread->state = OS_THREAD_STATE_READY;
        OS_LoadContext(&thread->context);
    } else {
        OSi_ExitThread(arg);
    }
}

void OS_ExitThread()
{
    OS_DisableInterrupts();
    OSi_ExitThread_ArgSpecified(OSi_ThreadInfo.current, NULL);
}

// It sleeps until OS_WakeupThreadDirect. The stack is given by its end.
void OS_CreateThread(OSThread* thread, void (*function)(void*), void* arg, void* stack, u32 stackSize, u32 priority)
{
    u32 state = OS_DisableInterrupts();
    s32 id = OSi_GetUnusedThreadId();
    thread->priority = priority;
    thread->id = id;
    thread->state = OS_THREAD_STATE_WAITING;
    thread->unk74 = 0;
    OSi_InsertThreadToList(thread);

    thread->stackBottom = (u32)stack;
    thread->stackTop = (u32)stack - stackSize;
    thread->stackWarningOffset = 0;
    getStackBottomWord(thread) = OSi_STACK_CHECK_BOTTOM;
    getStackTopWord(thread) = OSi_STACK_CHECK_TOP;
    OS_InitThreadQueue(&thread->joinQueue);
    OS_InitContext(&thread->context, function, (u32*)stack - 1);
    thread->context.r[0] = (u32)arg;
    thread->context.lr = (u32)OS_ExitThread;
    MI_CpuClear32((u32*)((u32)stack - stackSize) + 1, stackSize - 2 * sizeof(u32));

    thread->mutex = NULL;
    thread->mutexQueue.head = NULL;
    thread->mutexQueue.tail = NULL;
    OS_SetThreadDestructor(thread, NULL);
    thread->queue = NULL;
    thread->link.prev = thread->link.next = NULL;
    MI_CpuClear32(thread->specific, sizeof(thread->specific));
    thread->sleepAlarm = NULL;
    OS_RestoreInterrupts(state);
}

void OS_InitThread()
{
    if (OSi_IsThreadInitialized)
        return;
    OSi_IsThreadInitialized = true;
    OSi_CurrentThreadPtr = &OSi_ThreadInfo.current;

    OSThread& main = OSi_LauncherThread;
    main.priority = OS_THREAD_MAIN_PRIORITY;
    main.id = 0;
    main.state = OS_THREAD_STATE_READY;
    main.next = NULL;
    main.unk74 = 0;
    OSi_ThreadInfo.list = &main;
    OSi_ThreadInfo.current = &main;
    main.stackBottom = OS_MAIN_STACK_BOTTOM;
    main.stackTop = OS_DTCM_ARENA_START;
    main.stackWarningOffset = 0;
    getStackBottomWord(&main) = OSi_STACK_CHECK_BOTTOM;
    getStackTopWord(&main) = OSi_STACK_CHECK_TOP;
    OS_InitThreadQueue(&main.joinQueue);

    OSi_ThreadInfo.isNeedRescheduling = false;
    OSi_ThreadInfo.irqDepth = 0;
    OS_THREAD_INFO_POINTER = &OSi_ThreadInfo;
    OS_SetSwitchThreadCallback(NULL);
    OS_CreateThread(&OSi_IdleThread, OSi_IdleThreadProc, NULL, (u8*)OSi_IdleThreadStack + IDLE_THREAD_STACK_SIZE,
                    IDLE_THREAD_STACK_SIZE, OS_THREAD_PRIORITY_COUNT - 1);
    OSi_IdleThread.priority = OS_THREAD_PRIORITY_COUNT;         // no other one can have this
    OSi_IdleThread.state = OS_THREAD_STATE_READY;
}

void OSi_RemoveThreadFromList(OSThread* thread)
{
    OSThread* previous = NULL;
    for (OSThread* other = OSi_ThreadInfo.list; other != NULL && other != thread; other = other->next)
        previous = other;
    if (previous == NULL)
        OSi_ThreadInfo.list = thread->next;
    else
        previous->next = thread->next;
}

void OSi_InsertThreadToList(OSThread* thread)
{
    OSThread* previous = NULL;
    for (OSThread* other = OSi_ThreadInfo.list; other != NULL && other->priority < thread->priority; other = other->next)
        previous = other;
    if (previous == NULL) {
        thread->next = OSi_ThreadInfo.list;
        OSi_ThreadInfo.list = thread;
    } else {
        thread->next = previous->next;
        previous->next = thread;
    }
}

OSMutex* OSi_RemoveMutexLinkFromQueue(OSMutexQueue* queue)
{
    OSMutex* mutex = queue->head;
    if (mutex != NULL) {
        OSMutex* next = mutex->link.next;
        queue->head = next;
        if (next != NULL)
            next->link.prev = NULL;
        else
            queue->tail = NULL;
    }
    return mutex;
}

// NULL: it isn't there.
OSThread* OSi_RemoveSpecifiedLinkFromQueue(OSThreadQueue* queue, OSThread* thread)
{
    for (OSThread* other = queue->head; other != NULL; other = other->link.next) {
        if (other != thread)
            continue;
        OSThread* previous = thread->link.prev;
        OSThread* next = thread->link.next;
        if (queue->head == thread)
            queue->head = next;
        else
            previous->link.next = next;
        if (queue->tail == thread)
            queue->tail = previous;
        else
            next->link.prev = previous;
        return thread;
    }
    return NULL;
}

// By priority, after those with the same one.
void OSi_InsertLinkToQueue(OSThreadQueue* queue, OSThread* thread)
{
    OSThread* next = queue->head;
    while (next != NULL && next->priority <= thread->priority) {
        if (next == thread)
            return;
        next = next->link.next;
    }
    OSThread* previous = next != NULL ? next->link.prev : queue->tail;
    if (previous == NULL)
        queue->head = thread;
    else
        previous->link.next = thread;
    thread->link.prev = previous;
    thread->link.next = next;
    if (next != NULL)
        next->link.prev = thread;
    else
        queue->tail = thread;
}

s32 OSi_GetUnusedThreadId()
{
    return ++OSi_LastThreadId;
}

#ifndef NSMB_PC         // there it is in pc/game/System.cpp
void OS_InitContext(OSContext* context, void (*entry)(void*), void* stack)
{
    context->pcPlus4 = (u32)entry + 4;
    context->spSvc = (u32)stack;
    context->sp = (u32)stack - SVC_STACK_SIZE;
    context->cpsr = OS_PROCMODE_SYS | ((u32)entry & 1 ? PSR_THUMB : 0);
    for (s32 i = 0; i < 13; i++)
        context->r[i] = 0;
    context->lr = 0;
}
#endif
