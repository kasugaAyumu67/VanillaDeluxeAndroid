#include "Nitro/FndInternal.hpp"
#include <stddef.h>

// What the two kinds of heaps have in common. Every heap is in a list: that of the heap whose memory it is in, or this one.
extern "C" {
NNSFndList NNSi_FndRootHeaps;
BOOL NNSi_FndRootHeapsReady;

void NNSi_FndRemoveHeapHead(NNSFndHeapHead* heap)
{
    NNS_FndRemoveListObject(NNSi_FndFindHeapList(heap), heap);
}

void NNSi_FndInitHeapHead(NNSFndHeapHead* heap, u32 signature, void* start, void* end, u16 flags)
{
    heap->signature = signature;
    heap->start = (u8*)start;
    heap->end = (u8*)end;
    heap->attribute = 0;
    heap->flags = flags;
    NNS_FndInitList(&heap->children, offsetof(NNSFndHeapHead, link));
    if (!NNSi_FndRootHeapsReady) {
        NNS_FndInitList(&NNSi_FndRootHeaps, offsetof(NNSFndHeapHead, link));
        NNSi_FndRootHeapsReady = true;
    }
    NNS_FndAppendListObject(NNSi_FndFindHeapList(heap), heap);
}

NNSFndList* NNSi_FndFindHeapList(const void* address)
{
    NNSFndList* list = &NNSi_FndRootHeaps;
    NNSFndHeapHead* parent = NNSi_FndFindHeapHolding(list, address);
    if (parent != NULL)
        list = &parent->children;
    return list;
}

// The innermost one.
NNSFndHeapHead* NNSi_FndFindHeapHolding(NNSFndList* list, const void* address)
{
    NNSFndHeapHead* heap = NULL;
    while ((heap = (NNSFndHeapHead*)NNS_FndGetNextListObject(list, heap)) != NULL) {
        if (heap->start <= (const u8*)address && (const u8*)address < heap->end) {
            NNSFndHeapHead* inner = NNSi_FndFindHeapHolding(&heap->children, address);
            return inner != NULL ? inner : heap;
        }
    }
    return NULL;
}

}
