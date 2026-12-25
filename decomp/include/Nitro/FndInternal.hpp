#pragma once

// How the heaps of the foundation library look inside.
#include "Nitro/Fnd.hpp"
#include "Nitro/Mi.hpp"

struct NNSFndHeapHead {                 // the start of every heap
    u32 signature;
    NNSFndLink link;                    // with the other heaps in the same one
    NNSFndList children;                // heaps in memory of this one
    u8* start;
    u8* end;
    union {
        u32 attribute;
        struct {
            u32 flags : 8;
        };
    };
};
CHECK_SIZEOF(NNSFndHeapHead, 0x24);

#define NNSI_FND_EXPHEAP_SIGNATURE NNS_BINARY_KIND('E', 'X', 'P', 'H')
#define NNSI_FND_FRMHEAP_SIGNATURE NNS_BINARY_KIND('F', 'R', 'M', 'H')

// ---------------------------------------------------------------- blocks that come and go in any order

struct NNSiFndExpHeapBlock {            // before the memory of each one, used or free
    u16 signature;
    union {
        u16 attribute;
        struct {
            u16 groupID : 8;
            u16 alignment : 7;          // bytes left in front of it
            u16 fromEnd : 1;
        };
    };
    u32 size;
    NNSiFndExpHeapBlock* prev;
    NNSiFndExpHeapBlock* next;
};
CHECK_SIZEOF(NNSiFndExpHeapBlock, 0x10);

#define NNSI_FND_BLOCK_FREE ('F' << 8 | 'R')
#define NNSI_FND_BLOCK_USED ('U' << 8 | 'D')

struct NNSiFndExpHeapBlockList {
    NNSiFndExpHeapBlock* head;
    NNSiFndExpHeapBlock* tail;
};

struct NNSiFndExpHeapHead {
    NNSiFndExpHeapBlockList freeBlocks; // by address
    NNSiFndExpHeapBlockList usedBlocks;
    u16 groupID;                        // that new blocks get
    union {
        u16 attribute;
        struct {
            u16 bestFit : 1;            // look for the smallest free block that is large enough, don't take the first one
        };
    };
};
CHECK_SIZEOF(NNSiFndExpHeapHead, 0x14);

// ---------------------------------------------------------------- blocks one after the other, from both ends

struct NNSiFndFrmHeapState {
    u32 tagName;
    u8* headAllocator;
    u8* tailAllocator;
    NNSiFndFrmHeapState* previous;
};

struct NNSiFndFrmHeapHead {
    u8* headAllocator;                  // free is what lies between the two
    u8* tailAllocator;
    NNSiFndFrmHeapState* state;         // the last one recorded
};
CHECK_SIZEOF(NNSiFndFrmHeapHead, 0xC);

template <class T>
inline T* NNSi_FndGetHeapBody(NNSFndHeapHandle heap)
{
    return (T*)((NNSFndHeapHead*)heap + 1);
}

template <class T>
inline NNSFndHeapHead* NNSi_FndGetHeapHead(T* body)
{
    return (NNSFndHeapHead*)body - 1;
}

inline u8* NNSi_FndRoundUp(void* address, u32 alignment)
{
    return (u8*)(((u32)address + (alignment - 1)) & ~(alignment - 1));
}

inline u8* NNSi_FndRoundDown(void* address, u32 alignment)
{
    return (u8*)((u32)address & ~(alignment - 1));
}

inline u32 NNSi_FndRoundUpSize(u32 size) { return (size + 3) & ~3; }

extern "C" {
void NNSi_FndInitHeapHead(NNSFndHeapHead* heap, u32 signature, void* start, void* end, u16 flags);
void NNSi_FndRemoveHeapHead(NNSFndHeapHead* heap);
NNSFndHeapHead* NNSi_FndFindHeapHolding(NNSFndList* list, const void* address);
NNSFndList* NNSi_FndFindHeapList(const void* address);          // the one a heap at this address belongs in
void NNSi_FndSetFirstObject(NNSFndList* list, void* object);
}

inline void NNSi_FndClearAllocated(const NNSFndHeapHead* heap, void* start, u32 size)
{
    if ((u16)heap->flags & NNS_FND_HEAP_ZERO_CLEAR)
        MI_CpuClear32(start, size);
}
