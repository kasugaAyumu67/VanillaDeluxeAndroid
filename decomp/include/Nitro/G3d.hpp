#pragma once

// The NITRO-System's 3D library: its files, its objects and what the game's code calls. G3dInternal.hpp has the rest.
#include "Nitro/Fnd.hpp"
#include "Nitro/Fx.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

struct NNSG3dRenderObj_;
struct NNSG3dRS_;
typedef struct NNSG3dRenderObj_ NNSG3dRenderObj;
typedef struct NNSG3dRS_ NNSG3dRS;

// ---------------------------------------------------------------- resources

struct NNSG3dResName_ {
    union {
        char name[16];
        u32 words[4];                   // compared like this
    };
};
typedef struct NNSG3dResName_ NNSG3dResName;

// For the search of a name in a large list: a tree that asks for one bit of the name after the other.
struct NNSG3dResDictTreeNode {
    u8 refBit;
    u8 next[2];                         // for a 0 and a 1
    u8 idxEntry;
};

// A list of things with names: ofsEntry bytes on are the size of one, then all of them, then the names.
struct NNSG3dResDict {
    u8 revision;
    u8 numEntry;
    u16 sizeDictBlk;
    u16 dummy_;
    u16 ofsEntry;
    NNSG3dResDictTreeNode* tree() { return (NNSG3dResDictTreeNode*)(this + 1); }
    const NNSG3dResDictTreeNode* tree() const { return (const NNSG3dResDictTreeNode*)(this + 1); }
};

struct NNSG3dResDictEntryHeader {
    u16 sizeUnit;
    u16 ofsName;
    u8 data[4];
};

struct NNSG3dResDictOffset {            // what most dictionaries hold: how far to go from the dictionary's owner
    u32 offset;
};

struct NNSG3dResDictTexData {
    u32 texImageParam;                  // for G3_TexImageParam, once the place in video memory is added
    u32 extraParam;
};

struct NNSG3dResDictPlttData {
    u16 offset;
    u16 flag;                           // 1: 4 colors
};

#define NNS_G3D_RESNODE_TRANS_ZERO 1
#define NNS_G3D_RESNODE_ROT_ZERO 2
#define NNS_G3D_RESNODE_SCALE_ONE 4
#define NNS_G3D_RESNODE_PIVOT 8         // the rotation leaves one axis alone: a 1 or -1 and two numbers make the matrix
#define NNS_G3D_RESNODE_PIVOT_PLACE(flag) (((flag) & 0xF0) >> 4)     // of the 1, 0 to 8
#define NNS_G3D_RESNODE_PIVOT_MINUS 0x100
#define NNS_G3D_RESNODE_PIVOT_C_MINUS 0x200
#define NNS_G3D_RESNODE_PIVOT_D_MINUS 0x400
#define NNS_G3D_RESNODE_NO_STACK 0x1F

struct NNSG3dResNodeData {
    u16 flag;                           // from bit 11 on: the matrix's place on the stack
    s16 _00;                            // the translation, the rotation and the scale follow, those that aren't left out
};

struct NNSG3dResNodeInfo_ {
    NNSG3dResDict dict;                 // NNSG3dResDictOffset
};
typedef struct NNSG3dResNodeInfo_ NNSG3dResNodeInfo;

struct NNSG3dResMatData {
    u16 itemTag;
    u16 size;
    u32 diffAmb;
    u32 specEmi;
    u32 polyAttr;
    u32 polyAttrMask;
    u32 texImageParam;
    u32 texImageParamMask;
    u16 texPlttBase;
    u16 flag;
    u16 origWidth;
    u16 origHeight;
    fx32 magW;                          // the size it had when the model was made, against the one bound to it
    fx32 magH;                          // the texture's scale, rotation, translation and effect matrix follow
};
CHECK_SIZEOF(NNSG3dResMatData, 0x2C);

#define NNS_G3D_MATFLAG_TEXMTX_USE 1
#define NNS_G3D_MATFLAG_TEXMTX_SCALE_ONE 2
#define NNS_G3D_MATFLAG_TEXMTX_ROT_ZERO 4
#define NNS_G3D_MATFLAG_TEXMTX_TRANS_ZERO 8
#define NNS_G3D_MATFLAG_WIREFRAME 0x20
#define NNS_G3D_MATFLAG_DIFFUSE 0x40    // the model's own color, not the one for all models; the next ones likewise
#define NNS_G3D_MATFLAG_AMBIENT 0x80
#define NNS_G3D_MATFLAG_VTXCOLOR 0x100  // the bit that makes diffuse the vertex color too
#define NNS_G3D_MATFLAG_SPECULAR 0x200
#define NNS_G3D_MATFLAG_EMISSION 0x400
#define NNS_G3D_MATFLAG_SHININESS 0x800 // the bit for the table
#define NNS_G3D_MATFLAG_EFFECTMTX 0x2000

struct NNSG3dResMat {
    u16 ofsDictTexToMatList;            // NNSG3dResDictTexToMatIdxData, by the names of textures
    u16 ofsDictPlttToMatList;           // the same by the names of palettes
    NNSG3dResDict dict;                 // NNSG3dResDictOffset
};

struct NNSG3dResDictTexToMatIdxData {   // the materials a texture is for
    u16 offset;
    u8 numIdx;
    u8 flag;                            // 1: they have it
};

struct NNSG3dResShpData {
    u16 itemTag;
    u16 size;
    u32 flag;
    u32 ofsDL;                          // commands for the geometry engine
    u32 sizeDL;
};

struct NNSG3dResShp {
    NNSG3dResDict dict;                 // NNSG3dResDictOffset
};

// For joints whose vertices follow several bones: from the model at rest to the bone, for places and for directions.
struct NNSG3dResEvpMtx {
    MtxFx43 invM;
    MtxFx33 invN;
};
CHECK_SIZEOF(NNSG3dResEvpMtx, 0x54);

struct NNSG3dResMdlInfo {
    u8 sbcType;
    u8 scalingRule;
    u8 texMtxMode;
    u8 numNode;
    u8 numMat;
    u8 numShp;
    u8 firstUnusedMtxStackID;
    u8 dummy_;
    fx32 posScale;
    fx32 invPosScale;
    u16 numVertex;
    u16 numPolygon;
    u16 numTriangle;
    u16 numQuad;
    fx16 boxX;                          // the box around it
    fx16 boxY;
    fx16 boxZ;
    fx16 boxW;
    fx16 boxH;
    fx16 boxD;
    fx32 boxPosScale;
    fx32 boxInvPosScale;
};
CHECK_SIZEOF(NNSG3dResMdlInfo, 0x2C);

struct NNSG3dResMdl_ {
    u32 size;
    u32 ofsSbc;
    u32 ofsMat;
    u32 ofsShp;
    u32 ofsEvpMtx;
    NNSG3dResMdlInfo info;
    NNSG3dResNodeInfo nodeInfo;
};
typedef struct NNSG3dResMdl_ NNSG3dResMdl;

struct NNSG3dResMdlSet {
    u32 kind;
    u32 size;
    NNSG3dResDict dict;                 // NNSG3dResDictOffset
};

struct NNSG3dResTexInfo {
    u32 vramKey;                        // where it is in video memory, in 8 bytes
    u16 sizeTex;
    u16 ofsDict;
    u16 flag;
    u16 dummy_;
    u32 ofsTex;
};

struct NNSG3dResTex4x4Info {
    u32 vramKey;
    u16 sizeTex;
    u16 ofsDict;
    u16 flag;
    u16 dummy_;
    u32 ofsTex;
    u32 ofsTexPlttIdx;
};

struct NNSG3dResPlttInfo {
    u32 vramKey;
    u16 sizePltt;
    u16 flag;
    u16 ofsDict;
    u16 dummy_;
    u32 ofsPlttData;
};

struct NNSG3dResTex_ {
    u32 kind;
    u32 size;
    NNSG3dResTexInfo texInfo;
    NNSG3dResTex4x4Info tex4x4Info;
    NNSG3dResPlttInfo plttInfo;
    NNSG3dResDict dict;                 // NNSG3dResDictTexData
};
typedef struct NNSG3dResTex_ NNSG3dResTex;
CHECK_SIZEOF(NNSG3dResTex, 0x44);

// The head of every kind of animation.
struct NNSG3dResAnm {
    u8 category;                        // what it moves: J joints, M materials, V whether something is seen
    u8 revision;
    u16 type;
    u16 numFrame;
};

// Textures that change: BTP files.
struct NNSG3dResTexPatAnmFV {
    u16 idxFrame;                       // from here on
    u8 idTex;
    u8 idPltt;
};

struct NNSG3dResDictTexPatAnmData {     // by the names of materials
    u16 numFV;
    u16 flag;
    fx16 ratioDataFrame;                // how many of the changes come to a frame, to find one fast
    u16 offset;                         // NNSG3dResTexPatAnmFV
};

struct NNSG3dResTexPatAnm {
    NNSG3dResAnm head;
    u8 numTex;
    u8 numPltt;
    u16 ofsTexName;
    u16 ofsPlttName;
    NNSG3dResDict dict;                 // NNSG3dResDictTexPatAnmData
};

struct NNSG3dResAnmSet {                // the animations of a file
    u32 kind;
    u32 size;
    NNSG3dResDict dict;                 // NNSG3dResDictOffset
};

inline void* NNS_G3dGetResDataByIdx(const NNSG3dResDict* dict, u32 index)
{
    NNSG3dResDictEntryHeader* entries = (NNSG3dResDictEntryHeader*)((u8*)dict + dict->ofsEntry);
    return entries->data + entries->sizeUnit * index;
}

inline const NNSG3dResName* NNS_G3dGetResNameByIdx(const NNSG3dResDict* dict, u32 index)
{
    const NNSG3dResDictEntryHeader* entries = (const NNSG3dResDictEntryHeader*)((const u8*)dict + dict->ofsEntry);
    return (const NNSG3dResName*)((const u8*)entries + entries->ofsName) + index;
}

inline NNSG3dResNodeInfo* NNS_G3dGetNodeInfo(NNSG3dResMdl* mdl) { return &mdl->nodeInfo; }
inline NNSG3dResMat* NNS_G3dGetMat(const NNSG3dResMdl* mdl) { return (NNSG3dResMat*)((u8*)mdl + mdl->ofsMat); }
inline NNSG3dResShp* NNS_G3dGetShp(const NNSG3dResMdl* mdl) { return (NNSG3dResShp*)((u8*)mdl + mdl->ofsShp); }

inline NNSG3dResNodeData* NNS_G3dGetNodeDataByIdx(const NNSG3dResNodeInfo* info, u32 index)
{
    return (NNSG3dResNodeData*)((u8*)info + ((NNSG3dResDictOffset*)NNS_G3dGetResDataByIdx(&info->dict, index))->offset);
}

inline NNSG3dResMatData* NNS_G3dGetMatDataByIdx(const NNSG3dResMat* mat, u32 index)
{
    return (NNSG3dResMatData*)((u8*)mat + ((NNSG3dResDictOffset*)NNS_G3dGetResDataByIdx(&mat->dict, index))->offset);
}

inline NNSG3dResShpData* NNS_G3dGetShpDataByIdx(const NNSG3dResShp* shp, u32 index)
{
    return (NNSG3dResShpData*)((u8*)shp + ((NNSG3dResDictOffset*)NNS_G3dGetResDataByIdx(&shp->dict, index))->offset);
}

inline NNSG3dResMdl* NNS_G3dGetMdlByIdx(const NNSG3dResMdlSet* set, u32 index)
{
    return (NNSG3dResMdl*)((u8*)set + ((NNSG3dResDictOffset*)NNS_G3dGetResDataByIdx(&set->dict, index))->offset);
}

// ---------------------------------------------------------------- animations

struct NNSG3dAnmObj {
    fx32 frame;
    fx32 ratio;                         // how much it counts when several move the same thing
    void* resAnm;
    void* funcAnm;                      // works its state out: another type for joints, materials and visibility
    NNSG3dAnmObj* next;
    const NNSG3dResTex* resTex;
    u8 priority;
    u8 numMapData;
    u16 mapData[1];                     // for each node or material: its number in the animation and these bits
};

#define NNS_G3D_ANMOBJ_MAPDATA_INDEX 0xFF
#define NNS_G3D_ANMOBJ_MAPDATA_EXIST 0x100
#define NNS_G3D_ANMOBJ_MAPDATA_DISABLED 0x200

#define NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE 1
#define NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO 2
#define NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO 4
#define NNS_G3D_JNTANM_RESULTFLAG_SCALEEX0_ONE 8
#define NNS_G3D_JNTANM_RESULTFLAG_SCALEEX1_ONE 0x10
#define NNS_G3D_JNTANM_RESULTFLAG_MAYA_SSC 0x20

struct NNSG3dJntAnmResult {
    u32 flag;
    VecFx32 scale;
    VecFx32 scaleEx0;                   // what the scales of its parents add, as the program the model is from counts them
    VecFx32 scaleEx1;
    MtxFx33 rot;
    VecFx32 trans;
};
CHECK_SIZEOF(NNSG3dJntAnmResult, 0x58);

#define NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE 1
#define NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO 2
#define NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO 4
#define NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET 8         // the matrix takes the place of the one there
#define NNS_G3D_MATANM_RESULTFLAG_TEXMTX_MULT 0x10     // it is multiplied with it
#define NNS_G3D_MATANM_RESULTFLAG_WIREFRAME 0x20

struct NNSG3dMatAnmResult {
    u32 flag;
    u32 prmMatColor0;                   // for the geometry engine, diffuse and ambient; the next ones likewise
    u32 prmMatColor1;
    u32 prmPolygonAttr;
    u32 prmTexImage;
    u32 prmTexPltt;
    fx32 scaleS;
    fx32 scaleT;
    fx16 sinR;
    fx16 cosR;
    fx32 transS;
    fx32 transT;
    u16 origWidth;                      // of the texture
    u16 origHeight;
    fx32 magW;
    fx32 magH;
};
CHECK_SIZEOF(NNSG3dMatAnmResult, 0x38);

struct NNSG3dVisAnmResult {
    BOOL isVisible;
};

// ---------------------------------------------------------------- drawing

enum NNSG3dSbcCallBackTiming {          // A: before the command
    NNS_G3D_SBC_CALLBACK_TIMING_NONE,
    NNS_G3D_SBC_CALLBACK_TIMING_A,
    NNS_G3D_SBC_CALLBACK_TIMING_B,
    NNS_G3D_SBC_CALLBACK_TIMING_C
};

enum NNSG3dSbcCommand {                 // what a model is made of
    NNS_G3D_SBC_NOP,
    NNS_G3D_SBC_RET,
    NNS_G3D_SBC_NODE,
    NNS_G3D_SBC_MTX,
    NNS_G3D_SBC_MAT,
    NNS_G3D_SBC_SHP,
    NNS_G3D_SBC_NODEDESC,
    NNS_G3D_SBC_BB,
    NNS_G3D_SBC_BBY,
    NNS_G3D_SBC_NODEMIX,
    NNS_G3D_SBC_CALLDL,
    NNS_G3D_SBC_POSSCALE,
    NNS_G3D_SBC_ENVMAP,
    NNS_G3D_SBC_PRJMAP
};

typedef void (*NNSG3dSbcCallBackFunc)(NNSG3dRS* state);

#define NNS_G3D_RENDEROBJ_FLAG_RECORD 1
#define NNS_G3D_RENDEROBJ_FLAG_NOGECMD 2
#define NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW 4
#define NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_MTXCALC 8
#define NNS_G3D_RENDEROBJ_FLAG_HINT_OBSOLETE 0x10      // the animations changed

// What to draw a model with.
struct NNSG3dRenderObj_ {
    u32 flag;
    NNSG3dResMdl* resMdl;
    NNSG3dAnmObj* anmMat;
    void* funcBlendMat;
    NNSG3dAnmObj* anmJnt;
    void* funcBlendJnt;
    NNSG3dAnmObj* anmVis;
    void* funcBlendVis;
    NNSG3dSbcCallBackFunc cbFunc;
    u8 cbCmd;
    u8 cbTiming;
    u16 dummy_;
    void (*cbInitFunc)(NNSG3dRS* state);
    void* ptrUser;
    u8* ptrUserSbc;
    NNSG3dJntAnmResult* recJntAnm;      // kept from one time to the next, when there is memory for it
    NNSG3dMatAnmResult* recMatAnm;
    u32 hintMatAnmExist[2];             // bits, by material: some animation has it
    u32 hintJntAnmExist[2];
    u32 hintVisAnmExist[2];
};
CHECK_SIZEOF(NNSG3dRenderObj, 0x54);

#define NNS_G3D_RSFLAG_NODE_VISIBLE 1
#define NNS_G3D_RSFLAG_MAT_TRANSPARENT 2        // nothing to be seen
#define NNS_G3D_RSFLAG_CURRENT_NODE_VALID 4
#define NNS_G3D_RSFLAG_CURRENT_MAT_VALID 8
#define NNS_G3D_RSFLAG_CURRENT_NODEDESC_VALID 0x10
#define NNS_G3D_RSFLAG_RETURN 0x20
#define NNS_G3D_RSFLAG_SKIP 0x40                // set by a callback: leave out what comes after it
#define NNS_G3D_RSFLAG_OPT_RECORD 0x80          // the flags of the NNSG3dRenderObj
#define NNS_G3D_RSFLAG_OPT_NOGECMD 0x100
#define NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW 0x200
#define NNS_G3D_RSFLAG_OPT_SKIP_SBCMTXCALC 0x400

#define NNS_G3D_SBC_COMMAND_NUM 32

typedef void (*NNSG3dGetJointScaleFunc)(NNSG3dJntAnmResult* result, const fx32* scale, const u8* command, u32 flag);
typedef void (*NNSG3dSendJointSRTFunc)(const NNSG3dJntAnmResult* result);
typedef void (*NNSG3dSendTexSRTFunc)(NNSG3dMatAnmResult* result);

// Where the library is in drawing a model: what callbacks get.
struct NNSG3dRS_ {
    u8* c;                              // the command
    NNSG3dRenderObj* pRenderObj;
    u32 flag;
    NNSG3dSbcCallBackFunc cbVecFunc[NNS_G3D_SBC_COMMAND_NUM];
    u8 cbVecTiming[NNS_G3D_SBC_COMMAND_NUM];           // NNSG3dSbcCallBackTiming
    u8 currentVisNode;                  // the last NODE command's
    u8 currentMat;
    u8 currentNode;                     // the last NODEDESC command's
    u8 dummy_;
    NNSG3dMatAnmResult* pMatAnmResult;
    NNSG3dJntAnmResult* pJntAnmResult;
    NNSG3dVisAnmResult* pVisAnmResult;
    u32 isMatCached[2];                 // bits, by material
    u32 isScaleCacheOne[2];             // bits, by node
    u32 isEvpCached[2];                 // bits, by node
    NNSG3dResNodeInfo* pResNodeInfo;
    NNSG3dResMat* pResMat;
    NNSG3dResShp* pResShp;
    fx32 posScale;
    fx32 invPosScale;
    NNSG3dGetJointScaleFunc funcJntScale;
    NNSG3dSendJointSRTFunc funcJntMtx;
    NNSG3dSendTexSRTFunc funcTexMtx;
    NNSG3dMatAnmResult tmpMatAnmResult;
    NNSG3dJntAnmResult tmpJntAnmResult;
    NNSG3dVisAnmResult tmpVisAnmResult;
};
CHECK_SIZEOF(NNSG3dRS_, 0x188);

inline s32 NNS_G3dRSGetCurrentNodeID(const NNSG3dRS* state)
{
    return state->flag & NNS_G3D_RSFLAG_CURRENT_NODEDESC_VALID ? state->currentNode : -1;
}

inline s32 NNS_G3dRSGetCurrentVisNodeID(const NNSG3dRS* state)
{
    return state->flag & NNS_G3D_RSFLAG_CURRENT_NODE_VALID ? state->currentVisNode : -1;
}

inline s32 NNS_G3dRSGetCurrentMatID(const NNSG3dRS* state)
{
    return state->flag & NNS_G3D_RSFLAG_CURRENT_MAT_VALID ? state->currentMat : -1;
}

// What all models share. The parameters go to the geometry engine with NNS_G3dGlbFlush.
struct NNSG3dGlb_ {
    u32 cmd0;
    u32 projectionMode;
    MtxFx44 projMtx;
    u32 cameraMode;
    MtxFx43 cameraMtx;
    u32 cmd1;
    u32 lightVec[4];
    u32 cmd2;
    u32 prmMatColor0;
    u32 prmMatColor1;
    u32 prmPolygonAttr;
    u32 prmViewPort;
    u32 cmd3;
    u32 lightColor[4];
    u32 cmd4;
    MtxFx33 prmBaseRot;
    VecFx32 prmBaseTrans;
    VecFx32 prmBaseScale;
    u32 prmTexImage;
    u32 flag;                           // the matrices worked out below that still hold
    MtxFx43 invCameraMtx;
    MtxFx43 baseCameraMtx;
    MtxFx43 invBaseCameraMtx;
    u8 unk190[0xB0];
    VecFx32 camPos;
    VecFx32 camUp;
    VecFx32 camTarget;
};

#define NNS_G3D_GLB_FLAG_FLUSH_WVP 1     // the projection the engine has contains the base and the camera
#define NNS_G3D_GLB_FLAG_FLUSH_VP 2     // it contains the camera
#define NNS_G3D_GLB_FLAG_INV_CAMERA 8
#define NNS_G3D_GLB_FLAG_BASE_CAMERA 0x80
#define NNS_G3D_GLB_FLAGS_OF_BASE 0xA4
#define NNS_G3D_GLB_FLAGS_OF_CAMERA 0xE8
#define NNS_G3D_GLB_FLAGS_OF_PROJECTION 0x50

extern "C" {
extern NNSG3dGlb_ NNS_G3dGlb;

void NNS_G3dInit();
void NNS_G3dGeFlushBuffer();
void NNS_G3dGeBufferOP_N(u32 command, const u32* parameters, u32 count);
void NNS_G3dGeUseFastDma(s32 use);
void NNS_G3dGetCurrentMtx(MtxFx43* m, MtxFx33* n);              // what is on top of the stack; may be NULL

NNSG3dResMdlSet* NNS_G3dGetMdlSet(const void* file);
NNSG3dResTex* NNS_G3dGetTex(const void* file);
NNSG3dResAnm* NNS_G3dGetAnmByIdx(const void* file, u32 index);
s32 NNS_G3dGetResDictIdxByName(const NNSG3dResDict* dict, const NNSG3dResName* name);   // -1: none
void* NNS_G3dGetResDataByName(const NNSG3dResDict* dict, const NNSG3dResName* name);     // NULL: none
BOOL NNS_G3dResDefaultSetup(void* file);                        // moves its textures to video memory

// Textures and palettes to video memory; the keys are what NNS_GfdDefaultFuncAllocTexVram and the like gave for the sizes.
u32 NNS_G3dTexGetRequiredSize(const NNSG3dResTex* tex);
u32 NNS_G3dTex4x4GetRequiredSize(const NNSG3dResTex* tex);
u32 NNS_G3dPlttGetRequiredSize(const NNSG3dResTex* tex);
void NNS_G3dTexSetTexKey(NNSG3dResTex* tex, u32 key, u32 key4x4);
void NNS_G3dPlttSetPlttKey(NNSG3dResTex* tex, u32 key);
void NNS_G3dTexLoad(NNSG3dResTex* tex, BOOL beginAndEnd);       // whether it calls GX_BeginLoadTex and GX_EndLoadTex
void NNS_G3dPlttLoad(NNSG3dResTex* tex, BOOL beginAndEnd);
BOOL NNS_G3dBindMdlSet(NNSG3dResMdlSet* set, const NNSG3dResTex* tex);       // tells the materials where they are
BOOL NNS_G3dBindMdlPltt(NNSG3dResMdl* mdl, const NNSG3dResTex* tex);

u32 NNS_G3dAnmObjCalcSizeRequired(const NNSG3dResAnm* anm, const NNSG3dResMdl* mdl);
void NNS_G3dAnmObjInit(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl, const NNSG3dResTex* tex);
void NNS_G3dRenderObjInit(NNSG3dRenderObj* object, NNSG3dResMdl* mdl);
void NNS_G3dRenderObjAddAnmObj(NNSG3dRenderObj* object, NNSG3dAnmObj* anm);
void NNS_G3dRenderObjRemoveAnmObj(NNSG3dRenderObj* object, NNSG3dAnmObj* anm);
void NNS_G3dRenderObjSetCallBack(NNSG3dRenderObj* object, NNSG3dSbcCallBackFunc function, u8* address, u8 command, NNSG3dSbcCallBackTiming timing);
void NNS_G3dRenderObjSetInitFunc(NNSG3dRenderObj* object, NNSG3dSbcCallBackFunc function);
void NNS_G3dDraw(NNSG3dRenderObj* object);
void NNS_G3dDraw1Mat1Shp(const NNSG3dResMdl* mdl, u32 matID, u32 shpID, BOOL sendMat);

// A model's materials, one or all of them.
void NNS_G3dMdlSetMdlAlpha(NNSG3dResMdl* mdl, u32 matID, s32 alpha);
void NNS_G3dMdlSetMdlPolygonID(NNSG3dResMdl* mdl, u32 matID, s32 polygonID);
void NNS_G3dMdlSetMdlDiff(NNSG3dResMdl* mdl, u32 matID, u16 color);
void NNS_G3dMdlSetMdlAmb(NNSG3dResMdl* mdl, u32 matID, u16 color);
void NNS_G3dMdlSetMdlEmi(NNSG3dResMdl* mdl, u32 matID, u16 color);
void NNS_G3dMdlSetMdlPolygonMode(NNSG3dResMdl* mdl, u32 matID, s32 mode);
void NNS_G3dMdlSetMdlLightEnableFlag(NNSG3dResMdl* mdl, u32 matID, s32 lights);
void NNS_G3dMdlSetMdlFogEnableFlag(NNSG3dResMdl* mdl, u32 matID, s32 enable);
void NNS_G3dMdlSetMdlDiffAll(NNSG3dResMdl* mdl, u16 color);
void NNS_G3dMdlSetMdlAmbAll(NNSG3dResMdl* mdl, u16 color);
void NNS_G3dMdlSetMdlLightEnableFlagAll(NNSG3dResMdl* mdl, s32 lights);
void NNS_G3dMdlSetMdlPolygonModeAll(NNSG3dResMdl* mdl, s32 mode);       // GXPolygonMode
void NNS_G3dMdlSetMdlPolygonIDAll(NNSG3dResMdl* mdl, s32 polygonID);
void NNS_G3dMdlSetMdlAlphaAll(NNSG3dResMdl* mdl, s32 alpha);
void NNS_G3dMdlSetMdlFogEnableFlagAll(NNSG3dResMdl* mdl, s32 enable);
void NNSi_G3dModifyMatFlag(NNSG3dResMdl* mdl, s32 set, u32 flag);
void NNSi_G3dModifyPolygonAttrMask(NNSG3dResMdl* mdl, s32 set, u32 mask);

void NNS_G3dGlbInit();
void NNS_G3dGlbFlushP();
void NNS_G3dGlbLightVector(s32 light, fx16 x, fx16 y, fx16 z);
void NNS_G3dGlbLightColor(s32 light, u16 color);
void NNS_G3dGlbMaterialColorDiffAmb(u16 diffuse, u16 ambient, s32 setVertexColor);
void NNS_G3dGlbMaterialColorSpecEmi(u16 specular, u16 emission, s32 shininess);
void NNS_G3dGlbPolygonAttr(s32 lights, s32 polygonMode, s32 cull, s32 polygonID, s32 alpha, s32 misc);
void NNS_G3dGlbSetBaseTrans(const VecFx32* trans);
void NNS_G3dGlbSetBaseScale(const VecFx32* scale);
const MtxFx43* NNS_G3dGlbGetInvV();
const MtxFx43* NNS_G3dGlbGetWV();
const MtxFx43* NNS_G3dGlbGetInvWV();
}

inline void NNS_G3dGlbSetBaseRot(const MtxFx33* rot)
{
    MI_Copy36B(rot, &NNS_G3dGlb.prmBaseRot);
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_BASE;
}

inline void NNS_G3dGlbPerspectiveW(fx32 fovySin, fx32 fovyCos, fx32 aspect, fx32 near, fx32 far, fx32 scaleW)
{
    G3i_PerspectiveW_(fovySin, fovyCos, aspect, near, far, scaleW, false, &NNS_G3dGlb.projMtx);
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_PROJECTION;
}

inline void NNS_G3dGlbOrthoW(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 near, fx32 far, fx32 scaleW)
{
    G3i_OrthoW_(top, bottom, left, right, near, far, scaleW, false, &NNS_G3dGlb.projMtx);
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_PROJECTION;
}

inline void NNS_G3dGlbLookAt(const VecFx32* position, const VecFx32* up, const VecFx32* target)
{
    G3i_LookAt_(position, up, target, false, &NNS_G3dGlb.cameraMtx);
    NNS_G3dGlb.camPos = *position;
    NNS_G3dGlb.camUp = *up;
    NNS_G3dGlb.camTarget = *target;
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_CAMERA;
}

// ---------------------------------------------------------------- the managers of the textures' video memory

extern "C" {
// What the managers put here. The low half of a key is the address in the texture memory, 1/8.
extern u32 (*NNS_GfdDefaultFuncAllocTexVram)(u32 size, BOOL is4x4, u32 fromStart);
extern u32 (*NNS_GfdDefaultFuncAllocPlttVram)(u32 size, BOOL is4Pltt, u32 fromStart);
extern s32 (*NNS_GfdDefaultFuncFreeTexVram)(u32 key);           // 0: done
extern s32 (*NNS_GfdDefaultFuncFreePlttVram)(u32 key);
void NNS_GfdInitFrmTexVramManager(u16 slots, s32 useAsDefault);
void NNS_GfdInitFrmPlttVramManager(u32 size, s32 useAsDefault);
u32 NNS_GfdAllocFrmTexVram(u32 size, BOOL is4x4, u32 fromStart);        // fromStart counts for palettes only
s32 NNS_GfdFreeFrmTexVram(u32 key);                             // does nothing: only a state gives memory back
void NNS_GfdResetFrmTexVramState();
u32 NNS_GfdAllocFrmPlttVram(u32 size, BOOL is4Pltt, u32 fromStart);
s32 NNS_GfdFreeFrmPlttVram(u32 key);
void NNS_GfdResetFrmPlttVramState();
void NNS_GfdGetFrmTexVramState(void* state);                    // to give back what is taken after this
void NNS_GfdSetFrmTexVramState(const void* state);
void NNS_GfdGetFrmPlttVramState(void* state);
void NNS_GfdSetFrmPlttVramState(const void* state);
}
