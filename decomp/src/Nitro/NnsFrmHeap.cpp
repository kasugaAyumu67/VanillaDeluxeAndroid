#include "Nitro/FndInternal.hpp"
#include "Nitro/Std.hpp"

static inline NNSiFndFrmHeapHead* getHead(NNSFndHeapHandle heap) { return NNSi_FndGetHeapBody<NNSiFndFrmHeapHead>(heap); }

extern "C" {
NNSFndHeapHead* NNSi_FndInitFrmHeap(void* start, void* end, u16 flags);
void* NNSi_FndAllocFromFrmHead(NNSiFndFrmHeapHead* head, u32 size, s32 align);
void* NNSi_FndAllocFromFrmTail(NNSiFndFrmHeapHead* head, u32 size, s32 align);
void NNSi_FndFreeFrmHead(NNSFndHeapHead* heap);
void NNSi_FndFreeFrmTail(NNSFndHeapHead* heap);

// Works for the last block at the head only.
u32 NNS_FndResizeForMBlockFrmHeap(NNSFndHeapHandle heap, void* memory, u32 size)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    if (size == 0)
        size = 1;
    size = NNSi_FndRoundUpSize(size);
    u32 oldSize = head->headAllocator - (u8*)memory;
    u8* end = (u8*)memory + size;
    if (size == oldSize)
        return size;
    if (size > oldSize) {
        if (end - head->tailAllocator > 0)
            return 0;
        NNSi_FndClearAllocated((NNSFndHeapHead*)heap, head->headAllocator, size - oldSize);
    }
    head->headAllocator = end;
    return size;
}

// Gives back what is free, for a heap that nothing was taken from at the tail. Returns its new size.
u32 NNS_FndAdjustFrmHeap(NNSFndHeapHandle handle)
{
    NNSFndHeapHead* heap = (NNSFndHeapHead*)handle;
    NNSiFndFrmHeapHead* head = getHead(heap);
    if (heap->end != head->tailAllocator)
        return 0;
    heap->end = head->headAllocator;
    head->tailAllocator = heap->end;
    return heap->end - (u8*)heap;
}

BOOL NNS_FndFreeByStateToFrmHeap(NNSFndHeapHandle heap, u32 tagName)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    NNSiFndFrmHeapState* state = head->state;
    if (tagName != 0) {
        while (state != NULL && state->tagName != tagName)
            state = state->previous;
    }
    if (state == NULL)
        return false;
    head->headAllocator = state->headAllocator;
    head->tailAllocator = state->tailAllocator;
    head->state = state->previous;
    return true;
}

BOOL NNS_FndRecordStateForFrmHeap(NNSFndHeapHandle heap, u32 tagName)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    u8* before = head->headAllocator;
    NNSiFndFrmHeapState* state = (NNSiFndFrmHeapState*)NNSi_FndAllocFromFrmHead(head, sizeof(NNSiFndFrmHeapState), 4);
    if (state == NULL)
        return false;
    state->tagName = tagName;
    state->headAllocator = before;
    state->tailAllocator = head->tailAllocator;
    state->previous = head->state;
    head->state = state;
    return true;
}

u32 NNS_FndGetAllocatableSizeForFrmHeapEx(NNSFndHeapHandle heap, s32 align)
{
    align = abs(align);
    NNSiFndFrmHeapHead* head = getHead(heap);
    u8* start = NNSi_FndRoundUp(head->headAllocator, align);
    if (start > head->tailAllocator)
        return 0;
    return head->tailAllocator - start;
}

void NNS_FndFreeToFrmHeap(NNSFndHeapHandle heap, s32 mode)
{
    if (mode & NNS_FND_FRMHEAP_FREE_HEAD)
        NNSi_FndFreeFrmHead((NNSFndHeapHead*)heap);
    if (mode & NNS_FND_FRMHEAP_FREE_TAIL)
        NNSi_FndFreeFrmTail((NNSFndHeapHead*)heap);
}

void* NNS_FndAllocFromFrmHeapEx(NNSFndHeapHandle heap, u32 size, s32 align)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    if (size == 0)
        size = 1;
    size = NNSi_FndRoundUpSize(size);
    if (align >= 0)
        return NNSi_FndAllocFromFrmHead(head, size, align);
    return NNSi_FndAllocFromFrmTail(head, size, -align);
}

void NNS_FndDestroyFrmHeap(NNSFndHeapHandle heap)
{
    NNSi_FndRemoveHeapHead((NNSFndHeapHead*)heap);
}

NNSFndHeapHandle NNS_FndCreateFrmHeapEx(void* start, u32 size, u16 flags)
{
    u8* end = NNSi_FndRoundDown((u8*)start + size, 4);
    u8* first = NNSi_FndRoundUp(start, 4);
    if (first > end || (u32)(end - first) < NNS_FND_FRMHEAP_HEAD_SIZE)
        return NULL;
    return NNSi_FndInitFrmHeap(first, end, flags);
}

void NNSi_FndFreeFrmTail(NNSFndHeapHead* heap)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    for (NNSiFndFrmHeapState* state = head->state; state != NULL; state = state->previous)
        state->tailAllocator = heap->end;
    head->tailAllocator = heap->end;
}

void NNSi_FndFreeFrmHead(NNSFndHeapHead* heap)
{
    NNSiFndFrmHeapHead* head = getHead(heap);
    head->headAllocator = heap->start;
    head->state = NULL;
}

void* NNSi_FndAllocFromFrmTail(NNSiFndFrmHeapHead* head, u32 size, s32 align)
{
    u8* memory = NNSi_FndRoundDown(head->tailAllocator - size, align);
    if (memory < head->headAllocator)
        return NULL;
    NNSi_FndClearAllocated(NNSi_FndGetHeapHead(head), memory, head->tailAllocator - memory);
    head->tailAllocator = memory;
    return memory;
}

void* NNSi_FndAllocFromFrmHead(NNSiFndFrmHeapHead* head, u32 size, s32 align)
{
    u8* memory = NNSi_FndRoundUp(head->headAllocator, align);
    u8* end = memory + size;
    if (end > head->tailAllocator)
        return NULL;
    NNSi_FndClearAllocated(NNSi_FndGetHeapHead(head), head->headAllocator, end - head->headAllocator);
    head->headAllocator = end;
    return memory;
}

NNSFndHeapHead* NNSi_FndInitFrmHeap(void* start, void* end, u16 flags)
{
    NNSFndHeapHead* heap = (NNSFndHeapHead*)start;
    NNSiFndFrmHeapHead* head = getHead(heap);
    NNSi_FndInitHeapHead(heap, NNSI_FND_FRMHEAP_SIGNATURE, head + 1, end, flags);
    head->headAllocator = heap->start;
    head->tailAllocator = heap->end;
    head->state = NULL;
    return heap;
}

}
