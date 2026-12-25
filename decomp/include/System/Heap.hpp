#pragma once

#include "Nitro/Fnd.hpp"
#include "Nitro/Os.hpp"

// A piece of memory to allocate from. The functions without v lock the heap around the virtual ones.
class Heap {
public:
    enum Flag {
        CALL_ON_ALLOCATE = 0x400,       // Memory::heapAllocationFunction hears of every block
        CALL_ON_DEALLOCATE = 0x800,
        ALLOW_IN_INTERRUPT = 0x2000,
        STOP_WHEN_FULL = 0x4000,        // an allocation that fails stops the game
        KEEP_FLAGS = 0x8000             // setFlags() only asks
    };
    enum { ALL = 0xFFFFFFFF };          // as a size: all there is

    void* heapStart;
    u32 heapSize;
    Heap* parentHeap;
    u32 flags;

    Heap(void* start, u32 size, Heap* parent);
    virtual ~Heap();
    virtual void vLockMutex();
    virtual void vUnlockMutex();
    virtual BOOL vTryLockMutex();
    virtual void vDestroy() = 0;
    virtual void* vAllocate(u32 size, s32 align) = 0;
    virtual void vDeallocate(void* block) = 0;
    virtual void vDeallocateAll() = 0;
    virtual bool vIntact() = 0;
    virtual void vTest() = 0;
    virtual u32 vReallocate(void* block, u32 size) = 0;
    virtual u32 vSizeOf(void* block) = 0;
    virtual u32 vMaxAllocationUnitSize() = 0;
    virtual u32 vMaxAllocatableSize() = 0;
    virtual u32 vMaxAllocatableSize(s32 align) = 0;
    virtual u32 vMemoryLeft() = 0;
    virtual u16 vSetGroupID(u16 id) = 0;
    virtual u16 vGetGroupID() = 0;
    virtual u32 vResizeToFit() = 0;

    void lockMutex();
    void unlockMutex();
    void destroy();                     // and give its memory back to the parent
    void dispose();
    void* allocate(u32 size, s32 align);        // a negative align takes it from the end
    void deallocate(void* block);
    u32 reallocate(void* block, u32 size);
    u32 sizeOf(void* block);
    u32 maxAllocatableSize(s32 align);
    u32 maxAllocationUnitSize();
    u32 resizeToFit();
    u16 setGroupID(u16 id);
    u32 setFlags(u32 newFlags);         // returns the old ones
    void test();

    static Heap* setCurrent(Heap* heap);        // returns the old one
    static s32 forcePo2Alignment(s32 align, u32 smallest);      // the next power of two, with align's sign
};
CHECK_SIZEOF(Heap, 0x14);

// Blocks can be freed in any order.
class ExpandedHeap : public Heap {
public:
    NNSFndHeapHandle allocator;
    OSMutex mutex;

    ExpandedHeap(void* start, u32 size, Heap* parent, NNSFndHeapHandle allocator);
    virtual ~ExpandedHeap();
    virtual void vLockMutex();
    virtual void vUnlockMutex();
    virtual BOOL vTryLockMutex();
    virtual void vDestroy();
    virtual void* vAllocate(u32 size, s32 align);
    virtual void vDeallocate(void* block);
    virtual void vDeallocateAll();
    virtual bool vIntact();
    virtual void vTest();
    virtual u32 vReallocate(void* block, u32 size);
    virtual u32 vSizeOf(void* block);
    virtual u32 vMaxAllocationUnitSize();
    virtual u32 vMaxAllocatableSize();
    virtual u32 vMaxAllocatableSize(s32 align);
    virtual u32 vMemoryLeft();
    virtual u16 vSetGroupID(u16 id);
    virtual u16 vGetGroupID();
    virtual u32 vResizeToFit();         // can't

    static ExpandedHeap* create(u32 size, Heap* parent);
    static void invokeDeallocate(void* block, NNSFndHeapHandle heap, u32 param);
};
CHECK_SIZEOF(ExpandedHeap, 0x30);

// Blocks follow each other and are only freed all at once. Never locked.
class FrameHeap : public Heap {
public:
    NNSFndHeapHandle allocator;

    FrameHeap(void* start, u32 size, Heap* parent, NNSFndHeapHandle allocator);
    virtual ~FrameHeap();
    virtual void vDestroy();
    virtual void* vAllocate(u32 size, s32 align);
    virtual void vDeallocate(void* block);      // stops the game
    virtual void vDeallocateAll();
    virtual bool vIntact();
    virtual void vTest();
    virtual u32 vReallocate(void* block, u32 size);
    virtual u32 vSizeOf(void* block);           // not known: -1
    virtual u32 vMaxAllocationUnitSize();
    virtual u32 vMaxAllocatableSize();
    virtual u32 vMaxAllocatableSize(s32 align);
    virtual u32 vMemoryLeft();
    virtual u16 vSetGroupID(u16 id);
    virtual u16 vGetGroupID();
    virtual u32 vResizeToFit();                 // the new size, 0 when it failed

    static FrameHeap* create(u32 size, Heap* parent);
    static FrameHeap* create(u32 size, Heap* parent, s32 align);
};
CHECK_SIZEOF(FrameHeap, 0x18);

// Without a heap, these use the current thread's.
namespace Memory {

typedef void (*OnAllocate)(Heap* heap, void* block, u32 size, s32 align);
typedef void (*OnDeallocate)(Heap* heap, void* block);

extern u16 defaultHeapAllocatorFlags;           // 1: clear new blocks, 2: fill them in debug builds
extern bool rootHeapCreated;
extern u32 rootHeapInitialSize;                 // 0: all the memory there is
extern Heap* gameHeapPtr;
extern s32 rootHeapArenaID;
extern OSSwitchThreadCallback prevSwitchThreadCallback;
extern Heap* currentHeapPtr;
extern Heap* rootHeapPtr;
extern OnDeallocate heapDeallocationFunction;
extern OnAllocate heapAllocationFunction;

void* allocate(u32 size);
void* allocate(u32 size, s32 align);
void* allocate(Heap* heap, u32 size);
void* allocate(Heap* heap, u32 size, s32 align);
void deallocate(void* block);
void deallocate(void* block, Heap* heap);
void deallocate(Heap* heap, void* block);
void* reallocate(Heap* heap, void* block, u32 size);    // the block, NULL when it failed
u32 sizeOf(Heap* heap, void* block);

void initRootHeap();
Heap* setupRootHeap(void* start, u32 size);
Heap* setupGameHeap(u32 size, Heap* parent);
ExpandedHeap* tryCreateExpandedHeap(void* start, u32 size);

// Every thread has its own current heap, kept in its parameter while it doesn't run.
void setHeapSwitchThreadCallback();
void setThreadHeap(OSThread* thread, Heap* heap);
void heapSwitchThreadCallback(OSThread* from, OSThread* to);

}

inline void* operator new(__SIZE_TYPE__, void* place) { return place; }
