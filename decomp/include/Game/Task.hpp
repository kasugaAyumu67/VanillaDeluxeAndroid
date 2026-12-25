#pragma once

#include "System/Heap.hpp"

// One thread for work that goes on beside the game, such as loading files.
namespace Game {

extern bool taskRunning;
extern Heap* taskHeap;
extern void* taskStack;             // only when it was allocated here
extern OSThread taskThread;

bool taskCleanup();                 // true when no task runs any longer
// While one runs, another one's function is called at once: true, it's done. Without a stack, one is allocated.
bool runTask(void (*function)(void*), void* arg, u32 priority, void* stack, u32 stackSize);

}
