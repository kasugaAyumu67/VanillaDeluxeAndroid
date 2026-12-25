#include "Nitro/G3dInternal.hpp"

// Animations of joints: the state of one joint, and how several animations of it go together.

// What stands in front of a joint's tracks, NNSG3dResJntAnm::ofsTag. Each part has a bit for nothing there and one for what
// the model has; then come the tracks that are only one value.
#define TAG_NOTHING 1
#define TAG_TRANS_ZERO 2
#define TAG_TRANS_OF_MODEL 4
#define TAG_TRANS_CONSTANT(axis) (8 << (axis))
#define TAG_ROT_ZERO 0x40
#define TAG_ROT_OF_MODEL 0x80
#define TAG_ROT_CONSTANT 0x100
#define TAG_SCALE_ONE 0x200
#define TAG_SCALE_OF_MODEL 0x400
#define TAG_SCALE_CONSTANT(axis) (0x800 << (axis))

// The index of a rotation says where it is.
#define ROT_INDEX_MASK 0x7FFF
#define ROT_3 0x8000

// The first of the three numbers of a rotation that leaves one axis alone.
#define ROT3_PLACE_MASK 0xF
#define ROT3_MINUS 0x10
#define ROT3_C_MINUS 0x20
#define ROT3_D_MINUS 0x40

static inline VecFx32* row(MtxFx33* m, s32 index)
{
    return (VecFx32*)m->m[index];
}

// The last row of a rotation from the others.
static inline void addLastRow(MtxFx33* m)
{
    fx32 xx = m->m[0][0], xy = m->m[0][1], xz = m->m[0][2];
    fx32 yx = m->m[1][0], yy = m->m[1][1], yz = m->m[1][2];
    m->m[2][0] = (xy * yz - xz * yy) >> 12;
    m->m[2][1] = (xz * yx - xx * yz) >> 12;
    m->m[2][2] = (xx * yy - xy * yx) >> 12;
}

static inline bool isActive(const NNSG3dAnmObj* object, u32 index)
{
    return (object->mapData[index] & (NNS_G3D_ANMOBJ_MAPDATA_EXIST | NNS_G3D_ANMOBJ_MAPDATA_DISABLED))
           == NNS_G3D_ANMOBJ_MAPDATA_EXIST;
}

static inline void calcOne(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    ((NNSG3dFuncAnmJnt)object->funcAnm)(result, object, object->mapData[index] & NNS_G3D_ANMOBJ_MAPDATA_INDEX);
}

// The weighted sum of all. Of the rotation only two axes are added up, and made right angles again.
BOOL NNSi_G3dAnmBlendJnt(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    if (object->next == NULL) {
        if (!isActive(object, index))
            return false;
        calcOne(result, object, index);
        return true;
    }

    fx32 sum = 0;
    s32 count = 0;
    const NNSG3dAnmObj* last = NULL;
    for (const NNSG3dAnmObj* one = object; one != NULL; one = one->next) {
        if (isActive(one, index)) {
            sum += one->ratio;
            count++;
            last = one;
        }
    }
    if (sum == 0)
        return false;
    if (count == 1) {
        calcOne(result, last, index);
        return true;
    }

    MIi_CpuClearFast(0, result, sizeof(*result));
    result->flag = 0xFFFFFFFF;
    for (; object != NULL; object = object->next) {
        if (!isActive(object, index) || object->ratio <= 0)
            continue;
        NNSG3dJntAnmResult one;
        calcOne(&one, object, index);
        fx32 ratio = sum == FX32(1) ? object->ratio : FX_Div(object->ratio, sum);
        NNSi_G3dAddWeightedScale(&result->scale, &one.scale, ratio, one.flag & NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE);
        NNSi_G3dAddWeightedScale(&result->scaleEx0, &one.scaleEx0, ratio, one.flag & NNS_G3D_JNTANM_RESULTFLAG_SCALEEX0_ONE);
        NNSi_G3dAddWeightedScale(&result->scaleEx1, &one.scaleEx1, ratio, one.flag & NNS_G3D_JNTANM_RESULTFLAG_SCALEEX1_ONE);
        if (!(one.flag & NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO)) {
            result->trans.x += FX_MulDown(ratio, one.trans.x);
            result->trans.y += FX_MulDown(ratio, one.trans.y);
            result->trans.z += FX_MulDown(ratio, one.trans.z);
        }
        if (one.flag & NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO) {
            result->rot.m[0][0] += ratio;
            result->rot.m[1][1] += ratio;
        } else {
            for (s32 i = 0; i < 2; i++) {
                for (s32 k = 0; k < 3; k++)
                    result->rot.m[i][k] += ratio * one.rot.m[i][k] >> 12;
            }
        }
        result->flag &= one.flag;
    }
    VEC_CrossProduct(row(&result->rot, 0), row(&result->rot, 1), row(&result->rot, 2));
    VEC_Normalize(row(&result->rot, 0), row(&result->rot, 0));
    VEC_Normalize(row(&result->rot, 2), row(&result->rot, 2));
    VEC_CrossProduct(row(&result->rot, 2), row(&result->rot, 0), row(&result->rot, 1));
    return true;
}

void NNSi_G3dAnmCalcNsBca(NNSG3dJntAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    const NNSG3dResJntAnm* anm = (const NNSG3dResJntAnm*)object->resAnm;
    fx32 frame = object->frame;
    fx32 end = anm->head.numFrame << 12;
    if (frame >= end)
        frame = end - 1;
    else if (frame < 0)
        frame = 0;
    NNSi_G3dCalcJoint(anm, index, frame, result);
}

void NNSi_G3dCalcJoint(const NNSG3dResJntAnm* anm, u32 node, fx32 frame, NNSG3dJntAnmResult* result)
{
    fx32 scale[6];                      // and its inverse
    const u32* at = (const u32*)((const u8*)anm + anm->ofsTag[node]);
    u32 tag = *at++;

    if (tag & TAG_NOTHING) {
        result->flag = NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE | NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO
                       | NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO;
    } else {
        bool isBetween = frame & (FX32(1) - 1) && anm->annFlag & NNS_G3D_JNTANM_INTERPOLATE;
        result->flag = 0;

        if (!(tag & (TAG_TRANS_ZERO | TAG_TRANS_OF_MODEL))) {
            fx32* trans = &result->trans.x;
            for (s32 axis = 0; axis < 3; axis++) {
                if (tag & TAG_TRANS_CONSTANT(axis)) {
                    trans[axis] = *at++;
                    continue;
                }
                const NNSG3dResJntAnmTrack* track = (const NNSG3dResJntAnmTrack*)at;
                if (isBetween)
                    NNSi_G3dGetTransBetweenFrames(&trans[axis], frame, track, anm);
                else
                    NNSi_G3dGetTransAtFrame(&trans[axis], frame, track, anm);
                at += 2;
            }
        } else if (tag & TAG_TRANS_ZERO) {
            result->flag |= NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO;
        } else {
            NNSi_G3dGetTransOfModel(result);
        }

        if (!(tag & (TAG_ROT_ZERO | TAG_ROT_OF_MODEL))) {
            if (tag & TAG_ROT_CONSTANT) {
                if (NNSi_G3dGetRotDataByIdx(&result->rot, (const u8*)anm + anm->ofsRot3, (const u8*)anm + anm->ofsRot5, *at))
                    addLastRow(&result->rot);
                at++;
            } else {
                const NNSG3dResJntAnmTrack* track = (const NNSG3dResJntAnmTrack*)at;
                if (isBetween)
                    NNSi_G3dGetRotBetweenFrames(&result->rot, frame, track, anm);
                else
                    NNSi_G3dGetRotAtFrame(&result->rot, frame, track, anm);
                at += 2;
            }
        } else if (tag & TAG_ROT_ZERO) {
            result->flag |= NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
        } else {
            NNSi_G3dGetRotOfModel(result);
        }

        if (!(tag & (TAG_SCALE_ONE | TAG_SCALE_OF_MODEL))) {
            for (s32 axis = 0; axis < 3; axis++, at += 2) {
                fx32 pair[2];
                if (tag & TAG_SCALE_CONSTANT(axis)) {
                    pair[0] = at[0];
                    pair[1] = at[1];
                } else if (isBetween) {
                    NNSi_G3dGetScaleBetweenFrames(pair, frame, (const NNSG3dResJntAnmTrack*)at, anm);
                } else {
                    NNSi_G3dGetScaleAtFrame(pair, frame, (const NNSG3dResJntAnmTrack*)at, anm);
                }
                scale[axis] = pair[0];
                scale[axis + 3] = pair[1];
            }
        } else if (tag & TAG_SCALE_ONE) {
            result->flag |= NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE;
        } else {
            NNSi_G3dGetScaleOfModel(result);
            return;
        }
    }
    u32 flag = result->flag & NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE ? NNS_G3D_RESNODE_SCALE_ONE : 0;
    NNS_G3dRS->funcJntScale(result, scale, NNS_G3dRS->c, flag);
}

// The upper 13 bits are the number, the others go to the end of rest.
static inline fx32 takeNumber(s32 value, u32& rest)
{
    rest = rest << 3 | (value & 7);
    return value >> 3;
}

// Three numbers are enough for a rotation around one of the axes. For others there are five of the first two rows, in 13
// bits each; the sixth is in the bits left over.
BOOL NNSi_G3dGetRotDataByIdx(MtxFx33* m, const void* rot3, const void* rot5, u32 index)
{
    if (index & ROT_3) {
        const fx16* values = (const fx16*)rot3 + (index & ROT_INDEX_MASK) * 3;
        fx32* at = m->m[0];
        for (s32 i = 0; i < 9; i++)
            at[i] = 0;
        u32 place = values[0] & ROT3_PLACE_MASK;
        const u8* others = NNSi_G3dPivotPlaces[place];
        fx32 a = values[1];
        fx32 b = values[2];
        at[place] = values[0] & ROT3_MINUS ? -FX32(1) : FX32(1);
        at[others[0]] = a;
        at[others[1]] = b;
        at[others[2]] = values[0] & ROT3_C_MINUS ? -b : b;
        at[others[3]] = values[0] & ROT3_D_MINUS ? -a : a;
        return false;
    }

    const s16* values = (const s16*)rot5 + (index & ROT_INDEX_MASK) * 5;
    u32 sixth = 0;
    m->m[1][1] = takeNumber(values[4], sixth);
    m->m[0][0] = takeNumber(values[0], sixth);
    m->m[0][1] = takeNumber(values[1], sixth);
    m->m[0][2] = takeNumber(values[2], sixth);
    m->m[1][0] = takeNumber(values[3], sixth);
    m->m[1][2] = (s32)(sixth << 19) >> 19;
    return true;
}

void NNSi_G3dGetRotAtFrame(MtxFx33* m, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const void* rot3 = (const u8*)anm + anm->ofsRot3;
    const void* rot5 = (const u8*)anm + anm->ofsRot5;
    const u16* indices = (const u16*)((const u8*)anm + track->offset);
    u32 near, far;
    NNSG3dKeyMix mix = NNSi_G3dFindKeys(near, far, track->info, NNS_G3D_ANMTRACK_LAST_LEFT_OUT(track->info), frame >> 12);

    BOOL rowMissing = NNSi_G3dGetRotDataByIdx(m, rot3, rot5, indices[near]);
    if (mix == NNS_G3D_KEY_ALONE) {
        if (rowMissing)
            addLastRow(m);
        return;
    }

    MtxFx33 other;
    rowMissing |= NNSi_G3dGetRotDataByIdx(&other, rot3, rot5, indices[far]);
    s32 parts = mix == NNS_G3D_KEY_THREE_QUARTERS ? 3 : 1;
    for (s32 i = 0; i < 2; i++) {
        for (s32 k = 0; k < 3; k++)
            m->m[i][k] = m->m[i][k] * parts + other.m[i][k];
    }
    VEC_Normalize(row(m, 0), row(m, 0));
    VEC_Normalize(row(m, 1), row(m, 1));
    if (rowMissing) {
        addLastRow(m);
        return;
    }
    for (s32 k = 0; k < 3; k++)
        m->m[2][k] = m->m[2][k] * parts + other.m[2][k];
    VEC_Normalize(row(m, 2), row(m, 2));
}
