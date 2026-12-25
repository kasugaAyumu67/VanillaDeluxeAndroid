// ov008
#include "Ending/Graphics.hpp"
#include "Game/Game.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Std.hpp"

#define TEXTURE_FORMAT(texImageParam) (((texImageParam) & 0x1C000000) >> 26)

namespace End {

namespace Graphics {

u32 maxLoadSize = 0x4000;
s32 cacheIndex;
CacheEntry cache[CACHE_SIZE];

u32 getResourceIndex(NNSG3dResMdl* mdl, const char* name)
{
    return getResourceIndex(&NNS_G3dGetMat(mdl)->dict, name);
}

u32 getPaletteAddress(NNSG3dResMatData* mat)
{
    if (TEXTURE_FORMAT(mat->texImageParam) == GX_TEXFMT_PLTT4)
        return mat->texPlttBase << 3;
    return mat->texPlttBase << 4;
}

u32 getTextureAddress(NNSG3dResMatData* mat)
{
    return (mat->texImageParam & 0xFFFF) << 3;
}

u32 getResourceIndex(NNSG3dResDict* dict, const char* name)
{
    NNSG3dResName resName;
    resName.words[0] = 0;
    resName.words[1] = 0;
    resName.words[2] = 0;
    resName.words[3] = 0;
    strcpy(resName.name, name);
    return NNS_G3dGetResDictIdxByName(dict, &resName);
}

void loadTexPltt(void* src, u32 dest, u32 size)
{
    Game::flushDataCache(src, size);
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, dest, size);
    GX_EndLoadTexPltt();
}

void loadTex(void* src, u32 dest, u32 size)
{
    Game::flushDataCache(src, size);
    GX_BeginLoadTex();
    GX_LoadTex(src, dest, size);
    GX_EndLoadTex();
}

bool cacheData(void* data, u32 address, u32 size, u8 type)
{
    if (cacheIndex >= CACHE_SIZE)
        return false;
    CacheEntry& entry = cache[cacheIndex];
    entry.type = type;
    entry.data = data;
    entry.address = address;
    entry.size = size;
    cacheIndex++;
    return true;
}

bool cacheModelTexture(NNSG3dResMdl* model, const char* name, void* tex, u32 texSize, void* pal, u32 palSize,
                       u32 texOfs, u32 palOfs)
{
    NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), getResourceIndex(model, name));
    u32 texAddress = texOfs + getTextureAddress(mat);
    u32 palAddress = palOfs + getPaletteAddress(mat);

    s32 cached = true;
    while (texSize > maxLoadSize) {
        cached &= cacheData(tex, texAddress, maxLoadSize, CacheEntry::TEXTURE);
        tex = (u8*)tex + maxLoadSize;
        texAddress += maxLoadSize;
        texSize -= maxLoadSize;
    }
    cached &= cacheData(tex, texAddress, texSize, CacheEntry::TEXTURE);
    cached &= cacheData(pal, palAddress, palSize, CacheEntry::PALETTE);
    return cached;
}

bool hasCachedData()
{
    return cacheIndex > 0;
}

void endingVBlankHandler()
{
    if (cacheIndex <= 0)
        return;
    cacheIndex--;
    const CacheEntry& entry = cache[cacheIndex];
    switch (entry.type) {
    case CacheEntry::TEXTURE:
        loadTex(entry.data, entry.address, entry.size);
        break;
    case CacheEntry::PALETTE:
        loadTexPltt(entry.data, entry.address, entry.size);
        break;
    }
}

void clearCache()
{
    cacheIndex = 0;
}

void initCache()
{
    cacheIndex = 0;
}

}

}
