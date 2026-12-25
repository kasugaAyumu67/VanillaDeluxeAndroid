#include "Nitro/G3dInternal.hpp"

// Animations of materials (colors, textures that move, textures that change) and of what is seen. They know whole frames
// only.

#define CONSTANT_VALUE(info) ((info) & 0xFFFF)
#define VALUES_OFFSET(info) ((info) & 0xFFFF)

#define RGB_RED_BLUE GX_RGB(31, 0, 31)
#define RGB_GREEN GX_RGB(0, 31, 0)

#define NO_ROTATION ((u32)FX32(1) << 16)        // sine 0, cosine 1
#define NO_PALETTE 0xFF

// Finds the materials that an animation's names mean.
static inline void connectMaterials(NNSG3dAnmObj* object, const NNSG3dResDict* names, const NNSG3dResMat* mat)
{
    for (u32 i = 0; i < names->numEntry; i++) {
        s32 material = NNS_G3dGetResDictIdxByName(&mat->dict, NNS_G3dGetResNameByIdx(names, i));
        if (material >= 0)
            object->mapData[material] = i | NNS_G3D_ANMOBJ_MAPDATA_EXIST;
    }
}

extern "C" {
u32 NNSi_G3dGetMatCAnmAlpha(const NNSG3dResMatCAnm* anm, u32 track, u32 frame);
u32 NNSi_G3dGetMatCAnmColor(const NNSG3dResMatCAnm* anm, u32 track, u32 frame);
void NNSi_G3dGetTexSRTAnm(const NNSG3dResTexSRTAnm* anm, u32 index, u32 frame, NNSG3dMatAnmResult* result);
u32 NNSi_G3dGetTexSRTAnmRot(const NNSG3dResTexSRTAnm* anm, u32 info, u32 data, u32 frame);
fx32 NNSi_G3dGetTexSRTAnmValue(const NNSG3dResTexSRTAnm* anm, u32 info, u32 data, u32 frame);
void NNSi_G3dChangePltt(const NNSG3dResTex* tex, const NNSG3dResName* name, NNSG3dMatAnmResult* result);
void NNSi_G3dChangeTex(const NNSG3dResTex* tex, const NNSG3dResName* name, NNSG3dMatAnmResult* result);

// ---------------------------------------------------------------- colors

void NNSi_G3dAnmCalcNsBma(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    const NNSG3dResMatCAnm* anm = (const NNSG3dResMatCAnm*)object->resAnm;
    const NNSG3dResDictMatCAnmData* tracks =
        (const NNSG3dResDictMatCAnmData*)NNS_G3dGetResDataByIdx(&anm->dict, (u16)index);
    u32 frame = object->frame >> 12;

    // The bits between two colors stay as they are.
    u32 diffuse = NNSi_G3dGetMatCAnmColor(anm, tracks->diffuse, frame);
    u32 ambient = NNSi_G3dGetMatCAnmColor(anm, tracks->ambient, frame);
    result->prmMatColor0 = (result->prmMatColor0 & 0x8000) | diffuse | ambient << 16;
    u32 emission = NNSi_G3dGetMatCAnmColor(anm, tracks->emission, frame);
    u32 specular = NNSi_G3dGetMatCAnmColor(anm, tracks->specular, frame);
    result->prmMatColor1 = (result->prmMatColor1 & 0x8000) | specular | emission << 16;
    u32 alpha = NNSi_G3dGetMatCAnmAlpha(anm, tracks->polygonAlpha, frame);
    result->prmPolygonAttr = (result->prmPolygonAttr & ~GX_POLYGON_ATTR_ALPHA_MASK) | alpha << 16;
}

void NNSi_G3dAnmObjInitNsBma(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    const NNSG3dResMat* mat = NNS_G3dGetMat(mdl);
    object->funcAnm = (void*)NNSi_G3dFuncAnmMatColor;
    object->numMapData = mdl->info.numMat;
    MI_CpuClear16(object->mapData, object->numMapData * sizeof(u16));
    connectMaterials(object, &((const NNSG3dResMatCAnm*)anm)->dict, mat);
}

u32 NNSi_G3dGetMatCAnmAlpha(const NNSG3dResMatCAnm* anm, u32 track, u32 frame)
{
    if (track & NNS_G3D_ANMTRACK_CONSTANT)
        return CONSTANT_VALUE(track);

    const u8* values = (const u8*)anm + VALUES_OFFSET(track);
    u32 near, far;
    switch (NNSi_G3dFindKeys(near, far, track, NNS_G3D_ANMTRACK_LAST_LEFT_OUT(track), frame)) {
    case NNS_G3D_KEY_HALF:
        return (values[near] + values[far]) >> 1;
    case NNS_G3D_KEY_THREE_QUARTERS:
        return (values[near] * 3 + values[far]) >> 2;
    default:
        return values[near];
    }
}

u32 NNSi_G3dGetMatCAnmColor(const NNSG3dResMatCAnm* anm, u32 track, u32 frame)
{
    if (track & NNS_G3D_ANMTRACK_CONSTANT)
        return CONSTANT_VALUE(track);

    const u16* values = (const u16*)((const u8*)anm + VALUES_OFFSET(track));
    u32 near, far;
    NNSG3dKeyMix mix = NNSi_G3dFindKeys(near, far, track, NNS_G3D_ANMTRACK_LAST_LEFT_OUT(track), frame);
    if (mix == NNS_G3D_KEY_ALONE)
        return values[near];

    // Red and blue at once: green's bits between them take the carry.
    u32 a = values[near];
    u32 b = values[far];
    if (mix == NNS_G3D_KEY_HALF)
        return (((a & RGB_RED_BLUE) + (b & RGB_RED_BLUE)) >> 1 & RGB_RED_BLUE) |
               (((a & RGB_GREEN) + (b & RGB_GREEN)) >> 1 & RGB_GREEN);
    return (((a & RGB_RED_BLUE) * 3 + (b & RGB_RED_BLUE)) >> 2 & RGB_RED_BLUE) |
           (((a & RGB_GREEN) * 3 + (b & RGB_GREEN)) >> 2 & RGB_GREEN);
}

// ---------------------------------------------------------------- textures that move

void NNSi_G3dAnmCalcNsBta(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    NNSi_G3dGetTexSRTAnm((const NNSG3dResTexSRTAnm*)object->resAnm, (u16)index, object->frame >> 12, result);
    result->prmTexImage &= ~GX_TEXGEN_MASK;
    result->prmTexImage |= GX_TEXGEN_TEXCOORD;
    result->flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET;
}

void NNSi_G3dAnmObjInitNsBta(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    const NNSG3dResMat* mat = NNS_G3dGetMat(mdl);
    object->funcAnm = (void*)NNSi_G3dFuncAnmTexSRT;
    object->numMapData = mdl->info.numMat;
    MI_CpuClear16(object->mapData, object->numMapData * sizeof(u16));
    connectMaterials(object, &((const NNSG3dResTexSRTAnm*)anm)->dict, mat);
}

void NNSi_G3dGetTexSRTAnm(const NNSG3dResTexSRTAnm* anm, u32 index, u32 frame, NNSG3dMatAnmResult* result)
{
    const NNSG3dResDictTexSRTAnmData* tracks =
        (const NNSG3dResDictTexSRTAnmData*)NNS_G3dGetResDataByIdx(&anm->dict, index);
    u32 flag = result->flag;

    fx32 transS = NNSi_G3dGetTexSRTAnmValue(anm, tracks->transS.info, tracks->transS.data, frame);
    fx32 transT = NNSi_G3dGetTexSRTAnmValue(anm, tracks->transT.info, tracks->transT.data, frame);
    if (transS == 0 && transT == 0) {
        flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO;
    } else {
        result->transS = transS;
        result->transT = transT;
        flag &= ~NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO;
    }

    u32 rotation = NNSi_G3dGetTexSRTAnmRot(anm, tracks->rot.info, tracks->rot.data, frame);
    if (rotation == NO_ROTATION) {
        flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO;
    } else {
        result->sinR = rotation;
        result->cosR = rotation >> 16;
        flag &= ~NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO;
    }

    fx32 scaleS = NNSi_G3dGetTexSRTAnmValue(anm, tracks->scaleS.info, tracks->scaleS.data, frame);
    fx32 scaleT = NNSi_G3dGetTexSRTAnmValue(anm, tracks->scaleT.info, tracks->scaleT.data, frame);
    if (scaleS == FX32(1) && scaleT == FX32(1)) {
        flag |= NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE;
    } else {
        result->scaleS = scaleS;
        result->scaleT = scaleT;
        flag &= ~NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE;
    }
    result->flag = flag;
}

// The sine in the low half and the cosine above it.
u32 NNSi_G3dGetTexSRTAnmRot(const NNSG3dResTexSRTAnm* anm, u32 info, u32 data, u32 frame)
{
    if (info & NNS_G3D_ANMTRACK_CONSTANT)
        return data;

    const u8* values = (const u8*)anm + data;
    const fx16 (*pairs)[2] = (const fx16 (*)[2])values;
    u32 near, far;
    s32 sine, cosine;
    switch (NNSi_G3dFindKeys(near, far, info, NNS_G3D_TEXSRT_TRACK_LAST_LEFT_OUT(info), frame)) {
    case NNS_G3D_KEY_HALF:
        sine = (pairs[near][0] + pairs[far][0]) >> 1;
        cosine = (pairs[near][1] + pairs[far][1]) >> 1;
        break;
    case NNS_G3D_KEY_THREE_QUARTERS:
        sine = (pairs[near][0] * 3 + pairs[far][0]) >> 2;
        cosine = (pairs[near][1] * 3 + pairs[far][1]) >> 2;
        break;
    default:
        return ((const u32*)values)[near];
    }
    return (u16)sine | cosine << 16;
}

fx32 NNSi_G3dGetTexSRTAnmValue(const NNSG3dResTexSRTAnm* anm, u32 info, u32 data, u32 frame)
{
    if (info & NNS_G3D_ANMTRACK_CONSTANT)
        return data;

    const u8* values = (const u8*)anm + data;
    bool isFx16 = info & NNS_G3D_TEXSRT_TRACK_FX16;
    u32 near, far;
    NNSG3dKeyMix mix = NNSi_G3dFindKeys(near, far, info, NNS_G3D_TEXSRT_TRACK_LAST_LEFT_OUT(info), frame);
    fx32 a = isFx16 ? ((const fx16*)values)[near] : ((const fx32*)values)[near];
    if (mix == NNS_G3D_KEY_ALONE)
        return a;
    fx32 b = isFx16 ? ((const fx16*)values)[far] : ((const fx32*)values)[far];
    return mix == NNS_G3D_KEY_HALF ? (a + b) >> 1 : (a * 3 + b) >> 2;
}

// ---------------------------------------------------------------- textures that change

void NNSi_G3dAnmCalcNsBtp(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    const NNSG3dResTexPatAnm* anm = (const NNSG3dResTexPatAnm*)object->resAnm;
    const NNSG3dResTexPatAnmFV* change = NNSi_G3dGetTexPatAnmFV(anm, (u16)index, (u16)((u32)object->frame >> 12));
    NNSi_G3dChangeTex(object->resTex, NNSi_G3dGetTexPatAnmTexNameByIdx(anm, change->idTex), result);
    if (change->idPltt != NO_PALETTE)
        NNSi_G3dChangePltt(object->resTex, NNSi_G3dGetTexPatAnmPlttNameByIdx(anm, change->idPltt), result);
}

void NNSi_G3dChangePltt(const NNSG3dResTex* tex, const NNSG3dResName* name, NNSG3dMatAnmResult* result)
{
    const NNSG3dResDict* palettes = (const NNSG3dResDict*)((const u8*)tex + tex->plttInfo.ofsDict);
    const NNSG3dResDictPlttData* pltt = (const NNSG3dResDictPlttData*)NNS_G3dGetResDataByName(palettes, name);
    result->prmTexPltt = NNSi_G3dGetPlttBase(tex, pltt);
}

void NNSi_G3dChangeTex(const NNSG3dResTex* tex, const NNSG3dResName* name, NNSG3dMatAnmResult* result)
{
    const NNSG3dResDictTexData* data = (const NNSG3dResDictTexData*)NNS_G3dGetResDataByName(&tex->dict, name);
    u32 address = NNSi_G3dGetTexAddress(tex, data);
    result->prmTexImage &= GX_TEXGEN_MASK | GX_TEXREPEAT_MASK;
    result->prmTexImage |= data->texImageParam + address;

    // From here on this is the material's texture, so nothing has to be made up for by a scale.
    result->origWidth = NNS_G3D_TEX_WIDTH(data->extraParam);
    result->origHeight = NNS_G3D_TEX_HEIGHT(data->extraParam);
    result->magW = NNSi_G3dGetTexMag(NNS_G3D_TEX_WIDTH(data->extraParam), result->origWidth);
    result->magH = NNSi_G3dGetTexMag(NNS_G3D_TEX_HEIGHT(data->extraParam), result->origHeight);
}

void NNSi_G3dAnmObjInitNsBtp(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    const NNSG3dResMat* mat = NNS_G3dGetMat(mdl);
    object->funcAnm = (void*)NNSi_G3dFuncAnmTexPat;
    object->numMapData = mdl->info.numMat;
    object->resAnm = anm;
    MI_CpuClear16(object->mapData, object->numMapData * sizeof(u16));
    connectMaterials(object, &((const NNSG3dResTexPatAnm*)anm)->dict, mat);
}

// ---------------------------------------------------------------- what is seen

void NNSi_G3dAnmCalcNsBva(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    const NNSG3dResVisAnm* anm = (const NNSG3dResVisAnm*)object->resAnm;
    u32 bit = (object->frame >> 12) * anm->numNode + index;
    result->isVisible = NNSi_G3dGetBit(anm->visible, bit);
}

void NNSi_G3dAnmObjInitNsBva(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    object->funcAnm = (void*)NNSi_G3dFuncAnmVis;
    object->numMapData = mdl->info.numNode;
    object->resAnm = anm;
    for (u32 i = 0; i < object->numMapData; i++)
        object->mapData[i] = i | NNS_G3D_ANMOBJ_MAPDATA_EXIST;
}
}
