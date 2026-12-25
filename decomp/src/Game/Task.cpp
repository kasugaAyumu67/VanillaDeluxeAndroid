#include "Game/Task.hpp"

bool Game::taskRunning;
Heap* Game::taskHeap;
void* Game::taskStack;
OSThread Game::taskThread;

#define STACK_WARNING_OFFSET 0x400

bool Game::taskCleanup()
{
    if (!taskRunning)
        return true;
    if (!OS_IsThreadTerminated(&taskThread))
        return false;
    if (taskStack != NULL) {
        Memory::deallocate(taskHeap, taskStack);
        taskStack = NULL;
    }
    taskRunning = false;
    return true;
}

bool Game::runTask(void (*function)(void*), void* arg, u32 priority, void* stack, u32 stackSize)
{
    if (taskRunning) {
        function(arg);
        return true;
    }
    taskRunning = true;
    if (stack == NULL) {
        taskHeap = Memory::gameHeapPtr;
        stack = Memory::allocate(taskHeap, stackSize, -4);
        taskStack = stack;
    }
    OS_CreateThread(&taskThread, function, arg, (u8*)stack + stackSize, stackSize, priority);
    OS_SetThreadStackWarningOffset(&taskThread, STACK_WARNING_OFFSET);
    Memory::setThreadHeap(&taskThread, Memory::currentHeapPtr);
    OS_WakeupThreadDirect(&taskThread);
    return false;
}
