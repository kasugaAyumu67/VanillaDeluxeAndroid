#pragma once

#include "Nitro/G3d.hpp"

namespace End {

// Textures wait here for the vertical blank: a part of one is copied in each.
namespace Graphics {

struct CacheEntry {
    enum Type { TEXTURE, PALETTE };

    u32 address;                    // in the video memory
    void* data;
    u32 size;
    u8 type;                        // Type
};
CHECK_SIZEOF(CacheEntry, 0x10);

enum { CACHE_SIZE = 10 };

u32 getResourceIndex(NNSG3dResMdl* mdl, const char* name);      // of a material
u32 getResourceIndex(NNSG3dResDict* dict, const char* name);
u32 getPaletteAddress(NNSG3dResMatData* mat);
u32 getTextureAddress(NNSG3dResMatData* mat);

void loadTexPltt(void* src, u32 dest, u32 size);
void loadTex(void* src, u32 dest, u32 size);

bool cacheData(void* data, u32 address, u32 size, u8 type);     // CacheEntry::Type; false: it is full
// The offsets go to the place of the material's texture and palette. False when there was no room for all of it.
bool cacheModelTexture(NNSG3dResMdl* model, const char* name, void* tex, u32 texSize, void* pal, u32 palSize,
                       u32 texOfs, u32 palOfs);
bool hasCachedData();
void clearCache();
void initCache();
void endingVBlankHandler();

extern s32 cacheIndex;              // how many wait; the last one comes first
extern CacheEntry cache[CACHE_SIZE];
extern u32 maxLoadSize;             // for one frame

}

}
