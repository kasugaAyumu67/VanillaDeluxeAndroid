#include "Nitro/G3dInternal.hpp"

// Objects that say how to draw a model, and the animations that they carry.

#define PRIORITY_DEFAULT 127
#define ANM_OBJ_SIZE(count) (((count) * sizeof(u16) + 0x1C) & ~3)

extern "C" {
BOOL removeLink_(NNSG3dAnmObj** list, NNSG3dAnmObj* anm);
void addLink_(NNSG3dAnmObj** list, NNSG3dAnmObj* anm);

u32 NNSi_G3dAnmObjInitFuncCount = 5;

NNSG3dFuncAnmVis NNSi_G3dFuncAnmVis = NNSi_G3dAnmCalcNsBva;
NNSG3dFuncAnmJnt NNSi_G3dFuncAnmJnt = NNSi_G3dAnmCalcNsBca;
NNSG3dFuncAnmMat NNSi_G3dFuncAnmTexSRT = NNSi_G3dAnmCalcNsBta;
NNSG3dFuncAnmMat NNSi_G3dFuncAnmTexPat = NNSi_G3dAnmCalcNsBtp;
NNSG3dFuncAnmMat NNSi_G3dFuncAnmMatColor = NNSi_G3dAnmCalcNsBma;

NNSG3dFuncAnmBlendVis NNSi_G3dDefaultBlendVis = NNSi_G3dAnmBlendVis;
NNSG3dFuncAnmBlendJnt NNSi_G3dDefaultBlendJnt = NNSi_G3dAnmBlendJnt;
NNSG3dFuncAnmBlendMat NNSi_G3dDefaultBlendMat = NNSi_G3dAnmBlendMat;

NNSG3dAnmObjInitFunc NNSi_G3dAnmObjInitFuncs[10] = {
    { NNS_G3D_ANM_CATEGORY_MATERIAL, NNS_G3D_ANM_TYPE('A', 'M'), NNSi_G3dAnmObjInitNsBma },
    { NNS_G3D_ANM_CATEGORY_MATERIAL, NNS_G3D_ANM_TYPE('P', 'T'), NNSi_G3dAnmObjInitNsBtp },
    { NNS_G3D_ANM_CATEGORY_MATERIAL, NNS_G3D_ANM_TYPE('A', 'T'), NNSi_G3dAnmObjInitNsBta },
    { NNS_G3D_ANM_CATEGORY_VISIBILITY, NNS_G3D_ANM_TYPE('A', 'V'), NNSi_G3dAnmObjInitNsBva },
    { NNS_G3D_ANM_CATEGORY_JOINT, NNS_G3D_ANM_TYPE('A', 'C'), NNSi_G3dAnmObjInitNsBca },
};

void NNS_G3dRenderObjSetInitFunc(NNSG3dRenderObj* object, NNSG3dSbcCallBackFunc function)
{
    object->cbInitFunc = function;
}

// The library has no use for the address: a callback counts for all commands of a kind.
void NNS_G3dRenderObjSetCallBack(NNSG3dRenderObj* object, NNSG3dSbcCallBackFunc function, u8* address, u8 command,
                                 NNSG3dSbcCallBackTiming timing)
{
    object->cbFunc = function;
    object->cbCmd = command;
    object->cbTiming = timing;
}

void NNS_G3dRenderObjRemoveAnmObj(NNSG3dRenderObj* object, NNSG3dAnmObj* anm)
{
    if (removeLink_(&object->anmMat, anm) || removeLink_(&object->anmJnt, anm) || removeLink_(&object->anmVis, anm))
        object->flag |= NNS_G3D_RENDEROBJ_FLAG_HINT_OBSOLETE;
}

BOOL removeLink_(NNSG3dAnmObj** list, NNSG3dAnmObj* anm)
{
    NNSG3dAnmObj* previous = *list;
    if (previous == NULL)
        return false;
    if (previous == anm) {
        *list = previous->next;
        anm->next = NULL;
        return true;
    }
    for (NNSG3dAnmObj* at = previous->next; at != NULL; at = at->next) {
        if (at == anm) {
            previous->next = at->next;
            at->next = NULL;
            return true;
        }
        previous = at;
    }
    return false;
}

void NNS_G3dRenderObjAddAnmObj(NNSG3dRenderObj* object, NNSG3dAnmObj* anm)
{
    switch (((const NNSG3dResAnm*)anm->resAnm)->category) {
    case NNS_G3D_ANM_CATEGORY_MATERIAL:
        updateHintVec_(object->hintMatAnmExist, anm);
        addLink_(&object->anmMat, anm);
        break;
    case NNS_G3D_ANM_CATEGORY_JOINT:
        updateHintVec_(object->hintJntAnmExist, anm);
        addLink_(&object->anmJnt, anm);
        break;
    case NNS_G3D_ANM_CATEGORY_VISIBILITY:
        updateHintVec_(object->hintVisAnmExist, anm);
        addLink_(&object->anmVis, anm);
        break;
    }
}

static inline NNSG3dAnmObj* lastOf(NNSG3dAnmObj* anm)
{
    while (anm->next != NULL)
        anm = anm->next;
    return anm;
}

// Puts a chain of animations in: the list goes from the lowest priority to the highest.
void addLink_(NNSG3dAnmObj** list, NNSG3dAnmObj* anm)
{
    NNSG3dAnmObj* previous = *list;
    if (previous == NULL) {
        *list = anm;
        return;
    }
    NNSG3dAnmObj* at = previous->next;
    if (at == NULL) {
        if (previous->priority > anm->priority) {
            lastOf(anm)->next = previous;
            *list = anm;
        } else {
            previous->next = anm;
        }
        return;
    }
    // The first one's own priority isn't looked at when there are more.
    while (at != NULL) {
        if (at->priority >= anm->priority) {
            NNSG3dAnmObj* last = lastOf(anm);
            previous->next = anm;
            last->next = at;
            return;
        }
        previous = at;
        at = at->next;
    }
    previous->next = anm;
}

void NNS_G3dRenderObjInit(NNSG3dRenderObj* object, NNSG3dResMdl* mdl)
{
    MI_CpuClear32(object, sizeof(NNSG3dRenderObj));
    object->funcBlendMat = (void*)NNSi_G3dDefaultBlendMat;
    object->funcBlendJnt = (void*)NNSi_G3dDefaultBlendJnt;
    object->funcBlendVis = (void*)NNSi_G3dDefaultBlendVis;
    object->resMdl = mdl;
}

void NNS_G3dAnmObjInit(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl, const NNSG3dResTex* tex)
{
    object->frame = 0;
    object->resAnm = anm;
    object->next = NULL;
    object->priority = PRIORITY_DEFAULT;
    object->ratio = FX32(1);
    object->resTex = tex;

    for (u32 i = 0; i < NNSi_G3dAnmObjInitFuncCount; i++) {
        const NNSG3dAnmObjInitFunc* entry = &NNSi_G3dAnmObjInitFuncs[i];
        if (anm->category == entry->category && anm->type == entry->type) {
            entry->func(object, anm, mdl);
            return;
        }
    }
}

// An NNSG3dAnmObj with a number for each thing it can move.
u32 NNS_G3dAnmObjCalcSizeRequired(const NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    switch (anm->category) {
    case NNS_G3D_ANM_CATEGORY_MATERIAL:
        return ANM_OBJ_SIZE(mdl->info.numMat);
    case NNS_G3D_ANM_CATEGORY_JOINT:
        return ANM_OBJ_SIZE(mdl->info.numNode);
    case NNS_G3D_ANM_CATEGORY_VISIBILITY:
        return ANM_OBJ_SIZE(mdl->info.numNode);
    }
    return 0;
}
}
