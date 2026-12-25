#include "Nitro/FndInternal.hpp"
#include "Nitro/Std.hpp"

#define SMALLEST_REGION sizeof(NNSiFndExpHeapBlock)     // less isn't worth a free block of its own

struct NNSiFndRegion {
    u8* start;
    u8* end;
    u32 size() const { return end - start; }
};

static inline u8* getMemory(const NNSiFndExpHeapBlock* block) { return (u8*)(block + 1); }
static inline u8* getEnd(const NNSiFndExpHeapBlock* block) { return getMemory(block) + block->size; }
static inline NNSiFndExpHeapBlock* getBlock(const void* memory) { return (NNSiFndExpHeapBlock*)memory - 1; }
static inline NNSiFndExpHeapHead* getHead(NNSFndHeapHandle heap) { return NNSi_FndGetHeapBody<NNSiFndExpHeapHead>(heap); }

extern "C" {
void NNSi_FndGetBlockRegion(NNSiFndRegion* region, const NNSiFndExpHeapBlock* block);
NNSiFndExpHeapBlock* NNSi_FndRemoveBlock(NNSiFndExpHeapBlockList* list, NNSiFndExpHeapBlock* block);
NNSiFndExpHeapBlock* NNSi_FndInsertBlock(NNSiFndExpHeapBlockList* list, NNSiFndExpHeapBlock* block,
                                         NNSiFndExpHeapBlock* previous);
NNSiFndExpHeapBlock* NNSi_FndInitBlock(const NNSiFndRegion* region, u16 signature);
NNSFndHeapHead* NNSi_FndInitExpHeap(void* start, void* end, u16 flags);
void* NNSi_FndUseFreeBlock(NNSiFndExpHeapHead* head, NNSiFndExpHeapBlock* block, void* memory, u32 size, u16 fromEnd);
void* NNSi_FndAllocFromHead(NNSFndHeapHead* heap, u32 size, s32 align);
void* NNSi_FndAllocFromTail(NNSFndHeapHead* heap, u32 size, s32 align);
BOOL NNSi_FndFreeRegion(NNSiFndExpHeapHead* head, const NNSiFndRegion* region);

u32 NNS_FndGetSizeForMBlockExpHeap(const void* memory)
{
    return getBlock(memory)->size;
}

void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle heap, NNSFndHeapVisitor visitor, u32 param)
{
    NNSiFndExpHeapBlock* block = getHead(heap)->usedBlocks.head;
    while (block != NULL) {
        NNSiFndExpHeapBlock* next = block->next;        // the visitor may free it
        visitor(getMemory(block), heap, param);
        block = next;
    }
}

u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle heap)
{
    return getHead(heap)->groupID;
}

u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u16 id)
{
    NNSiFndExpHeapHead* head = getHead(heap);
    u16 before = head->groupID;
    head->groupID = id;
    return before;
}

u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, s32 align)
{
    align = abs(align);
    u32 largest = 0;
    u32 smallestGap = 0xFFFFFFFF;
    for (NNSiFndExpHeapBlock* block = getHead(heap)->freeBlocks.head; block != NULL; block = block->next) {
        u8* memory = NNSi_FndRoundUp(getMemory(block), align);
        u8* end = getEnd(block);
        if (memory >= end)
            continue;
        u32 size = end - memory;
        u32 gap = memory - getMemory(block);
        if (largest < size || (largest == size && smallestGap > gap)) {
            largest = size;
            smallestGap = gap;
        }
    }
    return largest;
}

u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap)
{
    u32 size = 0;
    for (NNSiFndExpHeapBlock* block = getHead(heap)->freeBlocks.head; block != NULL; block = block->next)
        size += block->size;
    return size;
}

void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void* memory)
{
    NNSiFndExpHeapHead* head = getHead(heap);
    NNSiFndExpHeapBlock* block = getBlock(memory);
    NNSiFndRegion region;
    NNSi_FndGetBlockRegion(&region, block);
    NNSi_FndRemoveBlock(&head->usedBlocks, block);
    NNSi_FndFreeRegion(head, &region);
}

u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void* memory, u32 size)
{
    NNSiFndExpHeapHead* head = getHead(heap);
    NNSiFndExpHeapBlock* block = getBlock(memory);
    u32 oldSize = block->size;
    size = NNSi_FndRoundUpSize(size);
    if (size == oldSize)
        return size;
    if (size > oldSize) {
        NNSiFndExpHeapBlock* behind = head->freeBlocks.head;
        while (behind != NULL && (u8*)behind != getEnd(block))
            behind = behind->next;
        if (behind == NULL || size > oldSize + sizeof(NNSiFndExpHeapBlock) + behind->size)
            return 0;
        NNSiFndRegion region;
        NNSi_FndGetBlockRegion(&region, behind);
        NNSiFndExpHeapBlock* previous = NNSi_FndRemoveBlock(&head->freeBlocks, behind);
        u8* oldEnd = region.start;
        region.start = (u8*)memory + size;
        if (region.size() < SMALLEST_REGION)
            region.start = region.end;
        block->size = region.start - (u8*)memory;
        if (region.size() >= SMALLEST_REGION)
            NNSi_FndInsertBlock(&head->freeBlocks, NNSi_FndInitBlock(&region, NNSI_FND_BLOCK_FREE), previous);
        NNSi_FndClearAllocated((NNSFndHeapHead*)heap, oldEnd, region.start - oldEnd);
    } else {
        NNSiFndRegion region = { (u8*)memory + size, getEnd(block) };
        block->size = size;
        if (!NNSi_FndFreeRegion(head, &region))
            block->size = oldSize;
    }
    return block->size;
}

void* NNS_FndAllocFromExpHeapEx(NNSFndHeapHandle heap, u32 size, s32 align)
{
    if (size == 0)
        size = 1;
    size = NNSi_FndRoundUpSize(size);
    if (align >= 0)
        return NNSi_FndAllocFromHead((NNSFndHeapHead*)heap, size, align);
    return NNSi_FndAllocFromTail((NNSFndHeapHead*)heap, size, -align);
}

void NNS_FndDestroyExpHeap(NNSFndHeapHandle heap)
{
    NNSi_FndRemoveHeapHead((NNSFndHeapHead*)heap);
}

NNSFndHeapHandle NNS_FndCreateExpHeapEx(void* start, u32 size, u16 flags)
{
    u8* end = NNSi_FndRoundDown((u8*)start + size, 4);
    u8* first = NNSi_FndRoundUp(start, 4);
    if (first > end || (u32)(end - first) < NNS_FND_EXPHEAP_HEAD_SIZE)
        return NULL;
    return NNSi_FndInitExpHeap(first, end, flags);
}

// Joins it with the free blocks at both ends. False when what comes out is too small.
BOOL NNSi_FndFreeRegion(NNSiFndExpHeapHead* head, const NNSiFndRegion* region)
{
    NNSiFndRegion whole = *region;
    NNSiFndExpHeapBlock* previous = NULL;
    for (NNSiFndExpHeapBlock* block = head->freeBlocks.head; block != NULL; block = block->next) {
        if ((u8*)block < region->start) {
            previous = block;
            continue;
        }
        if ((u8*)block == region->end) {
            whole.end = getEnd(block);
            NNSi_FndRemoveBlock(&head->freeBlocks, block);
        }
        break;
    }
    if (previous != NULL && getEnd(previous) == region->start) {
        whole.start = (u8*)previous;
        previous = NNSi_FndRemoveBlock(&head->freeBlocks, previous);
    }
    if (whole.size() < SMALLEST_REGION)
        return false;
    NNSi_FndInsertBlock(&head->freeBlocks, NNSi_FndInitBlock(&whole, NNSI_FND_BLOCK_FREE), previous);
    return true;
}

void* NNSi_FndAllocFromTail(NNSFndHeapHead* heap, u32 size, s32 align)
{
    NNSiFndExpHeapHead* head = getHead(heap);
    NNSiFndExpHeapBlock* best = NULL;
    u32 bestSize = 0xFFFFFFFF;
    u8* bestMemory = NULL;
    for (NNSiFndExpHeapBlock* block = head->freeBlocks.tail; block != NULL; block = block->prev) {
        u8* memory = NNSi_FndRoundDown(getEnd(block) - size, align);
        if (memory - getMemory(block) >= 0 && bestSize > block->size) {
            best = block;
            bestSize = block->size;
            bestMemory = memory;
            if (!head->bestFit || bestSize == size)
                break;
        }
    }
    if (best == NULL)
        return NULL;
    return NNSi_FndUseFreeBlock(head, best, bestMemory, size, true);
}

void* NNSi_FndAllocFromHead(NNSFndHeapHead* heap, u32 size, s32 align)
{
    NNSiFndExpHeapHead* head = getHead(heap);
    NNSiFndExpHeapBlock* best = NULL;
    u32 bestSize = 0xFFFFFFFF;
    u8* bestMemory = NULL;
    for (NNSiFndExpHeapBlock* block = head->freeBlocks.head; block != NULL; block = block->next) {
        u8* memory = NNSi_FndRoundUp(getMemory(block), align);
        u32 gap = memory - getMemory(block);
        if (block->size >= size + gap && bestSize > block->size) {
            best = block;
            bestSize = block->size;
            bestMemory = memory;
            if (!head->bestFit || bestSize == size)
                break;
        }
    }
    if (best == NULL)
        return NULL;
    return NNSi_FndUseFreeBlock(head, best, bestMemory, size, false);
}

// What is left in front and behind becomes free blocks again, or goes with it when it is too small for that.
void* NNSi_FndUseFreeBlock(NNSiFndExpHeapHead* head, NNSiFndExpHeapBlock* block, void* memory, u32 size, u16 fromEnd)
{
    NNSiFndRegion region;
    NNSi_FndGetBlockRegion(&region, block);
    NNSiFndRegion front = { region.start, (u8*)getBlock(memory) };
    NNSiFndRegion back = { (u8*)memory + size, region.end };
    NNSiFndExpHeapBlock* previous = NNSi_FndRemoveBlock(&head->freeBlocks, block);
    if (front.size() < SMALLEST_REGION)
        front.end = front.start;
    else
        previous = NNSi_FndInsertBlock(&head->freeBlocks, NNSi_FndInitBlock(&front, NNSI_FND_BLOCK_FREE), previous);
    if (back.size() < SMALLEST_REGION)
        back.start = back.end;
    else
        NNSi_FndInsertBlock(&head->freeBlocks, NNSi_FndInitBlock(&back, NNSI_FND_BLOCK_FREE), previous);
    NNSi_FndClearAllocated(NNSi_FndGetHeapHead(head), front.end, back.start - front.end);

    NNSiFndRegion used = { (u8*)getBlock(memory), back.start };
    NNSiFndExpHeapBlock* usedBlock = NNSi_FndInitBlock(&used, NNSI_FND_BLOCK_USED);
    usedBlock->fromEnd = fromEnd;
    usedBlock->alignment = (u8*)usedBlock - front.end;
    usedBlock->groupID = head->groupID;
    NNSi_FndInsertBlock(&head->usedBlocks, usedBlock, head->usedBlocks.tail);
    return memory;
}

NNSFndHeapHead* NNSi_FndInitExpHeap(void* start, void* end, u16 flags)
{
    NNSFndHeapHead* heap = (NNSFndHeapHead*)start;
    NNSiFndExpHeapHead* head = getHead(heap);
    NNSi_FndInitHeapHead(heap, NNSI_FND_EXPHEAP_SIGNATURE, head + 1, end, flags);
    head->groupID = 0;
    head->attribute = 0;
    head->bestFit = false;
    NNSiFndRegion region = { heap->start, heap->end };
    NNSiFndExpHeapBlock* block = NNSi_FndInitBlock(&region, NNSI_FND_BLOCK_FREE);
    head->freeBlocks.head = block;
    head->freeBlocks.tail = block;
    head->usedBlocks.head = NULL;
    head->usedBlocks.tail = NULL;
    return heap;
}

NNSiFndExpHeapBlock* NNSi_FndInitBlock(const NNSiFndRegion* region, u16 signature)
{
    NNSiFndExpHeapBlock* block = (NNSiFndExpHeapBlock*)region->start;
    block->signature = signature;
    block->attribute = 0;
    block->size = region->end - getMemory(block);
    block->prev = NULL;
    block->next = NULL;
    return block;
}

// After previous, or first in the list. Returns the block.
NNSiFndExpHeapBlock* NNSi_FndInsertBlock(NNSiFndExpHeapBlockList* list, NNSiFndExpHeapBlock* block,
                                         NNSiFndExpHeapBlock* previous)
{
    NNSiFndExpHeapBlock* next;
    block->prev = previous;
    if (previous != NULL) {
        next = previous->next;
        previous->next = block;
    } else {
        next = list->head;
        list->head = block;
    }
    block->next = next;
    if (next != NULL)
        next->prev = block;
    else
        list->tail = block;
    return block;
}

// Returns the block that was before it.
NNSiFndExpHeapBlock* NNSi_FndRemoveBlock(NNSiFndExpHeapBlockList* list, NNSiFndExpHeapBlock* block)
{
    NNSiFndExpHeapBlock* previous = block->prev;
    NNSiFndExpHeapBlock* next = block->next;
    if (previous != NULL)
        previous->next = next;
    else
        list->head = next;
    if (next != NULL)
        next->prev = previous;
    else
        list->tail = previous;
    return previous;
}

void NNSi_FndGetBlockRegion(NNSiFndRegion* region, const NNSiFndExpHeapBlock* block)
{
    region->start = (u8*)block - block->alignment;
    region->end = getEnd(block);
}

}
