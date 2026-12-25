#include "Nitro/G3dInternal.hpp"

// Changes the materials that a model's file holds, for all that use the file.

static inline NNSG3dResMatData* getMaterial(NNSG3dResMdl* mdl, u32 matID)
{
    return NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(mdl), matID);
}

extern "C" {
void NNS_G3dMdlSetMdlFogEnableFlagAll(NNSG3dResMdl* mdl, s32 enable)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlFogEnableFlag(mdl, i, enable);
}

void NNS_G3dMdlSetMdlAlphaAll(NNSG3dResMdl* mdl, s32 alpha)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlAlpha(mdl, i, alpha);
}

void NNS_G3dMdlSetMdlPolygonIDAll(NNSG3dResMdl* mdl, s32 polygonID)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlPolygonID(mdl, i, polygonID);
}

void NNS_G3dMdlSetMdlPolygonModeAll(NNSG3dResMdl* mdl, s32 mode)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlPolygonMode(mdl, i, mode);
}

void NNS_G3dMdlSetMdlLightEnableFlagAll(NNSG3dResMdl* mdl, s32 lights)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlLightEnableFlag(mdl, i, lights);
}

void NNS_G3dMdlSetMdlAmbAll(NNSG3dResMdl* mdl, u16 color)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlAmb(mdl, i, color);
}

void NNS_G3dMdlSetMdlDiffAll(NNSG3dResMdl* mdl, u16 color)
{
    for (u32 i = 0; i < mdl->info.numMat; i++)
        NNS_G3dMdlSetMdlDiff(mdl, i, color);
}

void NNS_G3dMdlSetMdlFogEnableFlag(NNSG3dResMdl* mdl, u32 matID, s32 enable)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    if (enable)
        mat->polyAttr |= GX_POLYGON_ATTR_MISC_FOG;
    else
        mat->polyAttr &= ~GX_POLYGON_ATTR_MISC_FOG;
}

void NNS_G3dMdlSetMdlAlpha(NNSG3dResMdl* mdl, u32 matID, s32 alpha)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->polyAttr = (mat->polyAttr & ~GX_POLYGON_ATTR_ALPHA_MASK) | alpha << 16;
}

void NNS_G3dMdlSetMdlPolygonID(NNSG3dResMdl* mdl, u32 matID, s32 polygonID)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->polyAttr = (mat->polyAttr & ~GX_POLYGON_ATTR_ID_MASK) | polygonID << 24;
}

void NNS_G3dMdlSetMdlPolygonMode(NNSG3dResMdl* mdl, u32 matID, s32 mode)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->polyAttr = (mat->polyAttr & ~GX_POLYGON_ATTR_MODE_MASK) | mode << 4;
}

void NNS_G3dMdlSetMdlLightEnableFlag(NNSG3dResMdl* mdl, u32 matID, s32 lights)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->polyAttr = (mat->polyAttr & ~GX_POLYGON_ATTR_LIGHTS_MASK) | lights;
}

// The bits above each color, for the vertex color and the table, stay.
void NNS_G3dMdlSetMdlEmi(NNSG3dResMdl* mdl, u32 matID, u16 color)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->specEmi = (mat->specEmi & ~(0x7FFF << 16)) | color << 16;
}

void NNS_G3dMdlSetMdlAmb(NNSG3dResMdl* mdl, u32 matID, u16 color)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->diffAmb = (mat->diffAmb & ~(0x7FFF << 16)) | color << 16;
}

void NNS_G3dMdlSetMdlDiff(NNSG3dResMdl* mdl, u32 matID, u16 color)
{
    NNSG3dResMatData* mat = getMaterial(mdl, matID);
    mat->diffAmb = (mat->diffAmb & ~0x7FFF) | color;
}

// Which bits of the polygon attributes are the model's own, not those for all models.
void NNSi_G3dModifyPolygonAttrMask(NNSG3dResMdl* mdl, s32 set, u32 mask)
{
    u32 count = mdl->info.numMat;
    for (u32 i = 0; i < count; i++) {
        NNSG3dResMatData* mat = getMaterial(mdl, i);
        if (set)
            mat->polyAttrMask |= mask;
        else
            mat->polyAttrMask &= ~mask;
    }
}

void NNSi_G3dModifyMatFlag(NNSG3dResMdl* mdl, s32 set, u32 flag)
{
    u32 count = mdl->info.numMat;
    for (u32 i = 0; i < count; i++) {
        NNSG3dResMatData* mat = getMaterial(mdl, i);
        if (set)
            mat->flag |= flag;
        else
            mat->flag &= ~flag;
    }
}
}
