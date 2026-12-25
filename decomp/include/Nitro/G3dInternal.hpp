#pragma once

// What the parts of the 3D library share among themselves.
#include "Nitro/G3d.hpp"

#define NNS_G3D_SIZE_NODE_MAX 64
#define NNS_G3D_SIZE_MAT_MAX 64
#define NNS_G3D_MTXSTACK_SYS 30         // the place on the matrix stack that the library uses itself

inline void NNSi_G3dSetBit(u32* bits, u32 index) { bits[index >> 5] |= 1 << (index & 31); }
inline void NNSi_G3dClearBit(u32* bits, u32 index) { bits[index >> 5] &= ~(1 << (index & 31)); }
inline u32 NNSi_G3dGetBit(const u32* bits, u32 index) { return bits[index >> 5] & 1 << (index & 31); }

// ---------------------------------------------------------------- commands for the geometry engine, through the buffer

inline void NNS_G3dGeMtxMode(u32 mode) { NNS_G3dGeBufferOP_N(G3OP_MTX_MODE, &mode, 1); }
inline void NNS_G3dGeStoreMtx(u32 slot) { NNS_G3dGeBufferOP_N(G3OP_MTX_STORE, &slot, 1); }
inline void NNS_G3dGeRestoreMtx(u32 slot) { NNS_G3dGeBufferOP_N(G3OP_MTX_RESTORE, &slot, 1); }
inline void NNS_G3dGeLoadMtx44(const MtxFx44* m) { NNS_G3dGeBufferOP_N(G3OP_MTX_LOAD_4x4, (const u32*)m, 16); }
inline void NNS_G3dGeMultMtx44(const MtxFx44* m) { NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_4x4, (const u32*)m, 16); }
inline void NNS_G3dGeMultMtx43(const MtxFx43* m) { NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_4x3, (const u32*)m, 12); }
inline void NNS_G3dGeMultMtx33(const MtxFx33* m) { NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_3x3, (const u32*)m, 9); }
inline void NNS_G3dGeScaleVec(const VecFx32* scale) { NNS_G3dGeBufferOP_N(G3OP_MTX_SCALE, (const u32*)scale, 3); }
inline void NNS_G3dGeTranslateVec(const VecFx32* trans) { NNS_G3dGeBufferOP_N(G3OP_MTX_TRANS, (const u32*)trans, 3); }

#define G3OP_VTX_16 0x23
#define G3OP_BEGIN 0x40
#define G3OP_END 0x41

inline void NNS_G3dGeLoadMtx43(const MtxFx43* m) { NNS_G3dGeBufferOP_N(G3OP_MTX_LOAD_4x3, (const u32*)m, 12); }
inline void NNS_G3dGeIdentity() { NNS_G3dGeBufferOP_N(G3OP_MTX_IDENTITY, NULL, 0); }
inline void NNS_G3dGeTexImageParam(u32 param) { NNS_G3dGeBufferOP_N(G3OP_TEXIMAGE_PARAM, &param, 1); }
inline void NNS_G3dGeTexPlttBase(u32 base) { NNS_G3dGeBufferOP_N(G3OP_TEXPLTT_BASE, &base, 1); }
inline void NNS_G3dGeBegin(u32 primitive) { NNS_G3dGeBufferOP_N(G3OP_BEGIN, &primitive, 1); }
inline void NNS_G3dGeEnd() { NNS_G3dGeBufferOP_N(G3OP_END, NULL, 0); }

inline void NNS_G3dGePolygonAttr(s32 lights, s32 polygonMode, s32 cull, s32 polygonID, s32 alpha, s32 misc)
{
    u32 attributes = G3_PACK_POLYGON_ATTR(lights, polygonMode, cull, polygonID, alpha, misc);
    NNS_G3dGeBufferOP_N(G3OP_POLYGON_ATTR, &attributes, 1);
}

inline void NNS_G3dGeMaterialColorDiffAmb(u16 diffuse, u16 ambient, bool setVertexColor)
{
    u32 colors = G3_PACK_DIF_AMB(diffuse, ambient, setVertexColor);
    NNS_G3dGeBufferOP_N(G3OP_DIF_AMB, &colors, 1);
}

inline void NNS_G3dGeMaterialColorSpecEmi(u16 specular, u16 emission, bool shininess)
{
    u32 colors = G3_PACK_SPE_EMI(specular, emission, shininess);
    NNS_G3dGeBufferOP_N(G3OP_SPE_EMI, &colors, 1);
}

inline void NNS_G3dGeVtx(fx16 x, fx16 y, fx16 z)
{
    u32 position[2] = { (u16)x | (u32)(u16)y << 16, (u16)z };
    NNS_G3dGeBufferOP_N(G3OP_VTX_16, position, 2);
}


inline void NNS_G3dGeScale(fx32 x, fx32 y, fx32 z)
{
    VecFx32 scale = { x, y, z };
    NNS_G3dGeScaleVec(&scale);
}

inline void NNS_G3dGeTexCoord(fx32 s, fx32 t)
{
    u32 coordinates = (u16)(fx16)(s >> 8) | (u32)(u16)(fx16)(t >> 8) << 16;
    NNS_G3dGeBufferOP_N(G3OP_TEXCOORD, &coordinates, 1);
}


// Waits until the engine is done, and reads.
inline void NNSi_G3dWaitClipMtx(MtxFx44* m)
{
    while (G3X_GetClipMtx(m) != 0) {
    }
}

inline void NNSi_G3dWaitVectorMtx(MtxFx33* m)
{
    while (G3X_GetVectorMtx(m) != 0) {
    }
}

struct NNSG3dGeBuffer_ {                // commands and parameters that wait for the DMA to end
    u32 size;                           // words
    u32 data[192];
};

// ---------------------------------------------------------------- a model's commands (SBC)

#define NNS_G3D_SBC_COMMAND_MASK 0x1F
#define NNS_G3D_SBC_OPTION_MASK 0xE0
// Of the commands that make a matrix: they go on from one on the stack, and keep theirs there.
#define NNS_G3D_SBC_OPTION_STORE 0x20
#define NNS_G3D_SBC_OPTION_RESTORE 0x40
#define NNS_G3D_SBC_OPTION_STORE_RESTORE 0x60

typedef void (*NNSG3dFuncSbc)(NNSG3dRS* state, u32 option);
typedef void (*NNSG3dFuncSbcMat)(NNSG3dRS* state, u32 option, const NNSG3dResMatData* mat, u32 index);
typedef void (*NNSG3dFuncSbcShp)(NNSG3dRS* state, u32 option, const NNSG3dResShpData* shp, u32 index);

inline bool NNSi_G3dSbcRestores(u32 option)
{
    return option == NNS_G3D_SBC_OPTION_RESTORE || option == NNS_G3D_SBC_OPTION_STORE_RESTORE;
}

inline bool NNSi_G3dSbcStores(u32 option)
{
    return option == NNS_G3D_SBC_OPTION_STORE || option == NNS_G3D_SBC_OPTION_STORE_RESTORE;
}

inline u32 NNSi_G3dGetCallBackTiming(const NNSG3dRS* state, NNSG3dSbcCommand command)
{
    return state->cbVecFunc[command] != NULL ? state->cbVecTiming[command] : NNS_G3D_SBC_CALLBACK_TIMING_NONE;
}

// Calls the user's function for a command if its time is now. True: it wants the part that comes next left out.
inline bool NNSi_G3dCallBack(NNSG3dRS* state, NNSG3dSbcCommand command, u32& timing, NNSG3dSbcCallBackTiming now)
{
    if (timing != now)
        return false;
    state->flag &= ~NNS_G3D_RSFLAG_SKIP;
    state->cbVecFunc[command](state);
    timing = NNSi_G3dGetCallBackTiming(state, command);
    return state->flag & NNS_G3D_RSFLAG_SKIP;
}

// The last parameter of a NODEDESC command, behind the node and its parent.
#define NNS_G3D_SBC_NODEDESC_FLAGS 3
#define NNS_G3D_SBC_NODEDESC_MAYASSC_APPLY 1       // the parent's scale is taken back
#define NNS_G3D_SBC_NODEDESC_MAYASSC_PARENT 2      // some child does that with this one's

// ---------------------------------------------------------------- what is kept while a model is drawn

struct NNSiG3dScaleCache {              // of a node, all the scales above it multiplied
    VecFx32 scale;
    VecFx32 invScale;
};

struct NNSiG3dEvpCache {                // of a bone, from the model at rest
    MtxFx44 position;
    MtxFx33 vector;
};
CHECK_SIZEOF(NNSiG3dEvpCache, 0x64);

// ---------------------------------------------------------------- animations

typedef void (*NNSG3dFuncAnmMat)(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
typedef void (*NNSG3dFuncAnmJnt)(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index);
typedef void (*NNSG3dFuncAnmVis)(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index);

// Put the animations of one material, node or shape together; false when there is none.
typedef BOOL (*NNSG3dFuncAnmBlendMat)(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
typedef BOOL (*NNSG3dFuncAnmBlendJnt)(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index);
typedef BOOL (*NNSG3dFuncAnmBlendVis)(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index);

typedef void (*NNSG3dFuncAnmObjInit)(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);

#define NNS_G3D_ANM_CATEGORY_JOINT 'J'
#define NNS_G3D_ANM_CATEGORY_MATERIAL 'M'
#define NNS_G3D_ANM_CATEGORY_VISIBILITY 'V'
#define NNS_G3D_ANM_TYPE(a, b) ((a) | (b) << 8)

struct NNSG3dAnmObjInitFunc {
    u8 category;
    u16 type;
    NNSG3dFuncAnmObjInit func;
};
CHECK_SIZEOF(NNSG3dAnmObjInitFunc, 8);

// How the values of a track are kept: one that never changes, or one for every frame, every second or every fourth frame.
// Those that are left out lie on the line between their neighbors, but at the end of the animation every frame has its own.
#define NNS_G3D_ANMTRACK_CONSTANT 0x20000000
#define NNS_G3D_ANMTRACK_STEP_2 0x40000000
#define NNS_G3D_ANMTRACK_STEP_4 0x80000000
#define NNS_G3D_ANMTRACK_STEP_MASK 0xC0000000
#define NNS_G3D_ANMTRACK_FX16 0x20000000        // of those that aren't constant: the values are fx16, not fx32
#define NNS_G3D_ANMTRACK_LAST_LEFT_OUT(info) (((info) & 0x1FFF0000) >> 16)      // from this frame on each has its own

enum NNSG3dKeyMix {
    NNS_G3D_KEY_ALONE,                  // the near one
    NNS_G3D_KEY_HALF,                   // the middle between both
    NNS_G3D_KEY_THREE_QUARTERS          // three parts of the near one, one of the far one
};

// Where the value of a whole frame is.
inline NNSG3dKeyMix NNSi_G3dFindKeys(u32& near, u32& far, u32 info, u32 last, u32 index)
{
    near = index;
    if (!(info & NNS_G3D_ANMTRACK_STEP_MASK))
        return NNS_G3D_KEY_ALONE;

    if (info & NNS_G3D_ANMTRACK_STEP_2) {
        if (!(index & 1)) {
            near = index >> 1;
            return NNS_G3D_KEY_ALONE;
        }
        if (index > last) {
            near = (last >> 1) + 1;
            return NNS_G3D_KEY_ALONE;
        }
        near = index >> 1;
        far = near + 1;
        return NNS_G3D_KEY_HALF;
    }

    if (!(index & 3)) {
        near = index >> 2;
        return NNS_G3D_KEY_ALONE;
    }
    if (index > last) {
        near = (index & 3) + (last >> 2);
        return NNS_G3D_KEY_ALONE;
    }
    if (!(index & 1)) {
        near = index >> 2;
        far = near + 1;
        return NNS_G3D_KEY_HALF;
    }
    if (index & 2) {
        far = index >> 2;
        near = far + 1;
    } else {
        near = index >> 2;
        far = near + 1;
    }
    return NNS_G3D_KEY_THREE_QUARTERS;
}

// Joints that move: BCA files.
struct NNSG3dResJntAnm {
    NNSG3dResAnm head;
    u16 numNode;
    u32 annFlag;
    u32 ofsRot3;                        // rotations kept as 3 numbers, NNSi_G3dGetRotDataByIdx
    u32 ofsRot5;                        // those kept as 5
    u16 ofsTag[1];                      // for each node: 32 bits that say what follows them, and the node's number on top
};

#define NNS_G3D_JNTANM_INTERPOLATE 1    // also between whole frames
#define NNS_G3D_JNTANM_END_TO_START 2   // after the last frame it goes to the first one, and not on from there

struct NNSG3dResJntAnmTrack {
    u32 info;                           // NNS_G3D_ANMTRACK_*
    u32 offset;                         // the values, from the start of the animation
};

// Colors that change: BMA files.
struct NNSG3dResDictMatCAnmData {       // by the names of materials; NNS_G3D_ANMTRACK_*, and in the low half the value or its offset
    u32 diffuse;
    u32 ambient;
    u32 specular;
    u32 emission;
    u32 polygonAlpha;
};

struct NNSG3dResMatCAnm {
    NNSG3dResAnm head;
    u16 flag;
    NNSG3dResDict dict;                 // NNSG3dResDictMatCAnmData
};

// Textures that move: BTA files.
struct NNSG3dResTexSRTAnmTrack {
    u32 info;                           // NNS_G3D_ANMTRACK_*; the low half is the last frame that is left out
    u32 data;                           // the value itself when it is constant, or its offset
};
#define NNS_G3D_TEXSRT_TRACK_FX16 0x10000000
#define NNS_G3D_TEXSRT_TRACK_LAST_LEFT_OUT(info) ((info) & 0xFFFF)

struct NNSG3dResDictTexSRTAnmData {     // by the names of materials
    NNSG3dResTexSRTAnmTrack scaleS;
    NNSG3dResTexSRTAnmTrack scaleT;
    NNSG3dResTexSRTAnmTrack rot;        // the sine in the low half and the cosine above it
    NNSG3dResTexSRTAnmTrack transS;
    NNSG3dResTexSRTAnmTrack transT;
};

struct NNSG3dResTexSRTAnm {
    NNSG3dResAnm head;
    u8 flag;
    u8 texMtxMode;
    NNSG3dResDict dict;                 // NNSG3dResDictTexSRTAnmData
};

// Nodes that come and go: BVA files.
struct NNSG3dResVisAnm {
    NNSG3dResAnm head;
    u16 numNode;
    u32 size;
    u32 visible[1];                     // a bit for each node, frame after frame
};

// ---------------------------------------------------------------- what binding textures and changing them share

#define NNS_G3D_TEXFMT_MASK 0x1C000000
#define NNS_G3D_TEXFMT_COMP4X4 0x14000000
#define NNS_G3D_TEX_WIDTH(extraParam) ((extraParam) & 0x7FF)
#define NNS_G3D_TEX_HEIGHT(extraParam) ((extraParam) >> 11 & 0x7FF)
#define NNS_G3D_PLTTFLAG_4_COLORS 1

inline u32 NNSi_G3dGetTexAddress(const NNSG3dResTex* tex, const NNSG3dResDictTexData* data)
{
    if ((data->texImageParam & NNS_G3D_TEXFMT_MASK) != NNS_G3D_TEXFMT_COMP4X4)
        return tex->texInfo.vramKey & 0xFFFF;
    return tex->tex4x4Info.vramKey & 0xFFFF;
}

// The engine counts in 8 bytes for palettes of 4 colors and in 16 for the others.
inline u32 NNSi_G3dGetPlttBase(const NNSG3dResTex* tex, const NNSG3dResDictPlttData* pltt)
{
    u16 fourColors = pltt->flag & NNS_G3D_PLTTFLAG_4_COLORS;
    u16 base = tex->plttInfo.vramKey;
    u16 offset = pltt->offset;
    if (!fourColors) {
        base >>= 1;
        offset >>= 1;
    }
    return offset + base;
}

inline fx32 NNSi_G3dGetTexMag(s32 size, u16 origSize)
{
    return size != origSize ? FX_Div(FX32(size), FX32(origSize)) : FX32(1);
}

extern "C" {
extern NNSG3dRS* NNS_G3dRS;             // NULL when nothing is drawn
extern NNSG3dMatAnmResult NNSi_G3dMatCache[NNS_G3D_SIZE_MAT_MAX];
extern NNSiG3dScaleCache NNSi_G3dScaleCache[NNS_G3D_SIZE_NODE_MAX];
extern NNSiG3dEvpCache NNSi_G3dEvpCache[NNS_G3D_SIZE_NODE_MAX];
extern NNSG3dGeBuffer_* NNS_G3dGeBuffer;
extern volatile BOOL NNS_G3dFlagGXDmaAsync;
extern BOOL NNSi_G3dFastDma;

extern NNSG3dFuncSbc NNS_G3dFuncSbcTable[NNS_G3D_SBC_COMMAND_NUM];
extern NNSG3dGetJointScaleFunc NNSi_G3dJointScaleFuncs[3];      // by the model's scalingRule
extern NNSG3dSendJointSRTFunc NNSi_G3dSendJointFuncs[3];
extern NNSG3dSendTexSRTFunc NNSi_G3dSendTexSRTFuncs[4];         // by its texMtxMode
// By the kind of file.
extern NNSG3dFuncAnmVis NNSi_G3dFuncAnmVis;
extern NNSG3dFuncAnmJnt NNSi_G3dFuncAnmJnt;
extern NNSG3dFuncAnmMat NNSi_G3dFuncAnmTexSRT;
extern NNSG3dFuncAnmMat NNSi_G3dFuncAnmTexPat;
extern NNSG3dFuncAnmMat NNSi_G3dFuncAnmMatColor;
extern u32 NNSi_G3dAnmObjInitFuncCount;
extern NNSG3dAnmObjInitFunc NNSi_G3dAnmObjInitFuncs[10];
extern NNSG3dFuncAnmBlendMat NNSi_G3dDefaultBlendMat;
extern NNSG3dFuncAnmBlendJnt NNSi_G3dDefaultBlendJnt;
extern NNSG3dFuncAnmBlendVis NNSi_G3dDefaultBlendVis;

void NNS_G3dGeSendDL(const void* commands, u32 size);
void updateHintVec_(u32* bits, const NNSG3dAnmObj* object);     // NNS_G3dRenderObjAddAnmObj's
void NNSi_G3dUpdateHints(u32* bits, const NNSG3dAnmObj* object); // NNS_G3dDraw's

void NNS_G3dGeWaitSendDL();

void NNSi_G3dFuncSbc_NOP(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_RET(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_NODE(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_MTX(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_MAT(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_SHP(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_NODEDESC(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_POSSCALE(NNSG3dRS* state, u32 option);
void NNSi_G3dDrawMaterial(NNSG3dRS* state, u32 option, const NNSG3dResMatData* mat, u32 index);
void NNSi_G3dDrawShape(NNSG3dRS* state, u32 option, const NNSG3dResShpData* shp, u32 index);
extern NNSG3dFuncSbcMat NNSi_G3dDrawMaterialFuncs[4];
extern NNSG3dFuncSbcShp NNSi_G3dDrawShapeFuncs[4];
extern const u32 NNSi_G3dMatColorMasks[8];                      // by three bits for the lower color, the upper one, bit 15
void NNSi_G3dFuncSbc_BB(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_BBY(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_NODEMIX(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_CALLDL(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_ENVMAP(NNSG3dRS* state, u32 option);
void NNSi_G3dFuncSbc_PRJMAP(NNSG3dRS* state, u32 option);

BOOL NNSi_G3dAnmBlendMat(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
BOOL NNSi_G3dAnmBlendJnt(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index);
BOOL NNSi_G3dAnmBlendVis(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index);
void NNSi_G3dAddWeightedScale(VecFx32* sum, const VecFx32* scale, fx32 ratio, BOOL isOne);

BOOL NNSi_G3dGetRotDataByIdx(MtxFx33* m, const void* rot3, const void* rot5, u32 index);        // true: the last row is missing
// A joint animation's values, between frames and at one.
void NNSi_G3dGetRotBetweenFrames(MtxFx33* m, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
void NNSi_G3dGetRotAtFrame(MtxFx33* m, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
void NNSi_G3dCalcJoint(const NNSG3dResJntAnm* anm, u32 node, fx32 frame, NNSG3dJntAnmResult* result);
extern const u8 NNSi_G3dPivotPlaces[9][4];
void NNSi_G3dGetScaleBetweenFrames(fx32* scale, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
void NNSi_G3dGetScaleAtFrame(fx32* scale, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
void NNSi_G3dGetTransBetweenFrames(fx32* trans, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
void NNSi_G3dGetTransAtFrame(fx32* trans, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm);
// What the model has, for what the animation leaves alone.
void NNSi_G3dGetRotOfModel(NNSG3dJntAnmResult* result);
void NNSi_G3dGetScaleOfModel(NNSG3dJntAnmResult* result);
void NNSi_G3dGetTransOfModel(NNSG3dJntAnmResult* result);

const NNSG3dResDictTexPatAnmData* NNSi_G3dGetTexPatAnmDataByIdx(const NNSG3dResTexPatAnm* anm, u32 index);
const NNSG3dResTexPatAnmFV* NNSi_G3dGetTexPatAnmFV(const NNSG3dResTexPatAnm* anm, u32 index, u32 frame);
const NNSG3dResName* NNSi_G3dGetTexPatAnmTexNameByIdx(const NNSG3dResTexPatAnm* anm, u32 index);
const NNSG3dResName* NNSi_G3dGetTexPatAnmPlttNameByIdx(const NNSG3dResTexPatAnm* anm, u32 index);

void NNSi_G3dGetJointScaleBasic(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag);
void NNSi_G3dSendJointSRTBasic(const NNSG3dJntAnmResult* result);
void NNSi_G3dGetJointScaleSi3d(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag);
void NNSi_G3dSendJointSRTSi3d(const NNSG3dJntAnmResult* result);
void NNSi_G3dGetJointScaleMaya(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag);
void NNSi_G3dSendJointSRTMaya(const NNSG3dJntAnmResult* result);
void NNSi_G3dSendTexSRTMaya(NNSG3dMatAnmResult* result);
void NNSi_G3dSendTexSRTSi3d(NNSG3dMatAnmResult* result);
void NNSi_G3dSendTexSRT3dsMax(NNSG3dMatAnmResult* result);
void NNSi_G3dSendTexSRTXsi(NNSG3dMatAnmResult* result);

void NNSi_G3dAnmObjInitNsBca(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNSi_G3dAnmObjInitNsBma(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNSi_G3dAnmObjInitNsBta(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNSi_G3dAnmObjInitNsBtp(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNSi_G3dAnmObjInitNsBva(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNSi_G3dAnmCalcNsBca(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index);
void NNSi_G3dAnmCalcNsBma(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
void NNSi_G3dAnmCalcNsBta(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
void NNSi_G3dAnmCalcNsBtp(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index);
void NNSi_G3dAnmCalcNsBva(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index);
}
