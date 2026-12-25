#include "Nitro/G3dInternal.hpp"

extern "C" {
// Marks what the animations of a list move. NNS_G3dDraw doesn't look at the others at all.
void NNSi_G3dUpdateHints(u32* bits, const NNSG3dAnmObj* object)
{
    for (; object != NULL; object = object->next) {
        for (s32 i = 0; i < object->numMapData; i++) {
            if (object->mapData[i] & NNS_G3D_ANMOBJ_MAPDATA_EXIST)
                NNSi_G3dSetBit(bits, i);
        }
    }
}
}

static inline void sendMaterial(const NNSG3dResMatData* mat)
{
    struct {
        u32 diffAmb;
        u32 specEmi;
        u32 polyAttr;
        u32 command;                    // the next one, for what follows
        u32 texImageParam;
        u32 texPlttBase;
    } parameters;
    parameters.diffAmb = mat->diffAmb;
    parameters.specEmi = mat->specEmi;
    parameters.polyAttr = mat->polyAttr;
    if (mat->flag & NNS_G3D_MATFLAG_WIREFRAME)
        parameters.polyAttr &= ~GX_POLYGON_ATTR_ALPHA_MASK;
    parameters.command = G3OP_PACK(G3OP_TEXIMAGE_PARAM, G3OP_TEXPLTT_BASE, G3OP_NOP, G3OP_NOP);
    parameters.texImageParam = mat->texImageParam;
    parameters.texPlttBase = mat->texPlttBase;
    NNS_G3dGeBufferOP_N(G3OP_PACK(G3OP_DIF_AMB, G3OP_SPE_EMI, G3OP_POLYGON_ATTR, G3OP_NOP), (const u32*)&parameters,
                        sizeof(parameters) / 4);
}

static inline void sendTextureMatrix(const NNSG3dResMatData* mat, NNSG3dSendTexSRTFunc send)
{
    NNSG3dMatAnmResult result;
    const fx32* at = (const fx32*)(mat + 1);

    result.flag = NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET;
    result.origWidth = mat->origWidth;
    result.origHeight = mat->origHeight;
    result.magW = mat->magW;
    result.magH = mat->magH;
    if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_SCALE_ONE) {
        result.flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE;
    } else {
        result.scaleS = *at++;
        result.scaleT = *at++;
    }
    if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_ROT_ZERO) {
        result.flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO;
    } else {
        const fx16* rotation = (const fx16*)at++;
        result.sinR = rotation[0];
        result.cosR = rotation[1];
    }
    if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_TRANS_ZERO) {
        result.flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO;
    } else {
        result.transS = at[0];
        result.transT = at[1];
    }
    send(&result);
}

extern "C" {
// One shape alone, without the model's commands and without animations.
void NNS_G3dDraw1Mat1Shp(const NNSG3dResMdl* mdl, u32 matID, u32 shpID, BOOL sendMat)
{
    fx32 scale = mdl->info.posScale;
    if (scale != FX32(1))
        NNS_G3dGeScale(scale, scale, scale);

    if (sendMat) {
        const NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(mdl), matID);
        if (!(mat->polyAttr & GX_POLYGON_ATTR_ALPHA_MASK))
            return;                     // nothing to be seen; the scale stays
        sendMaterial(mat);
        if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_USE)
            sendTextureMatrix(mat, NNSi_G3dSendTexSRTFuncs[mdl->info.texMtxMode]);
    }

    const NNSG3dResShpData* shp = NNS_G3dGetShpDataByIdx(NNS_G3dGetShp(mdl), shpID);
    NNS_G3dGeSendDL((const u8*)shp + shp->ofsDL, shp->sizeDL);

    fx32 invScale = mdl->info.invPosScale;
    if (invScale != FX32(1))
        NNS_G3dGeScale(invScale, invScale, invScale);
}

void NNS_G3dGeUseFastDma(s32 use)
{
    NNSi_G3dFastDma = use;
}
}
