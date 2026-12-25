#include "System/Heap.hpp"

u16 Memory::defaultHeapAllocatorFlags = 0x3;
bool Memory::rootHeapCreated;
u32 Memory::rootHeapInitialSize;
Heap* Memory::gameHeapPtr;
s32 Memory::rootHeapArenaID;
OSSwitchThreadCallback Memory::prevSwitchThreadCallback;
Heap* Memory::currentHeapPtr;
Heap* Memory::rootHeapPtr;
Memory::OnDeallocate Memory::heapDeallocationFunction;
Memory::OnAllocate Memory::heapAllocationFunction;

void Memory::deallocate(void* block)
{
    currentHeapPtr->deallocate(block);
}

void* Memory::allocate(u32 size)
{
    return currentHeapPtr->allocate(size, 4);
}

void* Memory::allocate(u32 size, s32 align)
{
    return currentHeapPtr->allocate(size, align);
}

void Memory::deallocate(void* block, Heap* heap)
{
    if (heap == NULL)
        heap = currentHeapPtr;
    heap->deallocate(block);
}

Heap* Memory::setupGameHeap(u32 size, Heap* parent)
{
    gameHeapPtr = ExpandedHeap::create(size, parent);
    return gameHeapPtr;
}

void* Memory::reallocate(Heap* heap, void* block, u32 size)
{
    return heap->reallocate(block, size) != 0 ? block : NULL;
}

u32 Memory::sizeOf(Heap* heap, void* block)
{
    return heap->sizeOf(block);
}

void Memory::deallocate(Heap* heap, void* block)
{
    heap->deallocate(block);
}

void* Memory::allocate(Heap* heap, u32 size)
{
    return heap->allocate(size, 4);
}

void* Memory::allocate(Heap* heap, u32 size, s32 align)
{
    return heap->allocate(size, align);
}

Heap* Heap::setCurrent(Heap* heap)
{
    u32 state = OS_DisableInterrupts();
    Heap* old = Memory::currentHeapPtr;
    Memory::currentHeapPtr = heap;
    OS_RestoreInterrupts(state);
    return old;
}

u32 Heap::setFlags(u32 newFlags)
{
    u32 state = OS_DisableInterrupts();
    u32 old = flags;
    if (!(newFlags & KEEP_FLAGS))
        flags = newFlags;
    OS_RestoreInterrupts(state);
    return old;
}

u32 FrameHeap::vResizeToFit()
{
    u32 size = NNS_FndAdjustFrmHeap(allocator);
    if (size == 0)
        return 0;
    u32 whole = size + ((u8*)heapStart - (u8*)this);
    if ((s32)parentHeap->reallocate(this, whole) < 0)
        return 0;
    heapSize = size;
    return whole;
}

u32 ExpandedHeap::vResizeToFit()
{
    return 0;
}

u32 Heap::resizeToFit()
{
    lockMutex();
    u32 size = vResizeToFit();
    if (size == 0 && flags & STOP_WHEN_FULL)
        OS_Terminate();
    unlockMutex();
    return size;
}

u16 FrameHeap::vGetGroupID()
{
    return 0;
}

u16 ExpandedHeap::vGetGroupID()
{
    return NNS_FndGetGroupIDForExpHeap(allocator);
}

u16 FrameHeap::vSetGroupID(u16 id)
{
    return 0;
}

u16 ExpandedHeap::vSetGroupID(u16 id)
{
    return NNS_FndSetGroupIDForExpHeap(allocator, id);
}

u16 Heap::setGroupID(u16 id)
{
    lockMutex();
    u16 old = vSetGroupID(id);
    unlockMutex();
    return old;
}

u32 FrameHeap::vSizeOf(void* block)
{
    return 0xFFFFFFFF;
}

u32 ExpandedHeap::vSizeOf(void* block)
{
    return NNS_FndGetSizeForMBlockExpHeap(block);
}

u32 Heap::sizeOf(void* block)
{
    lockMutex();
    u32 size = vSizeOf(block);
    unlockMutex();
    return size;
}

void FrameHeap::vDeallocateAll()
{
    NNS_FndFreeToFrmHeap(allocator, NNS_FND_FRMHEAP_FREE_ALL);
}

void ExpandedHeap::vDeallocateAll()
{
    NNS_FndVisitAllocatedForExpHeap(allocator, invokeDeallocate, 0);
}

void ExpandedHeap::invokeDeallocate(void* block, NNSFndHeapHandle heap, u32 param)
{
    NNS_FndFreeToExpHeap(heap, block);
}

void FrameHeap::vDeallocate(void* block)
{
    if (block == NULL)
        return;
    OS_Terminate();
}

void ExpandedHeap::vDeallocate(void* block)
{
    if (block == NULL)
        return;
    NNS_FndFreeToExpHeap(allocator, block);
}

void Heap::deallocate(void* block)
{
    if (block == NULL)
        return;
    lockMutex();
    Memory::OnDeallocate call = Memory::heapDeallocationFunction;
    if (call != NULL && flags & CALL_ON_DEALLOCATE)
        call(this, block);
    vDeallocate(block);
    unlockMutex();
}

u32 FrameHeap::vReallocate(void* block, u32 size)
{
    return NNS_FndResizeForMBlockFrmHeap(allocator, block, size);
}

u32 ExpandedHeap::vReallocate(void* block, u32 size)
{
    return NNS_FndResizeForMBlockExpHeap(allocator, block, size);
}

u32 Heap::reallocate(void* block, u32 size)
{
    lockMutex();
    u32 newSize = vReallocate(block, size);
    unlockMutex();
    return newSize;
}

u32 FrameHeap::vMemoryLeft()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, 4);
}

u32 ExpandedHeap::vMemoryLeft()
{
    return NNS_FndGetTotalFreeSizeForExpHeap(allocator);
}

u32 FrameHeap::vMaxAllocatableSize(s32 align)
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, align);
}

u32 ExpandedHeap::vMaxAllocatableSize(s32 align)
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, align);
}

u32 Heap::maxAllocatableSize(s32 align)
{
    lockMutex();
    u32 size = vMaxAllocatableSize(align);
    unlockMutex();
    return size;
}

u32 FrameHeap::vMaxAllocatableSize()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, 4);
}

u32 ExpandedHeap::vMaxAllocatableSize()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, 4);
}

u32 FrameHeap::vMaxAllocationUnitSize()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, 4);
}

u32 ExpandedHeap::vMaxAllocationUnitSize()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, 4);
}

u32 Heap::maxAllocationUnitSize()
{
    lockMutex();
    u32 size = vMaxAllocationUnitSize();
    unlockMutex();
    return size;
}

void FrameHeap::vTest()
{
}

void ExpandedHeap::vTest()
{
}

void Heap::test()
{
    lockMutex();
    vTest();
    unlockMutex();
}

bool FrameHeap::vIntact()
{
    return true;
}

bool ExpandedHeap::vIntact()
{
    return true;
}

void* FrameHeap::vAllocate(u32 size, s32 align)
{
    return NNS_FndAllocFromFrmHeapEx(allocator, size, forcePo2Alignment(align, 4));
}

void* ExpandedHeap::vAllocate(u32 size, s32 align)
{
    return NNS_FndAllocFromExpHeapEx(allocator, size, forcePo2Alignment(align, 4));
}

s32 Heap::forcePo2Alignment(s32 align, u32 smallest)
{
    s32 sign = align >= 0 ? 1 : -1;
    while (smallest < (u32)(align * sign))
        smallest <<= 1;
    return smallest * sign;
}

void* Heap::allocate(u32 size, s32 align)
{
    lockMutex();
    if (size == ALL)
        size = maxAllocatableSize(align);
    void* block = vAllocate(size, align);
    Memory::OnAllocate call = Memory::heapAllocationFunction;
    if (call != NULL && flags & CALL_ON_ALLOCATE)
        call(this, block, size, align);
    if (block == NULL && flags & STOP_WHEN_FULL)
        OS_Terminate();
    unlockMutex();
    return block;
}

void FrameHeap::vDestroy()
{
    NNS_FndDestroyFrmHeap(allocator);
    allocator = NULL;
}

void ExpandedHeap::vDestroy()
{
    NNS_FndDestroyExpHeap(allocator);
    allocator = NULL;
}

void Heap::dispose()
{
    destroy();
}

void Heap::destroy()
{
    lockMutex();
    vDestroy();
    heapStart = NULL;
    heapSize = 0;
    unlockMutex();
    Heap* parent = parentHeap;
    this->~Heap();
    if (parent != NULL)
        parent->deallocate(this);
}

BOOL ExpandedHeap::vTryLockMutex()
{
    return OS_TryLockMutex(&mutex);
}

void ExpandedHeap::vUnlockMutex()
{
    OS_UnlockMutex(&mutex);
}

void ExpandedHeap::vLockMutex()
{
    OS_LockMutex(&mutex);
}

BOOL Heap::vTryLockMutex()
{
    return true;
}

void Heap::vUnlockMutex()
{
}

void Heap::vLockMutex()
{
}

void Heap::unlockMutex()
{
    vUnlockMutex();
}

void Heap::lockMutex()
{
    if (OS_GetProcMode() != OS_PROCMODE_SYS && !(flags & ALLOW_IN_INTERRUPT))
        OS_Terminate();
    vLockMutex();
}

FrameHeap* FrameHeap::create(u32 size, Heap* parent)
{
    return create(size, parent, 4);
}

// The block holds the FrameHeap, the allocator's header and, aligned, the memory.
FrameHeap* FrameHeap::create(u32 size, Heap* parent, s32 align)
{
    if (parent == NULL)
        parent = Memory::currentHeapPtr;
    if (align < 0)
        align = -align;
    if (align < 4)
        align = 4;
    u32 head = (sizeof(FrameHeap) + NNS_FND_FRMHEAP_HEAD_SIZE + align - 1) & ~(align - 1);
    u32 whole, inner;
    if (size == ALL) {
        whole = parent->maxAllocatableSize(align);
        if (whole < head)
            return NULL;
        inner = whole - head + NNS_FND_FRMHEAP_HEAD_SIZE;
    } else {
        whole = head + size;
        inner = size + NNS_FND_FRMHEAP_HEAD_SIZE;
    }
    u8* block = (u8*)parent->allocate(whole, align);
    if (block != NULL) {
        void* start = block + head - NNS_FND_FRMHEAP_HEAD_SIZE;
        NNSFndHeapHandle allocator = NNS_FndCreateFrmHeapEx(start, inner, Memory::defaultHeapAllocatorFlags);
        if (allocator == NULL) {
            parent->deallocate(block);
            block = NULL;
        } else
            new (block) FrameHeap(start, inner, parent, allocator);
    }
    return (FrameHeap*)block;
}

ExpandedHeap* ExpandedHeap::create(u32 size, Heap* parent)
{
    if (parent == NULL)
        parent = Memory::currentHeapPtr;
    u32 whole, inner;
    if (size == ALL) {
        whole = parent->maxAllocatableSize(4);
        if (whole < sizeof(ExpandedHeap) + NNS_FND_EXPHEAP_HEAD_SIZE)
            return NULL;
        inner = whole - sizeof(ExpandedHeap);
    } else {
        inner = ((size + 3) & ~3) + NNS_FND_EXPHEAP_HEAD_SIZE;
        whole = inner + sizeof(ExpandedHeap);
    }
    u8* block = (u8*)parent->allocate(whole, 4);
    if (block != NULL) {
        void* start = block + sizeof(ExpandedHeap);
        NNSFndHeapHandle allocator = NNS_FndCreateExpHeapEx(start, inner, Memory::defaultHeapAllocatorFlags);
        if (allocator == NULL) {
            parent->deallocate(block);
            block = NULL;
        } else
            new (block) ExpandedHeap(start, inner, parent, allocator);
    }
    return (ExpandedHeap*)block;
}

ExpandedHeap* Memory::tryCreateExpandedHeap(void* block, u32 size)
{
    void* start = (u8*)block + sizeof(ExpandedHeap);
    size -= sizeof(ExpandedHeap);
    NNSFndHeapHandle allocator = NNS_FndCreateExpHeapEx(start, size, defaultHeapAllocatorFlags);
    if (allocator == NULL)
        return NULL;
    if (block != NULL)
        new (block) ExpandedHeap(start, size, NULL, allocator);
    return (ExpandedHeap*)block;
}

FrameHeap::~FrameHeap()
{
}

ExpandedHeap::~ExpandedHeap()
{
}

Heap::~Heap()
{
}

FrameHeap::FrameHeap(void* start, u32 size, Heap* parent, NNSFndHeapHandle allocator_) : Heap(start, size, parent)
{
    allocator = allocator_;
}

ExpandedHeap::ExpandedHeap(void* start, u32 size, Heap* parent, NNSFndHeapHandle allocator_) : Heap(start, size, parent)
{
    allocator = allocator_;
    OS_InitMutex(&mutex);
}

Heap::Heap(void* start, u32 size, Heap* parent)
{
    heapStart = start;
    heapSize = size;
    parentHeap = parent;
    flags = STOP_WHEN_FULL;
}

namespace Memory {

void initRootHeap()
{
    rootHeapArenaID = 0;
    u32 size = rootHeapInitialSize;
    if (size == 0) {
        u32 start = ((u32)OS_GetArenaLo(rootHeapArenaID) + 31) & ~31;
        size = (u32)OS_GetArenaHi(rootHeapArenaID) - start;
    }
    if (setupRootHeap(OS_AllocFromArenaLo(rootHeapArenaID, size, 32), size) != NULL)
        setHeapSwitchThreadCallback();
}

Heap* setupRootHeap(void* start, u32 size)
{
    Heap* heap = tryCreateExpandedHeap(start, size);
    if (heap != NULL) {
        currentHeapPtr = heap;
        rootHeapPtr = heap;
    }
    rootHeapCreated = true;
    return heap;
}

void setHeapSwitchThreadCallback()
{
    u32 state = OS_DisableInterrupts();
    prevSwitchThreadCallback = OS_SetSwitchThreadCallback(heapSwitchThreadCallback);
    OS_RestoreInterrupts(state);
}

void setThreadHeap(OSThread* thread, Heap* heap)
{
    if (thread == OSi_ThreadInfo.current)
        Heap::setCurrent(heap);
    else
        OS_SetThreadParameter(thread, heap);
}

void heapSwitchThreadCallback(OSThread* from, OSThread* to)
{
    OS_SetThreadParameter(from, currentHeapPtr);
    currentHeapPtr = (Heap*)OS_GetThreadParameter(to);
    OS_SetThreadParameter(to, NULL);
    if (prevSwitchThreadCallback != NULL)
        prevSwitchThreadCallback(from, to);
}

}
