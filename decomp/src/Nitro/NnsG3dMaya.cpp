#include "Nitro/G3dInternal.hpp"

// Models from Maya: how they count the scales of joints and turn their textures.

extern "C" {
void NNSi_G3dTexMtxMaya_SRT(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_RT(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_ST(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_T(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_SR(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_R(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_S(MtxFx44* m, const NNSG3dMatAnmResult* anm);
void NNSi_G3dTexMtxMaya_None(MtxFx44* m, const NNSG3dMatAnmResult* anm);

// By the flags NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE, ROT_ZERO and TRANS_ZERO.
extern void (*const NNSi_G3dTexMtxMayaFuncs[8])(MtxFx44* m, const NNSG3dMatAnmResult* anm) = {
    NNSi_G3dTexMtxMaya_SRT,
    NNSi_G3dTexMtxMaya_RT,
    NNSi_G3dTexMtxMaya_ST,
    NNSi_G3dTexMtxMaya_T,
    NNSi_G3dTexMtxMaya_SR,
    NNSi_G3dTexMtxMaya_R,
    NNSi_G3dTexMtxMaya_S,
    NNSi_G3dTexMtxMaya_None
};
}

// ---------------------------------------------------------------- texture matrices

// The texture turns around its center, and its bottom left corner stays where it is when it is scaled. Coordinates count
// texels, so that a rotation needs the ratio of width and height. The last row is in 1/16 texels.
static inline void calcTexMtx(MtxFx44* m, const NNSG3dMatAnmResult* anm, bool isScaled, bool isTurned, bool isMoved)
{
    fx32 scaleS = isScaled ? anm->scaleS : FX32(1);
    fx32 scaleT = isScaled ? anm->scaleT : FX32(1);
    fx32 sinS = isTurned ? FX_MulDown(scaleS, anm->sinR) : 0;
    fx32 cosS = isTurned ? FX_MulDown(scaleS, anm->cosR) : scaleS;
    fx32 sinT = isTurned ? FX_MulDown(scaleT, anm->sinR) : 0;
    fx32 cosT = isTurned ? FX_MulDown(scaleT, anm->cosR) : scaleT;
    fx32 width = anm->origWidth << 12;
    fx32 height = anm->origHeight << 12;

    if (isTurned)
        FX_DivAsync(height, width);
    m->m[0][0] = cosS;
    m->m[1][1] = cosT;
    if (isTurned) {
        m->m[0][1] = -sinT * FX_GetDivResult() >> 12;
        FX_DivAsync(width, height);
    } else {
        m->m[0][1] = 0;
    }

    fx32 x = anm->origWidth * (scaleS - (sinS + cosS)) << 3;
    fx32 y = anm->origHeight * (sinT - cosT - scaleT + FX32(2)) << 3;
    if (isMoved) {
        x -= anm->origWidth * (fx32)((fx64)scaleS * anm->transS >> 8);
        y += anm->origHeight * (fx32)((fx64)scaleT * anm->transT >> 8);
    }
    m->m[3][0] = x;
    m->m[3][1] = y;
    m->m[1][0] = isTurned ? sinS * FX_GetDivResult() >> 12 : 0;
}

void NNSi_G3dTexMtxMaya_T(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, false, false, true); }
void NNSi_G3dTexMtxMaya_ST(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, true, false, true); }
void NNSi_G3dTexMtxMaya_RT(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, false, true, true); }
void NNSi_G3dTexMtxMaya_None(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, false, false, false); }
void NNSi_G3dTexMtxMaya_S(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, true, false, false); }
void NNSi_G3dTexMtxMaya_R(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, false, true, false); }
void NNSi_G3dTexMtxMaya_SR(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, true, true, false); }
void NNSi_G3dTexMtxMaya_SRT(MtxFx44* m, const NNSG3dMatAnmResult* anm) { calcTexMtx(m, anm, true, true, true); }

void NNSi_G3dSendTexSRTMaya(NNSG3dMatAnmResult* result)
{
    struct {
        u32 mode;
        MtxFx44 m;
        u32 modeAfter;
    } parameters;
    u32 command = result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET ? G3OP_MTX_LOAD_4x4 : G3OP_MTX_MULT_4x4;
    MtxFx44& m = parameters.m;

    parameters.mode = GX_MTXMODE_TEXTURE;
    parameters.modeAfter = GX_MTXMODE_POSITION_VECTOR;
    m.m[0][2] = m.m[0][3] = 0;
    m.m[1][2] = m.m[1][3] = 0;
    m.m[2][0] = m.m[2][1] = m.m[2][2] = m.m[2][3] = 0;
    m.m[3][2] = 0;
    m.m[3][3] = FX32(1);
    NNSi_G3dTexMtxMayaFuncs[result->flag & 7](&m, result);

    if (result->magW != FX32(1)) {
        m.m[0][0] = FX_MulDown(result->magW, m.m[0][0]);
        m.m[0][1] = FX_MulDown(result->magW, m.m[0][1]);
        m.m[3][0] = FX_MulDown(result->magW, m.m[3][0]);
    }
    if (result->magH != FX32(1)) {
        m.m[1][0] = FX_MulDown(result->magH, m.m[1][0]);
        m.m[1][1] = FX_MulDown(result->magH, m.m[1][1]);
        m.m[3][1] = FX_MulDown(result->magH, m.m[3][1]);
    }
    NNS_G3dGeBufferOP_N(G3OP_PACK(G3OP_MTX_MODE, command, G3OP_MTX_MODE, G3OP_NOP), (const u32*)&parameters,
                        sizeof(parameters) / 4);
}

// ---------------------------------------------------------------- joints

// A joint can take its parent's scale back: that one is kept for it. The scale's inverse stands behind it.
void NNSi_G3dGetJointScaleMaya(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag)
{
    u32 options = command[NNS_G3D_SBC_NODEDESC_FLAGS];
    if (flag & NNS_G3D_RESNODE_SCALE_ONE) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE;
        if (options & NNS_G3D_SBC_NODEDESC_MAYASSC_PARENT)
            NNSi_G3dSetBit(NNS_G3dRS->isScaleCacheOne, command[1]);
    } else {
        result->scale.x = scale[0];
        result->scale.y = scale[1];
        result->scale.z = scale[2];
        if (options & NNS_G3D_SBC_NODEDESC_MAYASSC_PARENT) {
            NNSi_G3dClearBit(NNS_G3dRS->isScaleCacheOne, command[1]);
            VecFx32& invScale = NNSi_G3dScaleCache[command[1]].invScale;
            invScale.x = scale[3];
            invScale.y = scale[4];
            invScale.z = scale[5];
        }
    }
    if (options & NNS_G3D_SBC_NODEDESC_MAYASSC_APPLY) {
        u32 parent = command[2];
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_MAYA_SSC;
        if (NNSi_G3dGetBit(NNS_G3dRS->isScaleCacheOne, parent))
            result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALEEX0_ONE;
        else
            result->scaleEx0 = NNSi_G3dScaleCache[parent].invScale;
    }
    result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALEEX1_ONE;
}

void NNSi_G3dSendJointSRTMaya(const NNSG3dJntAnmResult* result)
{
    bool hasToMove = !(result->flag & NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO);
    if (result->flag & NNS_G3D_JNTANM_RESULTFLAG_MAYA_SSC && !(result->flag & NNS_G3D_JNTANM_RESULTFLAG_SCALEEX0_ONE)) {
        if (hasToMove) {
            NNS_G3dGeTranslateVec(&result->trans);
            hasToMove = false;
        }
        NNS_G3dGeScaleVec(&result->scaleEx0);
    }
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO)) {
        if (hasToMove)
            NNS_G3dGeMultMtx43((const MtxFx43*)&result->rot);           // the translation stands behind it
        else
            NNS_G3dGeMultMtx33(&result->rot);
    } else if (hasToMove) {
        NNS_G3dGeTranslateVec(&result->trans);
    }
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE))
        NNS_G3dGeScaleVec(&result->scale);
}
