#include "Nitro/Os.hpp"

OSSwitchThreadCallback OSi_SystemSwitchCallback;

// OS_SaveContext and OS_LoadContext are only assembly: they store and load all the registers of a thread and those of the
// hardware that divides (CP_SaveContext, CP_RestoreContext). A thread that is loaded again comes out of its OS_SaveContext
// a second time, with true.

#define OS_PROCMODE_IRQ 0x12

void OS_WakeupThread(OSThreadQueue* queue)
{
    u32 state = OS_DisableInterrupts();
    if (queue->head != NULL) {
        while (queue->head != NULL) {
            OSThread* thread = OSi_RemoveLinkFromQueue(queue);
            thread->state = OS_THREAD_STATE_READY;
            thread->queue = NULL;
            thread->link.prev = thread->link.next = NULL;
        }
        OS_InitThreadQueue(queue);
        OS_RescheduleThread();
    }
    OS_RestoreInterrupts(state);
}

OSThread* OSi_RemoveLinkFromQueue(OSThreadQueue* queue)
{
    OSThread* thread = queue->head;
    if (thread != NULL) {
        OSThread* next = thread->link.next;
        queue->head = next;
        if (next != NULL) {
            next->link.prev = NULL;
        } else {
            queue->tail = NULL;
            thread->queue = NULL;
        }
    }
    return thread;
}

// Goes on with the most important thread that is ready. During an interrupt that has to wait for its end.
void OS_RescheduleThread()
{
    if (OSi_SchedulerLocks != 0)
        return;
    if (OSi_ThreadInfo.irqDepth != 0 || OS_GetProcMode() == OS_PROCMODE_IRQ) {
        OSi_ThreadInfo.isNeedRescheduling = true;
        return;
    }
    OSThread* current = *OSi_CurrentThreadPtr;
    OSThread* next = OS_SelectThread();
    if (current == next || next == NULL)
        return;
    if (current->state != OS_THREAD_STATE_TERMINATED && OS_SaveContext(&current->context))
        return;
    if (OSi_SystemSwitchCallback != NULL)
        OSi_SystemSwitchCallback(current, next);
    if (OSi_ThreadInfo.switchCallback != NULL)
        OSi_ThreadInfo.switchCallback(current, next);
    OSi_ThreadInfo.current = next;
    OS_LoadContext(&next->context);
}

OSThread* OS_SelectThread()
{
    OSThread* thread = OSi_ThreadInfo.list;
    while (thread != NULL && thread->state != OS_THREAD_STATE_READY)
        thread = thread->next;
    return thread;
}

// The least important thread, for when all others wait.
void OSi_IdleThreadProc(void*)
{
    OS_EnableInterrupts();
    while (true)
        OS_Halt();
}
