#include "Nitro/G3dInternal.hpp"

// Brings a file's textures and palettes to video memory, and tells the materials of models where they are.

// Of an NNSG3dResDictTexToMatIdxData, an NNSG3dResTexInfo and the like.
#define FLAG_BOUND 1
#define FLAG_LOADED 1

#define KEY_ADDRESS(key) (((key) & 0xFFFF) << 3)

extern "C" {
void NNSi_G3dBindPltt(NNSG3dResMat* mat, NNSG3dResDictTexToMatIdxData* list, const NNSG3dResTex* tex,
                      const NNSG3dResDictPlttData* pltt);
BOOL NNSi_G3dBindMdlTex(NNSG3dResMdl* mdl, const NNSG3dResTex* tex);
void NNSi_G3dBindTex(NNSG3dResMat* mat, NNSG3dResDictTexToMatIdxData* list, const NNSG3dResTex* tex,
                     const NNSG3dResDictTexData* data);

BOOL NNS_G3dBindMdlSet(NNSG3dResMdlSet* set, const NNSG3dResTex* tex)
{
    BOOL found = true;
    for (u32 i = 0; i < set->dict.numEntry; i++) {
        NNSG3dResMdl* mdl = NNS_G3dGetMdlByIdx(set, i);
        found &= NNSi_G3dBindMdlTex(mdl, tex);
        found &= NNS_G3dBindMdlPltt(mdl, tex);
    }
    return found;
}

BOOL NNS_G3dBindMdlPltt(NNSG3dResMdl* mdl, const NNSG3dResTex* tex)
{
    NNSG3dResMat* mat = NNS_G3dGetMat(mdl);
    const NNSG3dResDict* names = (const NNSG3dResDict*)((const u8*)mat + mat->ofsDictPlttToMatList);
    const NNSG3dResDict* palettes = (const NNSG3dResDict*)((const u8*)tex + tex->plttInfo.ofsDict);
    BOOL found = true;

    for (u32 i = 0; i < names->numEntry; i++) {
        void* pltt = NNS_G3dGetResDataByName(palettes, NNS_G3dGetResNameByIdx(names, i));
        if (pltt == NULL) {
            found = false;
            continue;
        }
        NNSG3dResDictTexToMatIdxData* list = (NNSG3dResDictTexToMatIdxData*)NNS_G3dGetResDataByIdx(names, i);
        if (!(list->flag & FLAG_BOUND))
            NNSi_G3dBindPltt(mat, list, tex, (const NNSG3dResDictPlttData*)pltt);
    }
    return found;
}

void NNSi_G3dBindPltt(NNSG3dResMat* mat, NNSG3dResDictTexToMatIdxData* list, const NNSG3dResTex* tex,
                      const NNSG3dResDictPlttData* pltt)
{
    const u8* materials = (const u8*)mat + list->offset;
    u32 base = NNSi_G3dGetPlttBase(tex, pltt);
    for (u32 i = 0; i < list->numIdx; i++)
        NNS_G3dGetMatDataByIdx(mat, materials[i])->texPlttBase = base;
    list->flag |= FLAG_BOUND;
}

BOOL NNSi_G3dBindMdlTex(NNSG3dResMdl* mdl, const NNSG3dResTex* tex)
{
    NNSG3dResMat* mat = NNS_G3dGetMat(mdl);
    const NNSG3dResDict* names = (const NNSG3dResDict*)((const u8*)mat + mat->ofsDictTexToMatList);
    BOOL found = true;

    for (u32 i = 0; i < names->numEntry; i++) {
        void* data = NNS_G3dGetResDataByName(&tex->dict, NNS_G3dGetResNameByIdx(names, i));
        if (data == NULL) {
            found = false;
            continue;
        }
        NNSG3dResDictTexToMatIdxData* list = (NNSG3dResDictTexToMatIdxData*)NNS_G3dGetResDataByIdx(names, i);
        if (!(list->flag & FLAG_BOUND))
            NNSi_G3dBindTex(mat, list, tex, (const NNSG3dResDictTexData*)data);
    }
    return found;
}

void NNSi_G3dBindTex(NNSG3dResMat* mat, NNSG3dResDictTexToMatIdxData* list, const NNSG3dResTex* tex,
                     const NNSG3dResDictTexData* data)
{
    const u8* materials = (const u8*)mat + list->offset;
    u32 address = NNSi_G3dGetTexAddress(tex, data);
    for (u32 i = 0; i < list->numIdx; i++) {
        NNSG3dResMatData* material = NNS_G3dGetMatDataByIdx(mat, materials[i]);
        material->texImageParam |= data->texImageParam + address;
        s32 width = NNS_G3D_TEX_WIDTH(data->extraParam);
        s32 height = NNS_G3D_TEX_HEIGHT(data->extraParam);
        material->magW = NNSi_G3dGetTexMag(width, material->origWidth);
        material->magH = NNSi_G3dGetTexMag(height, material->origHeight);
    }
    list->flag |= FLAG_BOUND;
}

void NNS_G3dPlttLoad(NNSG3dResTex* tex, BOOL beginAndEnd)
{
    if (beginAndEnd)
        GX_BeginLoadTexPltt();
    GX_LoadTexPltt((const u8*)tex + tex->plttInfo.ofsPlttData, KEY_ADDRESS(tex->plttInfo.vramKey),
                   tex->plttInfo.sizePltt << 3);
    tex->plttInfo.flag |= FLAG_LOADED;
    if (beginAndEnd)
        GX_EndLoadTexPltt();
}

void NNS_G3dPlttSetPlttKey(NNSG3dResTex* tex, u32 key)
{
    tex->plttInfo.vramKey = key;
}

u32 NNS_G3dPlttGetRequiredSize(const NNSG3dResTex* tex)
{
    return tex->plttInfo.sizePltt << 3;
}

void NNS_G3dTexLoad(NNSG3dResTex* tex, BOOL beginAndEnd)
{
    if (beginAndEnd)
        GX_BeginLoadTex();

    u32 size = tex->texInfo.sizeTex << 3;
    if (size != 0) {
        GX_LoadTex((const u8*)tex + tex->texInfo.ofsTex, KEY_ADDRESS(tex->texInfo.vramKey), size);
        tex->texInfo.flag |= FLAG_LOADED;
    }

    size = tex->tex4x4Info.sizeTex << 3;
    if (size != 0) {
        const u8* texels = (const u8*)tex + tex->tex4x4Info.ofsTex;
        const u8* indices = (const u8*)tex + tex->tex4x4Info.ofsTexPlttIdx;
        u32 address = KEY_ADDRESS(tex->tex4x4Info.vramKey);

        // The palette indices of slot 0 are in the lower half of slot 1, those of slot 2 in the upper one.
        u32 indexAddress = (address & 0x1FFFF) / 2 + 0x20000 + ((address & 0x40000) >> 2);
        GX_LoadTex(texels, address, size);
        GX_LoadTex(indices, indexAddress, size / 2);
        tex->tex4x4Info.flag |= FLAG_LOADED;
    }

    if (beginAndEnd)
        GX_EndLoadTex();
}

void NNS_G3dTexSetTexKey(NNSG3dResTex* tex, u32 key, u32 key4x4)
{
    if (key != 0)
        tex->texInfo.vramKey = key;
    if (key4x4 != 0)
        tex->tex4x4Info.vramKey = key4x4;
}

u32 NNS_G3dTex4x4GetRequiredSize(const NNSG3dResTex* tex)
{
    return tex->tex4x4Info.sizeTex << 3;
}

u32 NNS_G3dTexGetRequiredSize(const NNSG3dResTex* tex)
{
    return tex->texInfo.sizeTex << 3;
}
}
