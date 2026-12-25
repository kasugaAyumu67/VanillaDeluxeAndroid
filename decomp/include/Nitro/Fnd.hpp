#pragma once

// The foundation library of the DS middleware (NITRO-System): lists, allocators and the head that all its files have.
#include "Types.hpp"

// ---------------------------------------------------------------- files

struct NNSBinaryBlock {
    u32 kind;                           // four letters
    u32 size;                           // bytes, with this
};

struct NNSBinaryFile {
    u32 signature;
    u16 byteOrder;                      // 0xFEFF
    u16 version;
    u32 fileSize;
    u16 headerSize;
    u16 blockCount;                     // they follow one after the other
};
CHECK_SIZEOF(NNSBinaryFile, 0x10);

#define NNS_BINARY_KIND(a, b, c, d) ((a) << 24 | (b) << 16 | (c) << 8 | (d))
#define NNS_FILE_SIGNATURE(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)     // letters in the order of the bytes

inline NNSBinaryBlock* NNS_GetFirstBinaryBlock(const NNSBinaryFile* file)
{
    return (NNSBinaryBlock*)((u8*)file + file->headerSize);
}

inline NNSBinaryBlock* NNS_GetNextBinaryBlock(const NNSBinaryBlock* block)
{
    return (NNSBinaryBlock*)((u8*)block + block->size);
}

// ---------------------------------------------------------------- lists

struct NNSFndLink {                     // somewhere in every object of a list
    void* prev;
    void* next;
};

struct NNSFndList {
    void* head;
    void* tail;
    u16 count;
    u16 offset;                         // of the link in an object
};
CHECK_SIZEOF(NNSFndList, 0xC);

extern "C" {
void NNS_FndInitList(NNSFndList* list, u16 offset);
void NNS_FndAppendListObject(NNSFndList* list, void* object);
void NNS_FndPrependListObject(NNSFndList* list, void* object);
void NNS_FndInsertListObject(NNSFndList* list, void* target, void* object);     // before target; NULL: at the end
void NNS_FndRemoveListObject(NNSFndList* list, void* object);
void* NNS_FndGetNextListObject(const NNSFndList* list, const void* object);     // NULL: the first
void* NNS_FndGetPrevListObject(const NNSFndList* list, const void* object);     // NULL: the last
}

// ---------------------------------------------------------------- allocators

typedef void* NNSFndHeapHandle;
typedef void (*NNSFndHeapVisitor)(void* block, NNSFndHeapHandle heap, u32 param);

#define NNS_FND_EXPHEAP_HEAD_SIZE 0x4C
#define NNS_FND_FRMHEAP_HEAD_SIZE 0x30
#define NNS_FND_FRMHEAP_FREE_HEAD 1
#define NNS_FND_FRMHEAP_FREE_TAIL 2
#define NNS_FND_FRMHEAP_FREE_ALL 3
#define NNS_FND_HEAP_ZERO_CLEAR 1        // flags of a heap: what it gives is zeroed

extern "C" {
NNSFndHeapHandle NNS_FndCreateExpHeapEx(void* start, u32 size, u16 flags);
void NNS_FndDestroyExpHeap(NNSFndHeapHandle heap);
void* NNS_FndAllocFromExpHeapEx(NNSFndHeapHandle heap, u32 size, s32 align);
u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void* block, u32 size);
void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void* block);
u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap);
u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, s32 align);
u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u16 id);
u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle heap);
void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle heap, NNSFndHeapVisitor visitor, u32 param);
u32 NNS_FndGetSizeForMBlockExpHeap(const void* block);

NNSFndHeapHandle NNS_FndCreateFrmHeapEx(void* start, u32 size, u16 flags);
void NNS_FndDestroyFrmHeap(NNSFndHeapHandle heap);
void* NNS_FndAllocFromFrmHeapEx(NNSFndHeapHandle heap, u32 size, s32 align);
void NNS_FndFreeToFrmHeap(NNSFndHeapHandle heap, s32 mode);
u32 NNS_FndGetAllocatableSizeForFrmHeapEx(NNSFndHeapHandle heap, s32 align);
u32 NNS_FndAdjustFrmHeap(NNSFndHeapHandle heap);
BOOL NNS_FndRecordStateForFrmHeap(NNSFndHeapHandle heap, u32 tagName);
BOOL NNS_FndFreeByStateToFrmHeap(NNSFndHeapHandle heap, u32 tagName);     // 0: the last one recorded
u32 NNS_FndResizeForMBlockFrmHeap(NNSFndHeapHandle heap, void* block, u32 size);
}
