#include "Nitro/G3dInternal.hpp"

// Commands of models that are too rare for the CPU's fast memory. The others are in NnsG3dSbcDraw.cpp.

#define HALF_IN_16THS(size) (FX32(size) * 8)            // texture coordinates are in 1/16 texels

struct TexImageCommand {
    u32 command;
    u32 param;
};

// The matrix under the projection goes back, then come a new one and a scale.
struct BillboardCommands {
    u32 command;
    u32 popCount;
    u32 mtxMode;
    MtxFx43 m;
    VecFx32 scale;
};
CHECK_SIZEOF(BillboardCommands, 0x48);

#define BILLBOARD_COMMANDS G3OP_PACK(G3OP_MTX_POP, G3OP_MTX_MODE, G3OP_MTX_LOAD_4x3, G3OP_MTX_SCALE)
#define IDENTITY_43 { { { FX32(1), 0, 0 }, { 0, FX32(1), 0 }, { 0, 0, FX32(1) }, { 0, 0, 0 } } }

extern "C" {
NNSG3dSendJointSRTFunc NNSi_G3dSendJointFuncs[3] = {
    NNSi_G3dSendJointSRTBasic, NNSi_G3dSendJointSRTMaya, NNSi_G3dSendJointSRTSi3d
};
NNSG3dGetJointScaleFunc NNSi_G3dJointScaleFuncs[3] = {
    NNSi_G3dGetJointScaleBasic, NNSi_G3dGetJointScaleMaya, NNSi_G3dGetJointScaleSi3d
};
NNSG3dSendTexSRTFunc NNSi_G3dSendTexSRTFuncs[4] = {
    NNSi_G3dSendTexSRTMaya, NNSi_G3dSendTexSRTSi3d, NNSi_G3dSendTexSRT3dsMax, NNSi_G3dSendTexSRTXsi
};

TexImageCommand NNSi_G3dPrjMapTexImage = { G3OP_TEXIMAGE_PARAM, 0 };
TexImageCommand NNSi_G3dEnvMapTexImage = { G3OP_TEXIMAGE_PARAM, 0 };

// From -1 to 1 to the whole texture, once its size is in.
MtxFx44 NNSi_G3dPrjMapMtx = { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, FX32(16), 0 }, { 0, 0, 0, FX32(16) } } };

BillboardCommands NNSi_G3dBBCommands = {
    BILLBOARD_COMMANDS, 1, GX_MTXMODE_POSITION_VECTOR, IDENTITY_43, { 0, 0, 0 }
};
BillboardCommands NNSi_G3dBBYCommands = {
    BILLBOARD_COMMANDS, 1, GX_MTXMODE_POSITION_VECTOR, IDENTITY_43, { 0, 0, 0 }
};

NNSG3dFuncSbc NNS_G3dFuncSbcTable[NNS_G3D_SBC_COMMAND_NUM] = {
    NNSi_G3dFuncSbc_NOP,
    NNSi_G3dFuncSbc_RET,
    NNSi_G3dFuncSbc_NODE,
    NNSi_G3dFuncSbc_MTX,
    NNSi_G3dFuncSbc_MAT,
    NNSi_G3dFuncSbc_SHP,
    NNSi_G3dFuncSbc_NODEDESC,
    NNSi_G3dFuncSbc_BB,
    NNSi_G3dFuncSbc_BBY,
    NNSi_G3dFuncSbc_NODEMIX,
    NNSi_G3dFuncSbc_CALLDL,
    NNSi_G3dFuncSbc_POSSCALE,
    NNSi_G3dFuncSbc_ENVMAP,
    NNSi_G3dFuncSbc_PRJMAP,
};
}

// ---------------------------------------------------------------- textures that lie on a model from outside

static inline void setTexGen(NNSG3dRS* state, u32 texGen, TexImageCommand& command)
{
    if ((state->pMatAnmResult->prmTexImage & GX_TEXGEN_MASK) == texGen)
        return;
    state->pMatAnmResult->prmTexImage &= ~GX_TEXGEN_MASK;
    state->pMatAnmResult->prmTexImage |= texGen;
    command.param = state->pMatAnmResult->prmTexImage;
    NNS_G3dGeBufferOP_N(command.command, &command.param, 1);
}

// The matrix that a material has for this, behind the texture's scale, rotation and translation.
static inline void multEffectMtx(const NNSG3dRS* state)
{
    const NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(state->pResMat, state->c[1]);
    if (!(mat->flag & NNS_G3D_MATFLAG_EFFECTMTX))
        return;
    const u32* at = (const u32*)(mat + 1);
    if (!(mat->flag & NNS_G3D_MATFLAG_TEXMTX_SCALE_ONE))
        at += 2;
    if (!(mat->flag & NNS_G3D_MATFLAG_TEXMTX_ROT_ZERO))
        at += 1;
    if (!(mat->flag & NNS_G3D_MATFLAG_TEXMTX_TRANS_ZERO))
        at += 2;
    NNS_G3dGeMultMtx44((const MtxFx44*)at);
}

extern "C" {
// Projected: the coordinates come from where the vertices are.
void NNSi_G3dFuncSbc_PRJMAP(NNSG3dRS* state, u32 option)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW) && state->flag & NNS_G3D_RSFLAG_NODE_VISIBLE) {
        MtxFx43 current;
        NNS_G3dGetCurrentMtx(&current, NULL);
        NNS_G3dGeStoreMtx(NNS_G3D_MTXSTACK_SYS);
        setTexGen(state, GX_TEXGEN_VERTEX, NNSi_G3dPrjMapTexImage);

        u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_PRJMAP);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_PRJMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_A)) {
            u16 width = state->pMatAnmResult->origWidth;
            u16 height = state->pMatAnmResult->origHeight;
            NNSi_G3dPrjMapMtx.m[0][0] = HALF_IN_16THS(width);
            NNSi_G3dPrjMapMtx.m[1][1] = -HALF_IN_16THS(height);
            NNSi_G3dPrjMapMtx.m[3][0] = HALF_IN_16THS(width);
            NNSi_G3dPrjMapMtx.m[3][1] = HALF_IN_16THS(height);
            NNS_G3dGeLoadMtx44(&NNSi_G3dPrjMapMtx);
        }
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_PRJMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_B))
            multEffectMtx(state);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_PRJMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_C)) {
            // From the node to the world; the current matrix may end there, with the base, or with the camera.
            if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_WVP) {
                NNS_G3dGeTranslateVec(&NNS_G3dGlb.prmBaseTrans);
                NNS_G3dGeMultMtx33(&NNS_G3dGlb.prmBaseRot);
                NNS_G3dGeMultMtx43(&current);
            } else if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_VP) {
                NNS_G3dGeMultMtx43(&current);
            } else {
                NNS_G3dGeMultMtx43(NNS_G3dGlbGetInvV());
                NNS_G3dGeMultMtx43(&current);
            }

            MtxFx44 texture;
            NNS_G3dGeFlushBuffer();
            G3_MtxMode(GX_MTXMODE_PROJECTION);
            G3_PushMtx();
            G3_Identity();
            NNSi_G3dWaitClipMtx(&texture);
            G3_PopMtx(1);
            G3_MtxMode(GX_MTXMODE_TEXTURE);
            NNS_G3dGeLoadMtx44(&texture);
            // The engine takes the translation from the coordinates.
            NNS_G3dGeTexCoord(texture.m[3][0] >> 4, texture.m[3][1] >> 4);
        }
        NNS_G3dGeMtxMode(GX_MTXMODE_POSITION_VECTOR);
        NNS_G3dGeRestoreMtx(NNS_G3D_MTXSTACK_SYS);
    }
    state->c += 3;
}

// A reflection: the coordinates come from the normals.
void NNSi_G3dFuncSbc_ENVMAP(NNSG3dRS* state, u32 option)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW) && state->flag & NNS_G3D_RSFLAG_NODE_VISIBLE) {
        setTexGen(state, GX_TEXGEN_NORMAL, NNSi_G3dEnvMapTexImage);
        NNS_G3dGeMtxMode(GX_MTXMODE_TEXTURE);

        u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_ENVMAP);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_ENVMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_A)) {
            u16 width = state->pMatAnmResult->origWidth;
            u16 height = state->pMatAnmResult->origHeight;
            NNS_G3dGeScale(HALF_IN_16THS(width), -HALF_IN_16THS(height), FX32(16));
            NNS_G3dGeTexCoord(FX32(width) / 2, FX32(height) / 2);
        }
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_ENVMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_B))
            multEffectMtx(state);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_ENVMAP, timing, NNS_G3D_SBC_CALLBACK_TIMING_C)) {
            MtxFx33 current;
            NNS_G3dGeMtxMode(GX_MTXMODE_POSITION_VECTOR);
            NNS_G3dGetCurrentMtx(NULL, &current);
            NNS_G3dGeMtxMode(GX_MTXMODE_TEXTURE);
            // From the node to the camera.
            if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_WVP) {
                NNS_G3dGeMultMtx33((const MtxFx33*)&NNS_G3dGlb.cameraMtx);
                NNS_G3dGeMultMtx33(&NNS_G3dGlb.prmBaseRot);
            } else if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_VP) {
                NNS_G3dGeMultMtx33((const MtxFx33*)&NNS_G3dGlb.cameraMtx);
            }
            NNS_G3dGeMultMtx33(&current);
        }
        NNS_G3dGeMtxMode(GX_MTXMODE_POSITION_VECTOR);
    }
    state->c += 3;
}

// ---------------------------------------------------------------- others

static inline u32 readUnaligned(const u8* from)
{
    return from[0] | from[1] << 8 | from[2] << 16 | from[3] << 24;
}

// Commands for the geometry engine that lie among the model's.
void NNSi_G3dFuncSbc_CALLDL(NNSG3dRS* state, u32 option)
{
    u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_CALLDL);
    bool skip = NNSi_G3dCallBack(state, NNS_G3D_SBC_CALLDL, timing, NNS_G3D_SBC_CALLBACK_TIMING_A);
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD) && !skip)
        NNS_G3dGeSendDL(state->c + readUnaligned(state->c + 1), readUnaligned(state->c + 5));
    NNSi_G3dCallBack(state, NNS_G3D_SBC_CALLDL, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
    state->c += 9;
}
}

// ---------------------------------------------------------------- joints whose vertices follow several bones

static inline void addWeighted(MtxFx33& sum, const MtxFx33& m, fx32 weight)
{
    for (s32 row = 0; row < 3; row++) {
        for (s32 column = 0; column < 3; column++)
            sum.m[row][column] += FX_MulDown(weight, m.m[row][column]);
    }
}

static inline void addWeighted(MtxFx43& sum, const MtxFx44& m, fx32 weight)
{
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 3; column++)
            sum.m[row][column] += FX_MulDown(weight, m.m[row][column]);
    }
}

extern "C" {
// Behind the command: the place on the stack for the result, how many bones, and for each its place on the stack, its node
// and its weight in 1/256. The engine multiplies while the CPU adds up what it had before.
void NNSi_G3dFuncSbc_NODEMIX(NNSG3dRS* state, u32 option)
{
    struct {
        MtxFx43 position;
        MtxFx33 vector;
        VecFx32 rest;                   // vector goes to the engine as a matrix with a translation, which has no effect
    } sum;
    const NNSG3dResMdl* mdl = state->pRenderObj->resMdl;
    const NNSG3dResEvpMtx* fromRest = (const NNSG3dResEvpMtx*)((const u8*)mdl + mdl->ofsEvpMtx);
    u32 count = state->c[2];
    const u8* bone = state->c + 3;
    fx32 weight = 0;
    const MtxFx33* vector = NULL;

    MIi_CpuClearFast(0, &sum, sizeof(sum.position) + sizeof(sum.vector));

    // With no projection, the clip matrix is the position matrix.
    NNS_G3dGeFlushBuffer();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_StoreMtx(1);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);

    for (u32 i = 0; i < count; i++) {
        u32 node = bone[1];
        NNSiG3dEvpCache* cache = &NNSi_G3dEvpCache[node];
        bool cached = NNSi_G3dGetBit(state->isEvpCached, node);
        if (!cached) {
            NNSi_G3dSetBit(state->isEvpCached, node);
            G3_RestoreMtx(bone[0]);
            G3_MtxMode(GX_MTXMODE_POSITION);
            G3_MultMtx43(&fromRest[node].invM);
        }
        if (i != 0)
            addWeighted(sum.vector, *vector, weight);
        if (!cached) {
            NNSi_G3dWaitClipMtx(&cache->position);
            G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
            G3_MultMtx33(&fromRest[node].invN);
        }
        weight = bone[2] << 4;
        addWeighted(sum.position, cache->position, weight);
        vector = &cache->vector;
        bone += 3;
        if (!cached)
            NNSi_G3dWaitVectorMtx(&cache->vector);
    }
    addWeighted(sum.vector, *vector, weight);

    G3_LoadMtx43((const MtxFx43*)&sum.vector);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(&sum.position);
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_RestoreMtx(1);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_StoreMtx(state->c[1]);
    state->c += (state->c[2] + 1) * 3;
}
}

// ---------------------------------------------------------------- billboards

// The matrix of the node without what the library multiplied into the projection.
static inline void getMtxToCamera(MtxFx44& m)
{
    NNS_G3dGeFlushBuffer();
    REG_GXFIFO = G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_PUSH, G3OP_MTX_IDENTITY, G3OP_NOP);
    REG_GXFIFO = GX_MTXMODE_PROJECTION;
    REG_GXFIFO = 0;                     // the last of the commands takes no parameter: then one more word must follow
    NNSi_G3dWaitClipMtx(&m);

    MtxFx44 outer;
    if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_WVP) {
        MTX_Copy43To44_(NNS_G3dGlbGetWV(), &outer);
        MTX_Concat44(&m, &outer, &m);
    } else if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_VP) {
        MTX_Copy43To44_(&NNS_G3dGlb.cameraMtx, &outer);
        MTX_Concat44(&m, &outer, &m);
    }
}

static inline void sendWithInverse(const BillboardCommands& commands, const MtxFx43* (*getInverse)())
{
    REG_GXFIFO = G3OP_PACK(G3OP_MTX_POP, G3OP_MTX_MODE, G3OP_MTX_LOAD_4x3, G3OP_NOP);
    MIi_CpuSend32(&commands.popCount, &REG_GXFIFO, sizeof(commands.popCount) + sizeof(commands.mtxMode));
    MIi_CpuSend32(getInverse(), &REG_GXFIFO, sizeof(MtxFx43));
    REG_GXFIFO = G3OP_PACK(G3OP_MTX_MULT_4x3, G3OP_MTX_SCALE, G3OP_NOP, G3OP_NOP);
    MIi_CpuSend32(&commands.m, &REG_GXFIFO, sizeof(commands.m) + sizeof(commands.scale));
}

static inline void sendBillboard(const BillboardCommands& commands)
{
    if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_WVP)
        sendWithInverse(commands, NNS_G3dGlbGetInvWV);
    else if (NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_FLUSH_VP)
        sendWithInverse(commands, NNS_G3dGlbGetInvV);
    else
        MIi_CpuSend32(&commands, &REG_GXFIFO, sizeof(commands));
}

static inline VecFx32* row(MtxFx44& m, s32 index) { return (VecFx32*)m.m[index]; }
static inline VecFx32* row(MtxFx43& m, s32 index) { return (VecFx32*)m.m[index]; }

// Keeps where the node is and how large, but not how it is turned.
static inline void takePlaceAndScale(BillboardCommands& commands, MtxFx44& m)
{
    commands.m.m[3][0] = m.m[3][0];
    commands.m.m[3][1] = m.m[3][1];
    commands.m.m[3][2] = m.m[3][2];
    commands.scale.x = VEC_Mag(row(m, 0));
    commands.scale.y = VEC_Mag(row(m, 1));
    commands.scale.z = VEC_Mag(row(m, 2));
}

// The node's y axis stays, or if the camera looks along it, z.
static inline void keepUpright(MtxFx43& out, MtxFx44& m)
{
    if (m.m[1][1] != 0 || m.m[1][2] != 0) {
        VEC_Normalize(row(m, 1), row(out, 1));
        out.m[2][1] = -out.m[1][2];
        out.m[2][2] = out.m[1][1];
    } else {
        VEC_Normalize(row(m, 2), row(out, 2));
        out.m[1][2] = -out.m[2][1];
        out.m[1][1] = out.m[2][2];
    }
}

static inline void billboard(NNSG3dRS* state, u32 option, NNSG3dSbcCommand command, BillboardCommands& commands,
                             bool upright)
{
    u32 size = 2;
    if (state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW) {
        if (NNSi_G3dSbcRestores(option))
            size++;
        if (NNSi_G3dSbcStores(option))
            size++;
        state->c += size;
        return;
    }

    if (NNSi_G3dSbcRestores(option)) {
        size++;
        if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            NNS_G3dGeRestoreMtx(option == NNS_G3D_SBC_OPTION_RESTORE ? state->c[2] : state->c[3]);
    }

    u32 timing = NNSi_G3dGetCallBackTiming(state, command);
    bool skip = NNSi_G3dCallBack(state, command, timing, NNS_G3D_SBC_CALLBACK_TIMING_A);
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD) && !skip) {
        MtxFx44 m;
        getMtxToCamera(m);
        takePlaceAndScale(commands, m);
        if (upright)
            keepUpright(commands.m, m);
        sendBillboard(commands);
    }

    skip = NNSi_G3dCallBack(state, command, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
    if (NNSi_G3dSbcStores(option)) {
        size++;
        if (!skip && !(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            NNS_G3dGeStoreMtx(state->c[2]);
    }
    state->c += size;
}

extern "C" {
// Turns around its own y axis only.
void NNSi_G3dFuncSbc_BBY(NNSG3dRS* state, u32 option)
{
    billboard(state, option, NNS_G3D_SBC_BBY, NNSi_G3dBBYCommands, true);
}

void NNSi_G3dFuncSbc_BB(NNSG3dRS* state, u32 option)
{
    billboard(state, option, NNS_G3D_SBC_BB, NNSi_G3dBBCommands, false);
}
}
