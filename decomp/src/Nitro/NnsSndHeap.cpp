#include "Nitro/SndInternal.hpp"

// Memory for sounds: blocks one after the other. What is freed goes all at once, back to a saved state, and a callback for
// each block tells those that use it.

struct NNSiSndHeapSection {
    NNSFndList blocks;
    NNSFndLink link;
};
CHECK_SIZEOF(NNSiSndHeapSection, 0x14);

struct NNSiSndHeapBlock {               // the memory comes after it
    NNSFndLink link;
    u32 size;
    NNSSndHeapDisposeCallback callback;
    u32 data1;
    u32 data2;
    u32 reserved[2];
};
CHECK_SIZEOF(NNSiSndHeapBlock, 0x20);

#define BLOCK_ALIGNMENT 32              // a line of the data cache

extern "C" {
void NNSi_SndHeapWaitForCommands();
BOOL NNSi_SndHeapNewSection(NNSSndHeap* heap);
BOOL NNSi_SndHeapInit(NNSSndHeap* heap, NNSFndHeapHandle frameHeap);
void NNSi_SndHeapInitSection(NNSiSndHeapSection* section);
}

// The other processor may use the memory until then.
void NNSi_SndHeapWaitForCommands()
{
    u32 tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(SND_COMMAND_BLOCK);
    SND_WaitForCommandProc(tag);
}

BOOL NNSi_SndHeapNewSection(NNSSndHeap* heap)
{
    NNSiSndHeapSection* section
        = (NNSiSndHeapSection*)NNS_FndAllocFromFrmHeapEx(heap->frameHeap, sizeof(NNSiSndHeapSection), 4);
    if (section == NULL)
        return false;
    NNSi_SndHeapInitSection(section);
    NNS_FndAppendListObject(&heap->sections, section);
    return true;
}

BOOL NNSi_SndHeapInit(NNSSndHeap* heap, NNSFndHeapHandle frameHeap)
{
    NNS_FndInitList(&heap->sections, __builtin_offsetof(NNSiSndHeapSection, link));
    heap->frameHeap = frameHeap;
    if (!NNSi_SndHeapNewSection(heap))
        return false;
    return true;
}

void NNSi_SndHeapInitSection(NNSiSndHeapSection* section)
{
    NNS_FndInitList(&section->blocks, __builtin_offsetof(NNSiSndHeapBlock, link));
}

static inline NNSiSndHeapSection* getLastSection(const NNSSndHeap* heap)
{
    return (NNSiSndHeapSection*)NNS_FndGetPrevListObject(&heap->sections, NULL);
}

// The last blocks first. True when a callback was called.
static inline bool disposeBlocks(const NNSiSndHeapSection* section)
{
    bool wasCalled = false;
    NNSiSndHeapBlock* block = NULL;
    while ((block = (NNSiSndHeapBlock*)NNS_FndGetPrevListObject(&section->blocks, block)) != NULL) {
        if (block->callback != NULL) {
            block->callback(block + 1, block->size, block->data1, block->data2);
            wasCalled = true;
        }
    }
    return wasCalled;
}

void NNS_SndHeapLoadState(NNSSndHeapHandle heap, s32 level)
{
    bool wasCalled = false;
    if (level == 0) {
        NNS_SndHeapClear(heap);
        return;
    }
    while (level < heap->sections.count) {
        NNSiSndHeapSection* section = getLastSection(heap);
        if (disposeBlocks(section))
            wasCalled = true;
        NNS_FndRemoveListObject(&heap->sections, section);
    }
    NNS_FndFreeByStateToFrmHeap(heap->frameHeap, level);
    if (wasCalled)
        NNSi_SndHeapWaitForCommands();
    NNS_FndRecordStateForFrmHeap(heap->frameHeap, heap->sections.count);
    NNSi_SndHeapNewSection(heap);
}

s32 NNS_SndHeapSaveState(NNSSndHeapHandle heap)
{
    if (!NNS_FndRecordStateForFrmHeap(heap->frameHeap, heap->sections.count))
        return -1;
    if (!NNSi_SndHeapNewSection(heap)) {
        NNS_FndFreeByStateToFrmHeap(heap->frameHeap, 0);
        return -1;
    }
    return heap->sections.count - 1;
}

void* NNS_SndHeapAlloc(NNSSndHeapHandle heap, u32 size, NNSSndHeapDisposeCallback callback, u32 data1, u32 data2)
{
    u32 wholeSize = sizeof(NNSiSndHeapBlock) + ((size + (BLOCK_ALIGNMENT - 1)) & ~(BLOCK_ALIGNMENT - 1));
    NNSiSndHeapBlock* block = (NNSiSndHeapBlock*)NNS_FndAllocFromFrmHeapEx(heap->frameHeap, wholeSize, BLOCK_ALIGNMENT);
    if (block == NULL)
        return NULL;
    NNSiSndHeapSection* section = getLastSection(heap);
    block->size = size;
    block->callback = callback;
    block->data1 = data1;
    block->data2 = data2;
    NNS_FndAppendListObject(&section->blocks, block);
    return block + 1;
}

void NNS_SndHeapClear(NNSSndHeapHandle heap)
{
    bool wasCalled = false;
    NNSiSndHeapSection* section;
    while ((section = getLastSection(heap)) != NULL) {
        if (disposeBlocks(section))
            wasCalled = true;
        NNS_FndRemoveListObject(&heap->sections, section);
    }
    NNS_FndFreeToFrmHeap(heap->frameHeap, NNS_FND_FRMHEAP_FREE_ALL);
    if (wasCalled)
        NNSi_SndHeapWaitForCommands();
    NNSi_SndHeapNewSection(heap);
}

void NNS_SndHeapDestroy(NNSSndHeapHandle heap)
{
    NNS_SndHeapClear(heap);
    NNS_FndDestroyFrmHeap(heap->frameHeap);
}

NNSSndHeapHandle NNS_SndHeapCreate(void* start, u32 size)
{
    u32 end = (u32)start + size;
    u32 aligned = ((u32)start + 3) & ~3;
    if (aligned > end)
        return NULL;
    size = end - aligned;
    if (size < sizeof(NNSSndHeap))
        return NULL;
    NNSSndHeap* heap = (NNSSndHeap*)aligned;
    NNSFndHeapHandle frameHeap = NNS_FndCreateFrmHeapEx(heap + 1, size - sizeof(NNSSndHeap), 0);
    if (frameHeap == NULL)
        return NULL;
    if (!NNSi_SndHeapInit(heap, frameHeap)) {
        NNS_FndDestroyFrmHeap(frameHeap);
        return NULL;
    }
    return heap;
}
