// ov127
#include "Minigame/TextureMemory.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"

namespace Minigame {

#define SLOT_SIZE 0x20000               // the hardware's: a bank of video memory
#define BLOCK_TEXTURE_LIMIT 0x60000     // the hardware reads the second part of textures of blocks from slot 1: the first half
                                        // for those in slot 0, the other one for those in slot 2. Slot 3 can't have any
#define ALIGN16(size) (((size) + 15) & 0xFFF0)

// What is left of the stretches: textures of blocks take from the start, all others from the end.
u32 paletteStart;
u32 paletteEnd;
u32 slot0Start;
u32 slot0End;
u32 blockIndex0Start;                   // in slot 1
u32 blockIndex0End;
u32 blockIndex2Start;
u32 blockIndex2End;
u32 slot2Start;                         // and slot 3
u32 slot2End;

void onTextureMemoryError()
{
}

void initTextureMemory()
{
    u32 banks = GX_GetBankForTex();
    paletteStart = 0;
    paletteEnd = GX_GetSizeOfTexPltt();
    slot0Start = blockIndex0Start = blockIndex2Start = slot2Start = 0;
    slot0End = blockIndex0End = blockIndex2End = slot2End = 0;

    s32 slots = 0;
    switch (banks) {
    case GX_VRAM_A:
        slot0Start = 0;
        slot0End = SLOT_SIZE;
        blockIndex0Start = blockIndex0End = 0;
        blockIndex2Start = blockIndex2End = 0;
        slot2Start = slot2End = 0;
        slots = 1;
        break;
    case GX_VRAM_A | GX_VRAM_B:
        slot0Start = 0;
        slot0End = SLOT_SIZE;
        blockIndex0Start = SLOT_SIZE;
        blockIndex0End = SLOT_SIZE + SLOT_SIZE / 2;
        blockIndex2Start = SLOT_SIZE + SLOT_SIZE / 2;
        blockIndex2End = 2 * SLOT_SIZE;
        slot2Start = slot2End = 0;
        slots = 2;
        break;
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
        slot0Start = 0;
        slot0End = SLOT_SIZE;
        blockIndex0Start = SLOT_SIZE;
        blockIndex0End = SLOT_SIZE + SLOT_SIZE / 2;
        blockIndex2Start = SLOT_SIZE + SLOT_SIZE / 2;
        blockIndex2End = 2 * SLOT_SIZE;
        slot2Start = 2 * SLOT_SIZE;
        slot2End = 4 * SLOT_SIZE;
        slots = 4;
        break;
    default:
        OS_Terminate();
        break;
    }

    NNS_GfdInitFrmTexVramManager(slots, true);
    NNS_GfdInitFrmPlttVramManager(paletteEnd, true);
    NNS_GfdDefaultFuncAllocTexVram = allocateTextureKey;
    NNS_GfdDefaultFuncAllocPlttVram = allocatePaletteKey;
    onTextureMemoryError();
}

u32 allocatePaletteKey(u32 size, BOOL is4Pltt, u32 fromStart)
{
    return ((allocatePaletteMemory(size, is4Pltt) >> 3) & 0xFFFF) | (size >> 3) << 16;
}

u32 allocateTextureKey(u32 size, BOOL is4x4, u32 fromStart)
{
    u32 address;
    u32 indexAddress;
    if (is4x4)
        allocateBlockTextureMemory(&address, &indexAddress, size);
    else
        allocateTextureMemory(&address, size);
    return ((address >> 3) & 0xFFFF) | (size >> 4) << 16 | is4x4 << 31;
}

u32 allocatePaletteMemory(u32 size, BOOL fromStart)
{
    if (fromStart) {
        u32 address = paletteStart;
        paletteStart += ALIGN16(size);
        if (paletteStart < paletteEnd)
            return address;
        paletteStart = address;
    } else {
        u32 lastEnd = paletteEnd;
        paletteEnd -= ALIGN16(size);
        if (paletteStart < paletteEnd)
            return paletteEnd;
        paletteEnd = lastEnd;
    }
    OS_Terminate();
    return 0;
}

// From one of two stretches that belong together: where less room for textures of blocks gets lost.
static inline bool allocateFromEnds(u32* address, u32 size, u32 start, u32* end, u32 indexStart, u32* indexEnd)
{
    u32 room = *end - start;
    u32 indexRoom = *indexEnd - indexStart;
    if (room >= size && !(indexRoom >= size && (indexRoom - size) * 2 > room - size)) {
        *address = *end - size;
        *end = *address;
        return true;
    }
    if (indexRoom >= size) {
        *address = *indexEnd - size;
        *indexEnd = *address;
        return true;
    }
    return false;
}

void allocateTextureMemory(u32* address, u32 size)
{
    if (allocateFromEnds(address, size, slot2Start, &slot2End, blockIndex2Start, &blockIndex2End))
        return;
    if (allocateFromEnds(address, size, slot0Start, &slot0End, blockIndex0Start, &blockIndex0End))
        return;
    onTextureMemoryError();
    OS_Terminate();
    *address = 0;
}

void allocateBlockTextureMemory(u32* address, u32* indexAddress, u32 size)
{
    if (slot0Start + size <= slot0End && blockIndex0Start + size / 2 <= blockIndex0End) {
        *address = slot0Start;
        *indexAddress = blockIndex0Start;
        slot0Start += size;
        blockIndex0Start += size / 2;
        return;
    }
    u32 end = slot2Start + size;
    if (end <= slot2End && end <= BLOCK_TEXTURE_LIMIT && blockIndex2Start + size / 2 <= blockIndex2End) {
        *address = slot2Start;
        *indexAddress = blockIndex2Start;
        slot2Start += size;
        blockIndex2Start += size / 2;
        return;
    }
    onTextureMemoryError();
    OS_Terminate();
    *address = 0;
    *indexAddress = SLOT_SIZE;
}

}
