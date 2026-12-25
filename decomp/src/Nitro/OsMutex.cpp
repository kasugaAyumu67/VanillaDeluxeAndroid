#include "Nitro/OsInternal.hpp"

// One thread at a time has a mutex, and may take it several times. The thread knows all that it has.

extern "C" {
void OSi_DequeueItem(OSThread* thread, OSMutex* mutex);
void OSi_EnqueueTail(OSThread* thread, OSMutex* mutex);
}

void OSi_DequeueItem(OSThread* thread, OSMutex* mutex)
{
    OSMutex* next = mutex->link.next;
    OSMutex* previous = mutex->link.prev;
    if (next == NULL)
        thread->mutexQueue.tail = previous;
    else
        next->link.prev = previous;
    if (previous == NULL)
        thread->mutexQueue.head = next;
    else
        previous->link.next = next;
}

void OSi_EnqueueTail(OSThread* thread, OSMutex* mutex)
{
    OSMutex* previous = thread->mutexQueue.tail;
    if (previous == NULL)
        thread->mutexQueue.head = mutex;
    else
        previous->link.next = mutex;
    mutex->link.prev = previous;
    mutex->link.next = NULL;
    thread->mutexQueue.tail = mutex;
}

BOOL OS_TryLockMutex(OSMutex* mutex)
{
    u32 state = OS_DisableInterrupts();
    OSThread* thread = OSi_ThreadInfo.current;
    BOOL isLocked;
    if (mutex->thread == NULL) {
        mutex->thread = thread;
        mutex->count++;
        OSi_EnqueueTail(thread, mutex);
        isLocked = true;
    } else if (mutex->thread == thread) {
        mutex->count++;
        isLocked = true;
    } else {
        isLocked = false;
    }
    OS_RestoreInterrupts(state);
    return isLocked;
}

void OSi_UnlockAllMutex(OSThread* thread)
{
    while (thread->mutexQueue.head != NULL) {
        OSMutex* mutex = OSi_RemoveMutexLinkFromQueue(&thread->mutexQueue);
        mutex->count = 0;
        mutex->thread = NULL;
        OS_WakeupThread(&mutex->queue);
    }
}

void OS_UnlockMutex(OSMutex* mutex)
{
    u32 state = OS_DisableInterrupts();
    OSThread* thread = OSi_ThreadInfo.current;
    if (mutex->thread == thread && --mutex->count == 0) {
        OSi_DequeueItem(thread, mutex);
        mutex->thread = NULL;
        OS_WakeupThread(&mutex->queue);
    }
    OS_RestoreInterrupts(state);
}

void OS_LockMutex(OSMutex* mutex)
{
    u32 state = OS_DisableInterrupts();
    OSThread* thread = OSi_ThreadInfo.current;
    while (true) {
        if (mutex->thread == NULL) {
            mutex->thread = thread;
            mutex->count++;
            OSi_EnqueueTail(thread, mutex);
            break;
        }
        if (mutex->thread == thread) {
            mutex->count++;
            break;
        }
        thread->mutex = mutex;
        OS_SleepThread(&mutex->queue);
        thread->mutex = NULL;
    }
    OS_RestoreInterrupts(state);
}

void OS_InitMutex(OSMutex* mutex)
{
    OS_InitThreadQueue(&mutex->queue);
    mutex->thread = NULL;
    mutex->count = 0;
}
