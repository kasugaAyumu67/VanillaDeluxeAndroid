#include "Nitro/G3dInternal.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// The commands that every model has: nodes, their matrices, materials and shapes.

extern "C" {
NNSG3dFuncSbcMat NNSi_G3dDrawMaterialFuncs[4] = { NNSi_G3dDrawMaterial };
NNSG3dFuncSbcShp NNSi_G3dDrawShapeFuncs[4] = { NNSi_G3dDrawShape };

extern const u32 NNSi_G3dMatColorMasks[8] = {
    0x00000000, 0x00007FFF, 0x7FFF0000, 0x7FFF7FFF, 0x00008000, 0x0000FFFF, 0x7FFF8000, 0x7FFFFFFF
};

extern const u8 NNSi_G3dNodePivotPlaces[9][4] = {
    { 4, 5, 7, 8 }, { 3, 5, 6, 8 }, { 3, 4, 6, 7 },
    { 1, 2, 7, 8 }, { 0, 2, 6, 8 }, { 0, 1, 6, 7 },
    { 1, 2, 4, 5 }, { 0, 2, 3, 5 }, { 0, 1, 3, 4 }
};
}

// ---------------------------------------------------------------- materials

void NNSi_G3dFuncSbc_MAT(NNSG3dRS* state, u32 option)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW)) {
        u32 index = state->c[1];
        // For a node that isn't seen, only the first time: the next one may go on with it.
        if (state->flag & NNS_G3D_RSFLAG_NODE_VISIBLE
            || !(state->flag & NNS_G3D_RSFLAG_CURRENT_MAT_VALID && index == state->currentMat)) {
            const NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(state->pResMat, index);
            NNSi_G3dDrawMaterialFuncs[mat->itemTag](state, option, mat, index);
        }
    }
    state->c += 2;
}

// The parts of a color word that the model has itself, the others are the same for all models.
static inline u32 chooseColors(u32 forAll, u32 ofModel, u32 bits)
{
    u32 mask = NNSi_G3dMatColorMasks[bits & 7];
    return (forAll & ~mask) | (ofModel & mask);
}

static inline void calcMaterial(NNSG3dRS* state, NNSG3dMatAnmResult* result, const NNSG3dResMatData* mat, u32 index)
{
    result->flag = 0;
    if (NNS_G3dGetMatDataByIdx(state->pResMat, index)->flag & NNS_G3D_MATFLAG_WIREFRAME)
        result->flag |= NNS_G3D_MATANM_RESULTFLAG_WIREFRAME;
    result->prmMatColor0 = chooseColors(NNS_G3dGlb.prmMatColor0, mat->diffAmb, mat->flag >> 6);
    result->prmMatColor1 = chooseColors(NNS_G3dGlb.prmMatColor1, mat->specEmi, mat->flag >> 9);
    result->prmPolygonAttr = (NNS_G3dGlb.prmPolygonAttr & ~mat->polyAttrMask) | (mat->polyAttr & mat->polyAttrMask);
    result->prmTexImage = mat->texImageParam;
    result->prmTexPltt = mat->texPlttBase;

    if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_USE) {
        const fx32* values = (const fx32*)(mat + 1);
        if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_SCALE_ONE) {
            result->flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE;
        } else {
            result->scaleS = *values++;
            result->scaleT = *values++;
        }
        if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_ROT_ZERO) {
            result->flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO;
        } else {
            const fx16* rotation = (const fx16*)values++;
            result->sinR = rotation[0];
            result->cosR = rotation[1];
        }
        if (mat->flag & NNS_G3D_MATFLAG_TEXMTX_TRANS_ZERO) {
            result->flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO;
        } else {
            result->transS = values[0];
            result->transT = values[1];
        }
        result->flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET;
    }

    const NNSG3dRenderObj* object = state->pRenderObj;
    if (object->anmMat != NULL && NNSi_G3dGetBit(object->hintMatAnmExist, index))
        ((NNSG3dFuncAnmBlendMat)object->funcBlendMat)(result, object->anmMat, index);

    if (result->flag & (NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET | NNS_G3D_MATANM_RESULTFLAG_TEXMTX_MULT)) {
        result->origWidth = mat->origWidth;
        result->origHeight = mat->origHeight;
        result->magW = mat->magW;
        result->magH = mat->magH;
    }
}

// What was recorded, what this drawing already worked out, or a new one.
static inline NNSG3dMatAnmResult* getMaterial(NNSG3dRS* state, u32 option, const NNSG3dResMatData* mat, u32 index)
{
    NNSG3dMatAnmResult* record = state->pRenderObj->recMatAnm;
    if (record != NULL && !(state->flag & NNS_G3D_RSFLAG_OPT_RECORD))
        return &record[index];
    if ((option == NNS_G3D_SBC_OPTION_STORE || option == NNS_G3D_SBC_OPTION_RESTORE)
        && NNSi_G3dGetBit(state->isMatCached, index))
        return record != NULL ? &record[index] : &NNSi_G3dMatCache[index];

    NNSG3dMatAnmResult* result = &state->tmpMatAnmResult;
    if (record != NULL) {
        NNSi_G3dSetBit(state->isMatCached, index);
        result = &record[index];
    } else if (option == NNS_G3D_SBC_OPTION_RESTORE) {
        NNSi_G3dSetBit(state->isMatCached, index);
        result = &NNSi_G3dMatCache[index];
    }
    calcMaterial(state, result, mat, index);
    return result;
}

static inline void sendMaterial(NNSG3dRS* state)
{
    NNSG3dMatAnmResult* result = state->pMatAnmResult;
    if (!(result->prmPolygonAttr & GX_POLYGON_ATTR_ALPHA_MASK)) {
        state->flag |= NNS_G3D_RSFLAG_MAT_TRANSPARENT;
        return;
    }
    if (result->flag & NNS_G3D_MATANM_RESULTFLAG_WIREFRAME)
        result->prmPolygonAttr &= ~GX_POLYGON_ATTR_ALPHA_MASK;
    state->flag &= ~NNS_G3D_RSFLAG_MAT_TRANSPARENT;
    if (state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD)
        return;
    u32 parameters[6] = {
        result->prmMatColor0,
        result->prmMatColor1,
        result->prmPolygonAttr,
        G3OP_PACK(G3OP_TEXIMAGE_PARAM, G3OP_TEXPLTT_BASE, G3OP_NOP, G3OP_NOP),
        result->prmTexImage,
        result->prmTexPltt
    };
    NNS_G3dGeBufferOP_N(G3OP_PACK(G3OP_DIF_AMB, G3OP_SPE_EMI, G3OP_POLYGON_ATTR, G3OP_NOP), parameters,
                        sizeof(parameters) / 4);
    if (result->flag & (NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET | NNS_G3D_MATANM_RESULTFLAG_TEXMTX_MULT))
        state->funcTexMtx(result);
}

void NNSi_G3dDrawMaterial(NNSG3dRS* state, u32 option, const NNSG3dResMatData* mat, u32 index)
{
    state->currentMat = index;
    state->flag |= NNS_G3D_RSFLAG_CURRENT_MAT_VALID;
    state->pMatAnmResult = &state->tmpMatAnmResult;
    u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_MAT);
    if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_MAT, timing, NNS_G3D_SBC_CALLBACK_TIMING_A))
        state->pMatAnmResult = getMaterial(state, option, mat, index);
    if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_MAT, timing, NNS_G3D_SBC_CALLBACK_TIMING_B))
        sendMaterial(state);
    NNSi_G3dCallBack(state, NNS_G3D_SBC_MAT, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
}

// ---------------------------------------------------------------- nodes

// Takes a matrix from the stack for the shapes that follow.
void NNSi_G3dFuncSbc_MTX(NNSG3dRS* state, u32)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW) && state->flag & NNS_G3D_RSFLAG_NODE_VISIBLE) {
        u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_MTX);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_MTX, timing, NNS_G3D_SBC_CALLBACK_TIMING_A)) {
            u32 slot = state->c[1];
            if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
                NNS_G3dGeRestoreMtx(slot);
        }
        NNSi_G3dCallBack(state, NNS_G3D_SBC_MTX, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
    }
    state->c += 2;
}

// Whether what follows is seen.
void NNSi_G3dFuncSbc_NODE(NNSG3dRS* state, u32)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW)) {
        state->currentVisNode = state->c[1];
        u32 node = state->currentVisNode;
        state->flag |= NNS_G3D_RSFLAG_CURRENT_NODE_VALID;
        state->pVisAnmResult = &state->tmpVisAnmResult;
        u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_NODE);
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_NODE, timing, NNS_G3D_SBC_CALLBACK_TIMING_A)) {
            const NNSG3dRenderObj* object = state->pRenderObj;
            if (object->anmVis == NULL || !NNSi_G3dGetBit(object->hintVisAnmExist, node)
                || !((NNSG3dFuncAnmBlendVis)object->funcBlendVis)(state->pVisAnmResult, object->anmVis, node))
                state->pVisAnmResult->isVisible = state->c[2] & 1;
        }
        if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_NODE, timing, NNS_G3D_SBC_CALLBACK_TIMING_B)) {
            if (state->pVisAnmResult->isVisible)
                state->flag |= NNS_G3D_RSFLAG_NODE_VISIBLE;
            else
                state->flag &= ~NNS_G3D_RSFLAG_NODE_VISIBLE;
        }
        NNSi_G3dCallBack(state, NNS_G3D_SBC_NODE, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
    }
    state->c += 3;
}

// Reads a rotation that leaves one axis alone. The first number stands in the node itself.
static inline void readPivot(MtxFx33* rot, const NNSG3dResNodeData* node, const fx16* values)
{
    u32 place = NNS_G3D_RESNODE_PIVOT_PLACE(node->flag);
    const u8* others = NNSi_G3dNodePivotPlaces[place];
    fx32* m = rot->m[0];
    fx32 a = values[0];
    fx32 b = values[1];
    MI_Zero36B(rot);
    m[place] = node->flag & NNS_G3D_RESNODE_PIVOT_MINUS ? -FX32(1) : FX32(1);
    m[others[0]] = a;
    m[others[1]] = b;
    m[others[2]] = node->flag & NNS_G3D_RESNODE_PIVOT_C_MINUS ? -b : b;
    m[others[3]] = node->flag & NNS_G3D_RESNODE_PIVOT_D_MINUS ? -a : a;
}

// The joint as it is in the model.
static inline void readNode(NNSG3dRS* state, NNSG3dJntAnmResult* result, u32 index)
{
    const NNSG3dResNodeData* node = NNS_G3dGetNodeDataByIdx(state->pResNodeInfo, index);
    const fx32* values = (const fx32*)(node + 1);
    if (node->flag & NNS_G3D_RESNODE_TRANS_ZERO) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO;
    } else {
        result->trans.x = *values++;
        result->trans.y = *values++;
        result->trans.z = *values++;
    }
    if (node->flag & NNS_G3D_RESNODE_ROT_ZERO) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    } else if (node->flag & NNS_G3D_RESNODE_PIVOT) {
        readPivot(&result->rot, node, (const fx16*)values);
        values++;
    } else {
        const fx16* rest = (const fx16*)values;
        result->rot.m[0][0] = node->_00;
        result->rot.m[0][1] = rest[0];
        result->rot.m[0][2] = rest[1];
        result->rot.m[1][0] = rest[2];
        result->rot.m[1][1] = rest[3];
        result->rot.m[1][2] = rest[4];
        result->rot.m[2][0] = rest[5];
        result->rot.m[2][1] = rest[6];
        result->rot.m[2][2] = rest[7];
        values += 4;
    }
    state->funcJntScale(result, values, state->c, node->flag);
}

static inline NNSG3dJntAnmResult* getJoint(NNSG3dRS* state, u32 node)
{
    const NNSG3dRenderObj* object = state->pRenderObj;
    NNSG3dJntAnmResult* result = &state->tmpJntAnmResult;
    if (object->recJntAnm != NULL) {
        result = &object->recJntAnm[node];
        if (!(state->flag & NNS_G3D_RSFLAG_OPT_RECORD))
            return result;
    }
    result->flag = 0;
    if (object->anmJnt == NULL || !((NNSG3dFuncAnmBlendJnt)object->funcBlendJnt)(result, object->anmJnt, node))
        readNode(state, result, node);
    return result;
}

// Makes a joint's matrix: from the parent's, on the stack or the last one, to a place there.
void NNSi_G3dFuncSbc_NODEDESC(NNSG3dRS* state, u32 option)
{
    u32 size = 4;
    u32 node = state->c[1];
    state->currentNode = node;
    state->flag |= NNS_G3D_RSFLAG_CURRENT_NODEDESC_VALID;

    if (state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCMTXCALC) {        // the stack still has it
        if (NNSi_G3dSbcRestores(option))
            size++;
        if (NNSi_G3dSbcStores(option)) {
            size++;
            if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD)) {
                NNS_G3dGeRestoreMtx(state->c[4]);
#ifdef NSMB_PC
                PC_sendJoint(node);
#endif
            }
        }
        state->c += size;
        return;
    }

    if (NNSi_G3dSbcRestores(option)) {
        size++;
        u32 slot = option == NNS_G3D_SBC_OPTION_RESTORE ? state->c[4] : state->c[5];
        if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            NNS_G3dGeRestoreMtx(slot);
    }

    state->pJntAnmResult = &state->tmpJntAnmResult;
    u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_NODEDESC);
    if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_NODEDESC, timing, NNS_G3D_SBC_CALLBACK_TIMING_A))
        state->pJntAnmResult = getJoint(state, node);
    if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_NODEDESC, timing, NNS_G3D_SBC_CALLBACK_TIMING_B)) {
        if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            state->funcJntMtx(state->pJntAnmResult);
    }
    state->pJntAnmResult = NULL;
    bool isSkipped = NNSi_G3dCallBack(state, NNS_G3D_SBC_NODEDESC, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
#ifdef NSMB_PC
    PC_sendJoint(node);
#endif

    if (NNSi_G3dSbcStores(option)) {
        size++;
        if (!isSkipped && !(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            NNS_G3dGeStoreMtx(state->c[4]);
    }
    state->c += size;
}

// ---------------------------------------------------------------- the rest

void NNSi_G3dFuncSbc_NOP(NNSG3dRS* state, u32)
{
    if (state->cbVecFunc[NNS_G3D_SBC_NOP] != NULL)
        state->cbVecFunc[NNS_G3D_SBC_NOP](state);
    state->c += 1;
}

// The vertices are smaller than the model, and their numbers more exact.
void NNSi_G3dFuncSbc_POSSCALE(NNSG3dRS* state, u32 option)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD) && !(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW)) {
        fx32 scale = option == 0 ? state->posScale : state->invPosScale;
        NNS_G3dGeScale(scale, scale, scale);
    }
    state->c += 1;
}

void NNSi_G3dFuncSbc_RET(NNSG3dRS* state, u32)
{
    if (state->cbVecFunc[NNS_G3D_SBC_RET] != NULL)
        state->cbVecFunc[NNS_G3D_SBC_RET](state);
    state->flag |= NNS_G3D_RSFLAG_RETURN;
}

void NNSi_G3dFuncSbc_SHP(NNSG3dRS* state, u32 option)
{
    if (!(state->flag & NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW) && state->flag & NNS_G3D_RSFLAG_NODE_VISIBLE
        && !(state->flag & NNS_G3D_RSFLAG_MAT_TRANSPARENT)) {
        u32 index = state->c[1];
        const NNSG3dResShpData* shp = NNS_G3dGetShpDataByIdx(state->pResShp, index);
        NNSi_G3dDrawShapeFuncs[shp->itemTag](state, option, shp, index);
    }
    state->c += 2;
}

void NNSi_G3dDrawShape(NNSG3dRS* state, u32, const NNSG3dResShpData* shp, u32)
{
    u32 timing = NNSi_G3dGetCallBackTiming(state, NNS_G3D_SBC_SHP);
    if (!NNSi_G3dCallBack(state, NNS_G3D_SBC_SHP, timing, NNS_G3D_SBC_CALLBACK_TIMING_A)) {
        if (!(state->flag & NNS_G3D_RSFLAG_OPT_NOGECMD))
            NNS_G3dGeSendDL((const u8*)shp + shp->ofsDL, shp->sizeDL);
    }
    NNSi_G3dCallBack(state, NNS_G3D_SBC_SHP, timing, NNS_G3D_SBC_CALLBACK_TIMING_B);
    NNSi_G3dCallBack(state, NNS_G3D_SBC_SHP, timing, NNS_G3D_SBC_CALLBACK_TIMING_C);
}
