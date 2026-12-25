#include "Nitro/G3dInternal.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

extern "C" {
void G3dDrawInternal_(NNSG3dRS* state, NNSG3dRenderObj* object);
void G3dDrawInternal_Loop_(NNSG3dRS* state);
}

// The same as NNSi_G3dUpdateHints.
void updateHintVec_(u32* bits, const NNSG3dAnmObj* object)
{
    for (; object != NULL; object = object->next) {
        for (s32 i = 0; i < object->numMapData; i++) {
            if (object->mapData[i] & NNS_G3D_ANMOBJ_MAPDATA_EXIST)
                NNSi_G3dSetBit(bits, i);
        }
    }
}

void G3dDrawInternal_(NNSG3dRS* state, NNSG3dRenderObj* object)
{
    MIi_CpuClearFast(0, state, sizeof(*state));
    state->isScaleCacheOne[0] = 1;                  // the first node's
    state->flag = NNS_G3D_RSFLAG_NODE_VISIBLE;
    state->c = object->ptrUserSbc != NULL ? object->ptrUserSbc : (u8*)object->resMdl + object->resMdl->ofsSbc;
    state->pRenderObj = object;
    state->pResNodeInfo = NNS_G3dGetNodeInfo(object->resMdl);
    state->pResMat = NNS_G3dGetMat(object->resMdl);
    state->pResShp = NNS_G3dGetShp(object->resMdl);
    state->funcJntScale = NNSi_G3dJointScaleFuncs[object->resMdl->info.scalingRule];
    state->funcJntMtx = NNSi_G3dSendJointFuncs[object->resMdl->info.scalingRule];
    state->funcTexMtx = NNSi_G3dSendTexSRTFuncs[object->resMdl->info.texMtxMode];
    state->posScale = object->resMdl->info.posScale;
    state->invPosScale = object->resMdl->info.invPosScale;
    if (object->cbFunc != NULL && object->cbCmd < NNS_G3D_SBC_COMMAND_NUM) {
        state->cbVecFunc[object->cbCmd] = object->cbFunc;
        state->cbVecTiming[object->cbCmd] = object->cbTiming;
    }
    if (object->flag & NNS_G3D_RENDEROBJ_FLAG_RECORD)
        state->flag |= NNS_G3D_RSFLAG_OPT_RECORD;
    if (object->flag & NNS_G3D_RENDEROBJ_FLAG_NOGECMD)
        state->flag |= NNS_G3D_RSFLAG_OPT_NOGECMD;
    if (object->flag & NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW)
        state->flag |= NNS_G3D_RSFLAG_OPT_SKIP_SBCDRAW;
    if (object->flag & NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_MTXCALC)
        state->flag |= NNS_G3D_RSFLAG_OPT_SKIP_SBCMTXCALC;
    if (object->cbInitFunc != NULL)
        object->cbInitFunc(state);
    G3dDrawInternal_Loop_(state);
    object->flag &= ~NNS_G3D_RENDEROBJ_FLAG_RECORD;
}

void G3dDrawInternal_Loop_(NNSG3dRS* state)
{
    do {
        state->flag &= ~NNS_G3D_RSFLAG_SKIP;
        u32 command = *state->c;
        NNS_G3dFuncSbcTable[command & NNS_G3D_SBC_COMMAND_MASK](state, command & NNS_G3D_SBC_OPTION_MASK);
    } while (!(state->flag & NNS_G3D_RSFLAG_RETURN));
}

void NNS_G3dDraw(NNSG3dRenderObj* object)
{
    if (object->flag & NNS_G3D_RENDEROBJ_FLAG_HINT_OBSOLETE) {
        MI_CpuClear32(object->hintMatAnmExist, sizeof(object->hintMatAnmExist));
        MI_CpuClear32(object->hintJntAnmExist, sizeof(object->hintJntAnmExist));
        MI_CpuClear32(object->hintVisAnmExist, sizeof(object->hintVisAnmExist));
        if (object->anmMat != NULL)
            NNSi_G3dUpdateHints(object->hintMatAnmExist, object->anmMat);
        if (object->anmJnt != NULL)
            NNSi_G3dUpdateHints(object->hintJntAnmExist, object->anmJnt);
        if (object->anmVis != NULL)
            NNSi_G3dUpdateHints(object->hintVisAnmExist, object->anmVis);
        object->flag &= ~NNS_G3D_RENDEROBJ_FLAG_HINT_OBSOLETE;
    }
#ifdef NSMB_PC
    PC_tag3D(PC_owner, (u32)object);
    PC_tagHeld = true;
    PC_beginModel(object);
#endif
    if (NNS_G3dRS != NULL) {
        G3dDrawInternal_(NNS_G3dRS, object);
    } else {
        NNSG3dRS state;
        NNS_G3dRS = &state;
        G3dDrawInternal_(&state, object);
        NNS_G3dRS = NULL;
    }
#ifdef NSMB_PC
    PC_endModel();
    PC_tagHeld = false;
#endif
}
