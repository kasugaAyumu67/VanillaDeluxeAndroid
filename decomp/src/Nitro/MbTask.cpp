// Download play: the parts of a program that are kept in memory, and the thread that reads more of them from the card.
#include "Nitro/MbInternal.hpp"

extern "C" {

BOOL MBi_ReadFromCache(MBiCache* cache, u32 offset, void* to, u32 size)
{
    BOOL found = false;
    MBiCacheEntry* entry = cache->entries;
    MBiCacheEntry* end = cache->entries + MB_CACHE_ENTRY_COUNT;
    u32 state = OS_DisableInterrupts();
    for (; entry < end; entry++) {
        if (entry->state < MB_CACHE_READY)
            continue;
        s32 start = offset - entry->offset;
        if (start >= 0 && start + size <= entry->size) {
            MI_CpuCopy8(entry->data + start, to, size);
            cache->wait = 0;
            found = true;
            break;
        }
    }
    OS_RestoreInterrupts(state);
    return found;
}

void MBi_AttachCacheBuffer(MBiCache* cache, u32 offset, u32 size, void* data, u32 cacheState)
{
    u32 state = OS_DisableInterrupts();
    MBiCacheEntry* entry = cache->entries;
    for (;; entry++) {
        if (entry >= cache->entries + MB_CACHE_ENTRY_COUNT)
            OS_Terminate();
        if (entry->state == MB_CACHE_EMPTY)
            break;
    }
    entry->offset = offset;
    entry->size = size;
    entry->data = (u8*)data;
    entry->state = cacheState;
    OS_RestoreInterrupts(state);
}

void MBi_InitCache(MBiCache* cache)
{
    MI_CpuClear8(cache, sizeof(MBiCache));
}

// The thread ends after all other tasks, then it calls the function.
void MBi_EndTaskThread(MBiTaskFunction callback)
{
    u32 state = OS_DisableInterrupts();
    if (MBi_IsTaskAvailable())
        MBi_SetTask(&MBi_TaskThreadWork->endTask, NULL, callback, 0);
    OS_RestoreInterrupts(state);
}

void MBi_SetTask(MBiTask* task, MBiTaskFunction function, MBiTaskFunction callback, u32 priority)
{
    MBiTaskThread* work = MBi_TaskThreadWork;
    if (!MBi_IsTaskAvailable())
        OS_Terminate();
    if (task->isBusy)
        OS_Terminate();

    if (priority > OS_THREAD_PRIORITY_MAX) {
        u32 current = OS_GetThreadPriority(&work->thread);
        if (priority == MB_TASK_PRIORITY_HIGHER)
            priority = current > 0 ? current - 1 : 0;
        else if (priority == MB_TASK_PRIORITY_LOWER)
            priority = current < OS_THREAD_PRIORITY_MAX ? current + 1 : OS_THREAD_PRIORITY_MAX;
        else if (priority == MB_TASK_PRIORITY_SAME)
            priority = current;
        else
            priority = OS_THREAD_PRIORITY_MAX;
    }

    u32 state = OS_DisableInterrupts();
    task->isBusy = true;
    task->priority = priority;
    task->function = function;
    task->callback = callback;

    if (work->first == NULL) {
        if (task == &work->endTask)
            MBi_TaskThreadWork = NULL;
        work->first = task;
        OS_WakeupThreadDirect(&work->thread);
    } else if (task == &work->endTask) {
        MBiTask* last = work->first;
        while (last->next != NULL)
            last = last->next;
        last->next = task;
        MBi_TaskThreadWork = NULL;
    } else if (work->first->priority > priority) {
        task->next = work->first;
        work->first = task;
    } else {
        MBiTask* before = work->first;
        while (before->next != NULL && before->next->priority <= priority)
            before = before->next;
        task->next = before->next;
        before->next = task;
    }
    OS_RestoreInterrupts(state);
}

BOOL MBi_IsTaskBusy(volatile MBiTask* task)
{
    return task->isBusy != 0;
}

void MBi_InitTaskInfo(MBiTask* task)
{
    MI_CpuClear8(task, sizeof(MBiTask));
}

BOOL MBi_IsTaskAvailable()
{
    return MBi_TaskThreadWork != NULL;
}

// The stack takes what the size leaves behind the MBiTaskThread.
void MBi_InitTaskThread(void* buffer, u32 size)
{
    MBiTaskThread* work = (MBiTaskThread*)buffer;
    u32 state = OS_DisableInterrupts();
    if (MBi_TaskThreadWork == NULL) {
        u32 stackSize = (size - sizeof(MBiTaskThread)) & ~3;
        MBi_TaskThreadWork = work;
        MBi_InitTaskInfo(&work->endTask);
        work->first = NULL;
        OS_CreateThread(&work->thread, MBi_TaskThread, work, (u8*)(work + 1) + stackSize, stackSize, 0);
        OS_WakeupThreadDirect(&work->thread);
    }
    OS_RestoreInterrupts(state);
}

void MBi_TaskThread(void* arg)
{
    MBiTaskThread* work = (MBiTaskThread*)arg;
    for (;;) {
        u32 state = OS_DisableInterrupts();
        while (work->first == NULL) {
            OS_SetThreadPriority(&work->thread, 0);
            OS_SleepThread(NULL);               // MBi_SetTask wakes it up
        }
        MBiTask* task = work->first;
        work->first = task->next;
        OS_SetThreadPriority(&work->thread, task->priority);
        OS_RestoreInterrupts(state);

        if (task->function != NULL)
            task->function(task);

        state = OS_DisableInterrupts();
        MBiTaskFunction callback = task->callback;
        u32 current = OS_GetThreadPriority(&work->thread);
        u32 priority = 0;
        if (work->first != NULL)
            priority = current < work->first->priority ? work->first->priority : current;
        if (priority != current)
            OS_SetThreadPriority(&work->thread, priority);
        task->next = NULL;
        task->isBusy = false;
        if (callback != NULL)
            callback(task);
        if (task == &work->endTask)
            break;
        OS_RestoreInterrupts(state);
    }
    OS_ExitThread();
}

}
