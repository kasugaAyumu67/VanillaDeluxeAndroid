#include "Nitro/G3dInternal.hpp"

// How a joint's scale, rotation and translation go together. That depends on the program a model was made with. In the
// basic way a joint's scale counts for all below it; in Softimage 3D's it doesn't turn with their rotations.

#define SCALE_EX_ONE (NNS_G3D_JNTANM_RESULTFLAG_SCALEEX0_ONE | NNS_G3D_JNTANM_RESULTFLAG_SCALEEX1_ONE)

extern "C" {
void NNSi_G3dGetJointScaleBasic(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag)
{
    if (flag & NNS_G3D_RESNODE_SCALE_ONE) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE;
    } else {
        result->scale.x = scale[0];
        result->scale.y = scale[1];
        result->scale.z = scale[2];
    }
    result->flag |= SCALE_EX_ONE;
}

void NNSi_G3dSendJointSRTBasic(const NNSG3dJntAnmResult* result)
{
    // The rotation and the translation follow each other, like the rows of a matrix.
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO)) {
        if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO))
            NNS_G3dGeMultMtx43((const MtxFx43*)&result->rot);
        else
            NNS_G3dGeTranslateVec(&result->trans);
    } else if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO)) {
        NNS_G3dGeMultMtx33(&result->rot);
    }
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE))
        NNS_G3dGeScaleVec(&result->scale);
}

// Softimage 3D doesn't turn textures.
void NNSi_G3dSendTexSRTSi3d(NNSG3dMatAnmResult* result)
{
    struct {
        u32 textureMode;
        MtxFx43 m;
        u32 positionMode;
    } parameters;
    MtxFx43& m = parameters.m;
    u32 command = result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET
                      ? G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_LOAD_4x3, G3OP_MTX_MODE, G3OP_NOP)
                      : G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_MULT_4x3, G3OP_MTX_MODE, G3OP_NOP);

    parameters.textureMode = GX_MTXMODE_TEXTURE;
    parameters.positionMode = GX_MTXMODE_POSITION_VECTOR;
    m.m[0][1] = m.m[0][2] = 0;
    m.m[1][0] = m.m[1][2] = 0;
    m.m[2][0] = m.m[2][1] = m.m[2][2] = 0;
    m.m[3][2] = 0;

    // The translation is in textures, the engine wants 1/16 texels.
    if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO) {
        m.m[3][0] = 0;
        m.m[3][1] = 0;
        if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE) {
            m.m[0][0] = FX32(1);
            m.m[1][1] = FX32(1);
        } else {
            m.m[0][0] = result->scaleS;
            m.m[1][1] = result->scaleT;
        }
    } else if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE) {
        m.m[3][0] = -(result->transS << 4) * result->origWidth;
        m.m[3][1] = -(result->transT << 4) * result->origHeight;
        m.m[0][0] = FX32(1);
        m.m[1][1] = FX32(1);
    } else {
        m.m[3][0] = -(fx32)((fx64)result->scaleS * result->transS >> 8) * result->origWidth;
        m.m[3][1] = -(fx32)((fx64)result->scaleT * result->transT >> 8) * result->origHeight;
        m.m[0][0] = result->scaleS;
        m.m[1][1] = result->scaleT;
    }

    if (result->magW != FX32(1)) {
        m.m[0][0] = FX_MulDown(result->magW, m.m[0][0]);
        m.m[3][0] = FX_MulDown(result->magW, m.m[3][0]);
    }
    if (result->magH != FX32(1)) {
        m.m[1][1] = FX_MulDown(result->magH, m.m[1][1]);
        m.m[3][1] = FX_MulDown(result->magH, m.m[3][1]);
    }
    NNS_G3dGeBufferOP_N(command, (const u32*)&parameters, sizeof(parameters) / 4);
}

// Also keeps what the scales of the node and all above it make together, for those below.
void NNSi_G3dGetJointScaleSi3d(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag)
{
    u32 node = command[1];
    u32 parent = command[2];

    if (flag & NNS_G3D_RESNODE_SCALE_ONE) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE;
        if (NNSi_G3dGetBit(NNS_G3dRS->isScaleCacheOne, parent)) {
            NNSi_G3dSetBit(NNS_G3dRS->isScaleCacheOne, node);
            result->flag |= SCALE_EX_ONE;
        } else {
            MIi_CpuCopy32(&NNSi_G3dScaleCache[parent], &NNSi_G3dScaleCache[node], sizeof(NNSiG3dScaleCache));
            MIi_CpuCopy32(&NNSi_G3dScaleCache[parent], &result->scaleEx0, sizeof(NNSiG3dScaleCache));
        }
        return;
    }

    // The file has the scale and 1 divided by it, like the cache.
    const NNSiG3dScaleCache* own = (const NNSiG3dScaleCache*)scale;
    result->scale.x = own->scale.x;
    result->scale.y = own->scale.y;
    result->scale.z = own->scale.z;
    if (NNSi_G3dGetBit(NNS_G3dRS->isScaleCacheOne, parent)) {
        MIi_CpuCopy32(own, &NNSi_G3dScaleCache[node], sizeof(NNSiG3dScaleCache));
        NNSi_G3dClearBit(NNS_G3dRS->isScaleCacheOne, node);
        result->flag |= SCALE_EX_ONE;
    } else {
        NNSiG3dScaleCache& all = NNSi_G3dScaleCache[node];
        const NNSiG3dScaleCache& above = NNSi_G3dScaleCache[parent];
        NNSi_G3dClearBit(NNS_G3dRS->isScaleCacheOne, node);
        all.scale.x = FX_MulDown(own->scale.x, above.scale.x);
        all.scale.y = FX_MulDown(own->scale.y, above.scale.y);
        all.scale.z = FX_MulDown(own->scale.z, above.scale.z);
        all.invScale.x = FX_MulDown(own->invScale.x, above.invScale.x);
        all.invScale.y = FX_MulDown(own->invScale.y, above.invScale.y);
        all.invScale.z = FX_MulDown(own->invScale.z, above.invScale.z);
        MIi_CpuCopy32(&above, &result->scaleEx0, sizeof(NNSiG3dScaleCache));
    }
}

// Takes the scales of the parents out, moves and turns, and puts them in again.
void NNSi_G3dSendJointSRTSi3d(const NNSG3dJntAnmResult* result)
{
    bool parentsOne = result->flag & SCALE_EX_ONE;
    bool transLeft = false;

    if (!parentsOne)
        NNS_G3dGeScaleVec(&result->scaleEx1);
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO)) {
        if (parentsOne) {
            transLeft = true;
        } else {
            VecFx32 trans;
            trans.x = FX_MulDown(result->trans.x, result->scaleEx0.x);
            trans.y = FX_MulDown(result->trans.y, result->scaleEx0.y);
            trans.z = FX_MulDown(result->trans.z, result->scaleEx0.z);
            NNS_G3dGeTranslateVec(&trans);
        }
    }
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO)) {
        if (transLeft)
            NNS_G3dGeMultMtx43((const MtxFx43*)&result->rot);
        else
            NNS_G3dGeMultMtx33(&result->rot);
    } else if (transLeft) {
        NNS_G3dGeTranslateVec(&result->trans);
    }
    if (!parentsOne)
        NNS_G3dGeScaleVec(&result->scaleEx0);
    if (!(result->flag & NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE))
        NNS_G3dGeScaleVec(&result->scale);
}
}
