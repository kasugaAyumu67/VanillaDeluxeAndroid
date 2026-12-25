#include "System/Heap.hpp"

extern "C" {
void* malloc(u32 size);
void free(void* block);
}

void operator delete[](void* block) throw()
{
    free(block);
}

void operator delete(void* block) throw()
{
    free(block);
}

void* operator new[](__SIZE_TYPE__ size)
{
    return malloc(size);
}

void* operator new(__SIZE_TYPE__ size)
{
    return malloc(size);
}

void free(void* block)
{
    Memory::deallocate(Memory::currentHeapPtr, block);
}

void* malloc(u32 size)
{
    return Memory::allocate(Memory::currentHeapPtr, size);
}
