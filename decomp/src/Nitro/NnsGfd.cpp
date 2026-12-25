#include "Nitro/G3d.hpp"

// Gives out the video memory of textures and palettes, from both ends of what is free. It comes back all at once, by going
// back to a state that was kept. A key is the address in 8 bytes, and above it the size.

#define ALLOC_FAILED 0
#define ROUND_UP(size, unit) (((size) + ((unit) - 1)) & ~((unit) - 1))

// ---------------------------------------------------------------- before a manager is set

extern "C" {
s32 NNSi_GfdNoFreeTexVram(u32 key);
u32 NNSi_GfdNoAllocTexVram(u32 size, BOOL is4x4, u32 fromStart);
s32 NNSi_GfdNoFreePlttVram(u32 key);
u32 NNSi_GfdNoAllocPlttVram(u32 size, BOOL is4Pltt, u32 fromStart);

u32 (*NNS_GfdDefaultFuncAllocTexVram)(u32 size, BOOL is4x4, u32 fromStart) = NNSi_GfdNoAllocTexVram;
s32 (*NNS_GfdDefaultFuncFreeTexVram)(u32 key) = NNSi_GfdNoFreeTexVram;
u32 (*NNS_GfdDefaultFuncAllocPlttVram)(u32 size, BOOL is4Pltt, u32 fromStart) = NNSi_GfdNoAllocPlttVram;
s32 (*NNS_GfdDefaultFuncFreePlttVram)(u32 key) = NNSi_GfdNoFreePlttVram;

s32 NNSi_GfdNoFreeTexVram(u32 key)
{
    return -1;
}

u32 NNSi_GfdNoAllocTexVram(u32 size, BOOL is4x4, u32 fromStart)
{
    return ALLOC_FAILED;
}

s32 NNSi_GfdNoFreePlttVram(u32 key)
{
    return -1;
}

u32 NNSi_GfdNoAllocPlttVram(u32 size, BOOL is4Pltt, u32 fromStart)
{
    return ALLOC_FAILED;
}
}

// ---------------------------------------------------------------- textures

// Compressed textures lie in the slots 0 and 2 only; slot 1 has one half for what comes with those of either.
enum TexRegionID {
    TEX_REGION_SLOT_0,
    TEX_REGION_INDEX_OF_SLOT_0,
    TEX_REGION_INDEX_OF_SLOT_2,
    TEX_REGION_SLOT_2,
    TEX_REGION_SLOT_3,
    TEX_REGION_COUNT
};

struct NNSiGfdTexRegion {
    u32 start;                          // what is free
    u32 end;
    BOOL active;
    BOOL isHalfSlot;
    u16 id;                             // TexRegionID
    u16 unk12;
    u32 address;
};
CHECK_SIZEOF(NNSiGfdTexRegion, 0x18);

struct NNSiGfdTexVramState {
    struct {
        u32 start;
        u32 end;
    } regions[TEX_REGION_COUNT];
};

#define TEX_SIZE_MAX 0x7FFF0
#define TEX_REGION(id, isHalfSlot, address) { 0xFFFFFFFF, 0xFFFFFFFF, false, isHalfSlot, id, 0xFFFF, address }

extern "C" {
extern NNSiGfdTexRegion NNSi_GfdTexRegions[TEX_REGION_COUNT];
NNSiGfdTexRegion* NNSi_Gfd4x4TexRegions[2] = {
    &NNSi_GfdTexRegions[TEX_REGION_SLOT_0],
    &NNSi_GfdTexRegions[TEX_REGION_SLOT_2]
};
NNSiGfdTexRegion* NNSi_GfdTexSearchOrder[TEX_REGION_COUNT] = {
    &NNSi_GfdTexRegions[TEX_REGION_SLOT_3],
    &NNSi_GfdTexRegions[TEX_REGION_SLOT_2],
    &NNSi_GfdTexRegions[TEX_REGION_SLOT_0],
    &NNSi_GfdTexRegions[TEX_REGION_INDEX_OF_SLOT_2],
    &NNSi_GfdTexRegions[TEX_REGION_INDEX_OF_SLOT_0]
};
NNSiGfdTexRegion NNSi_GfdTexRegions[TEX_REGION_COUNT] = {
    TEX_REGION(TEX_REGION_SLOT_0, false, 0),
    TEX_REGION(TEX_REGION_INDEX_OF_SLOT_0, true, 0x20000),
    TEX_REGION(TEX_REGION_INDEX_OF_SLOT_2, true, 0x30000),
    TEX_REGION(TEX_REGION_SLOT_2, false, 0x40000),
    TEX_REGION(TEX_REGION_SLOT_3, false, 0x60000)
};
u16 NNSi_GfdTexSlots;

void NNSi_GfdSetTextNrmSearchArray(s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
}

static inline bool hasRoom(const NNSiGfdTexRegion* region, u32 size)
{
    return region->active && region->end - region->start >= size;
}

static inline NNSiGfdTexRegion* getIndexRegion(const NNSiGfdTexRegion* region)
{
    switch (region->id) {
    case TEX_REGION_SLOT_0:
        return &NNSi_GfdTexRegions[TEX_REGION_INDEX_OF_SLOT_0];
    case TEX_REGION_SLOT_2:
        return &NNSi_GfdTexRegions[TEX_REGION_INDEX_OF_SLOT_2];
    }
    return NULL;
}

static inline bool allocNormal(u32 size, u32& address)
{
    for (s32 i = 0; i < TEX_REGION_COUNT; i++) {
        NNSiGfdTexRegion* region = NNSi_GfdTexSearchOrder[i];
        if (hasRoom(region, size)) {
            region->end -= size;
            address = region->address + region->end;
            return true;
        }
    }
    return false;
}

static inline bool alloc4x4(u32 size, u32& address)
{
    u32 indexSize = size / 2;
    for (s32 i = 0; i < 2; i++) {
        NNSiGfdTexRegion* region = NNSi_Gfd4x4TexRegions[i];
        if (!hasRoom(region, size))
            continue;
        NNSiGfdTexRegion* index = getIndexRegion(region);
        if (hasRoom(index, indexSize)) {
            address = region->address + region->start;
            region->start += size;
            index->start += indexSize;
            return true;
        }
    }
    return false;
}

extern "C" {

void NNS_GfdSetFrmTexVramState(const void* kept)
{
    const NNSiGfdTexVramState* state = (const NNSiGfdTexVramState*)kept;
    for (s32 i = 0; i < TEX_REGION_COUNT; i++) {
        NNSi_GfdTexRegions[i].start = state->regions[i].start;
        NNSi_GfdTexRegions[i].end = state->regions[i].end;
    }
}

void NNS_GfdGetFrmTexVramState(void* kept)
{
    NNSiGfdTexVramState* state = (NNSiGfdTexVramState*)kept;
    for (s32 i = 0; i < TEX_REGION_COUNT; i++) {
        state->regions[i].start = NNSi_GfdTexRegions[i].start;
        state->regions[i].end = NNSi_GfdTexRegions[i].end;
    }
}

s32 NNS_GfdFreeFrmTexVram(u32 key)
{
    return 0;
}

u32 NNS_GfdAllocFrmTexVram(u32 size, BOOL is4x4, u32 fromStart)
{
    size = size == 0 ? 16 : ROUND_UP(size, 16);
    if (size >= TEX_SIZE_MAX)
        return ALLOC_FAILED;
    u32 address;
    bool done = is4x4 ? alloc4x4(size, address) : allocNormal(size, address);
    if (!done)
        return ALLOC_FAILED;
    return (address >> 3 & 0xFFFF) | size >> 4 << 16 | is4x4 << 31;
}

void NNS_GfdResetFrmTexVramState()
{
    s32 count = NNSi_GfdTexSlots;
    if (count > 1)
        count++;                        // slot 1 is two regions
    for (s32 i = 0; i < TEX_REGION_COUNT; i++) {
        NNSiGfdTexRegion* region = &NNSi_GfdTexRegions[i];
        region->active = i < count;
        region->start = 0;
        region->end = region->isHalfSlot ? 0x10000 : 0x20000;
    }
}

void NNS_GfdInitFrmTexVramManager(u16 slots, s32 useAsDefault)
{
    if (slots <= 2)
        NNSi_GfdSetTextNrmSearchArray(TEX_REGION_SLOT_3, TEX_REGION_SLOT_2, TEX_REGION_INDEX_OF_SLOT_2, TEX_REGION_SLOT_0,
                                      TEX_REGION_INDEX_OF_SLOT_0);
    else
        NNSi_GfdSetTextNrmSearchArray(TEX_REGION_SLOT_3, TEX_REGION_SLOT_2, TEX_REGION_SLOT_0, TEX_REGION_INDEX_OF_SLOT_2,
                                      TEX_REGION_INDEX_OF_SLOT_0);
    NNSi_GfdTexSlots = slots;
    NNS_GfdResetFrmTexVramState();
    if (useAsDefault) {
        NNS_GfdDefaultFuncAllocTexVram = NNS_GfdAllocFrmTexVram;
        NNS_GfdDefaultFuncFreeTexVram = NNS_GfdFreeFrmTexVram;
    }
}

// Where textures that aren't compressed go, the best place first.
void NNSi_GfdSetTextNrmSearchArray(s32 first, s32 second, s32 third, s32 fourth, s32 fifth)
{
    NNSi_GfdTexSearchOrder[0] = &NNSi_GfdTexRegions[first];
    NNSi_GfdTexSearchOrder[1] = &NNSi_GfdTexRegions[second];
    NNSi_GfdTexSearchOrder[2] = &NNSi_GfdTexRegions[third];
    NNSi_GfdTexSearchOrder[3] = &NNSi_GfdTexRegions[fourth];
    NNSi_GfdTexSearchOrder[4] = &NNSi_GfdTexRegions[fifth];
}
}

// ---------------------------------------------------------------- palettes

struct NNSiGfdPlttVramState {
    u32 start;                          // what is free
    u32 end;
};

#define PLTT_SIZE_MAX 0x7FFF8
#define PLTT4_END 0x10000               // palettes of 4 colors can't lie behind this

extern "C" {
NNSiGfdPlttVramState NNSi_GfdPlttFree;
u32 NNSi_GfdPlttSize;
}

// What is missing to the next place where a palette may start.
static inline u32 getPaddingUp(u32 address, BOOL is4Pltt)
{
    return is4Pltt ? (8 - (address & 7)) & 7 : (16 - (address & 15)) & 15;
}

static inline u32 getPaddingDown(u32 address, BOOL is4Pltt)
{
    return is4Pltt ? address & 7 : address & 15;
}

static inline bool allocFromStart(u32 size, BOOL is4Pltt, u32& address)
{
    u32 start = NNSi_GfdPlttFree.start;
    u32 padding = getPaddingUp(start, is4Pltt);
    u32 all = size + padding;
    if (NNSi_GfdPlttFree.end - start < all)
        return false;
    if (is4Pltt && start + all > PLTT4_END)
        return false;
    NNSi_GfdPlttFree.start += all;
    address = start + padding;
    return true;
}

static inline bool allocFromEnd(u32 size, BOOL is4Pltt, u32& address)
{
    u32 end = NNSi_GfdPlttFree.end;
    if (end < size)
        return false;
    u32 all = size + getPaddingDown(end - size, is4Pltt);
    if (end - NNSi_GfdPlttFree.start < all)
        return false;
    if (is4Pltt && end > PLTT4_END)
        return false;
    NNSi_GfdPlttFree.end -= all;
    address = NNSi_GfdPlttFree.end;
    return true;
}

extern "C" {

void NNS_GfdResetFrmPlttVramState()
{
    NNSi_GfdPlttFree.start = 0;
    NNSi_GfdPlttFree.end = NNSi_GfdPlttSize;
}

void NNS_GfdSetFrmPlttVramState(const void* state)
{
    NNSi_GfdPlttFree = *(const NNSiGfdPlttVramState*)state;
}

void NNS_GfdGetFrmPlttVramState(void* state)
{
    *(NNSiGfdPlttVramState*)state = NNSi_GfdPlttFree;
}

s32 NNS_GfdFreeFrmPlttVram(u32 key)
{
    return 0;
}

u32 NNS_GfdAllocFrmPlttVram(u32 size, BOOL is4Pltt, u32 fromStart)
{
    size = size == 0 ? 8 : ROUND_UP(size, 8);
    if (size >= PLTT_SIZE_MAX)
        return ALLOC_FAILED;
    u32 address;
    bool done = fromStart == 1 ? allocFromStart(size, is4Pltt, address) : allocFromEnd(size, is4Pltt, address);
    if (!done)
        return ALLOC_FAILED;
    return (address >> 3 & 0xFFFF) | size >> 3 << 16;
}

void NNS_GfdInitFrmPlttVramManager(u32 size, s32 useAsDefault)
{
    NNSi_GfdPlttSize = size;
    NNS_GfdResetFrmPlttVramState();
    if (useAsDefault) {
        NNS_GfdDefaultFuncAllocPlttVram = NNS_GfdAllocFrmPlttVram;
        NNS_GfdDefaultFuncFreePlttVram = NNS_GfdFreeFrmPlttVram;
    }
}

}
