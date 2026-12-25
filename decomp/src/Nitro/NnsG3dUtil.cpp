#include "Nitro/G3dInternal.hpp"

#define TEX_FLAG_4_COLORS 0x8000        // of the compressed textures' info: the file's palettes are for few colors

static inline bool loadTextures(NNSG3dResTex* tex)
{
    bool texPlaced = true;
    bool tex4x4Placed = true;
    bool plttPlaced = true;
    u32 texSize = NNS_G3dTexGetRequiredSize(tex);
    u32 tex4x4Size = NNS_G3dTex4x4GetRequiredSize(tex);
    u32 plttSize = NNS_G3dPlttGetRequiredSize(tex);
    u32 texKey = 0;
    u32 tex4x4Key = 0;
    u32 plttKey = 0;

    if (texSize != 0) {
        texKey = NNS_GfdDefaultFuncAllocTexVram(texSize, false, 0);
        if (texKey == 0)
            texPlaced = false;
    }
    if (tex4x4Size != 0) {
        tex4x4Key = NNS_GfdDefaultFuncAllocTexVram(tex4x4Size, true, 0);
        if (tex4x4Key == 0)
            tex4x4Placed = false;
    }
    if (plttSize != 0) {
        plttKey = NNS_GfdDefaultFuncAllocPlttVram(plttSize, tex->tex4x4Info.flag & TEX_FLAG_4_COLORS, 0);
        if (plttKey == 0)
            plttPlaced = false;
    }
    if (!texPlaced || !tex4x4Placed || !plttPlaced) {
        NNS_GfdDefaultFuncFreePlttVram(plttKey);
        NNS_GfdDefaultFuncFreeTexVram(tex4x4Key);
        NNS_GfdDefaultFuncFreeTexVram(texKey);
        return false;
    }
    NNS_G3dTexSetTexKey(tex, texKey, tex4x4Key);
    NNS_G3dPlttSetPlttKey(tex, plttKey);
    NNS_G3dTexLoad(tex, true);
    NNS_G3dPlttLoad(tex, true);
    return true;
}

extern "C" {
BOOL NNS_G3dResDefaultSetup(void* file)
{
    switch (*(u32*)file) {
    case NNS_FILE_SIGNATURE('B', 'M', 'D', '0'):
    case NNS_FILE_SIGNATURE('B', 'T', 'X', '0'): {
        NNSG3dResTex* tex = NNS_G3dGetTex(file);
        if (tex != NULL && !loadTextures(tex))
            return false;
        if (*(u32*)file == NNS_FILE_SIGNATURE('B', 'M', 'D', '0')) {
            NNSG3dResMdlSet* set = NNS_G3dGetMdlSet(file);
            if (tex != NULL)
                NNS_G3dBindMdlSet(set, tex);
        }
        return true;
    }
    case NNS_FILE_SIGNATURE('B', 'C', 'A', '0'):        // animations are ready as they are
    case NNS_FILE_SIGNATURE('B', 'V', 'A', '0'):
    case NNS_FILE_SIGNATURE('B', 'M', 'A', '0'):
    case NNS_FILE_SIGNATURE('B', 'T', 'P', '0'):
    case NNS_FILE_SIGNATURE('B', 'T', 'A', '0'):
        return true;
    }
    return false;
}

void NNS_G3dInit()
{
    G3X_Init();
    NNS_G3dGlbInit();
    // Interrupts from the geometry engine come when its FIFO is empty.
    REG_GXSTAT = (REG_GXSTAT & ~GXSTAT_FIFO_IRQ_MASK) | GXSTAT_FIFO_IRQ_EMPTY;
}

void NNS_G3dGetCurrentMtx(MtxFx43* m, MtxFx33* n)
{
    NNS_G3dGeFlushBuffer();

    // With no projection, the clip matrix is the position matrix.
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_PushMtx();
    G3_Identity();
    if (m != NULL) {
        MtxFx44 clip;
        NNSi_G3dWaitClipMtx(&clip);
        MTX_Copy44To43_(&clip, m);
    }
    if (n != NULL)
        NNSi_G3dWaitVectorMtx(n);
    G3_PopMtx(1);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}
}
