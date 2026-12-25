#include "Nitro/G3dInternal.hpp"

// Animations of joints: what a track says for a frame, and what the model has when there is no track.

#define FRAME_PART(frame) ((frame) & (FX32(1) - 1))

extern "C" {
// For the place of the 1 in a rotation that leaves one axis alone: the places of its two numbers a and b, and of what makes
// up the rest of the matrix, b and a again or their negatives.
extern const u8 NNSi_G3dPivotPlaces[9][4] = {
    { 4, 5, 7, 8 }, { 3, 5, 6, 8 }, { 3, 4, 6, 7 },
    { 1, 2, 7, 8 }, { 0, 2, 6, 8 }, { 0, 1, 6, 7 },
    { 1, 2, 4, 5 }, { 0, 2, 3, 5 }, { 0, 1, 3, 4 },
};
}

// ---------------------------------------------------------------- where a frame's values are

struct KeyPair {                        // what a frame lies between
    u32 first;
    u32 second;
    s32 step;                           // frames from one to the other
    s32 shift;                          // what divides by that
    fx32 part;                          // how far the frame is from the first
};

// False: it is the last frame, whose value is the first one alone.
static inline bool findKeys(KeyPair& keys, u32 info, fx32 frame, const NNSG3dResJntAnm* anm)
{
    u32 index = frame >> 12;
    keys.step = 1;
    keys.shift = 0;
    keys.part = FRAME_PART(frame);

    if (index == anm->head.numFrame - 1) {
        if (info & NNS_G3D_ANMTRACK_STEP_MASK) {
            if (info & NNS_G3D_ANMTRACK_STEP_2)
                index = (index & 1) + (index >> 1);
            else
                index = (index & 3) + (index >> 2);
        }
        keys.first = index;
        keys.second = 0;
        return anm->annFlag & NNS_G3D_JNTANM_END_TO_START;
    }

    if (info & NNS_G3D_ANMTRACK_STEP_MASK) {
        u32 last = NNS_G3D_ANMTRACK_LAST_LEFT_OUT(info);
        if (info & NNS_G3D_ANMTRACK_STEP_2) {
            if (index >= last) {
                index = last >> 1;
            } else {
                index >>= 1;
                keys.step = 2;
                keys.shift = 1;
                keys.part = frame & (FX32(2) - 1);
            }
        } else {
            if (index >= last) {
                index = (index & 3) + (index >> 2);
            } else {
                index >>= 2;
                keys.step = 4;
                keys.shift = 2;
                keys.part = frame & (FX32(4) - 1);
            }
        }
    }
    keys.first = index;
    keys.second = index + 1;
    return true;
}

// Step times the value.
static inline fx32 between(const KeyPair& keys, fx32 first, fx32 second)
{
    return first * keys.step + (keys.part * (second - first) >> 12);
}

// ---------------------------------------------------------------- the values

static inline fx32 threeQuarters(fx32 near, fx32 far)
{
    return (fx32)(((fx64)near * 3 + far) >> 2);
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

static inline VecFx32* row(MtxFx33* m, s32 index)
{
    return (VecFx32*)m->m[index];
}

// A scale's values come in pairs: it, and 1 divided by it.
template <typename Value>
static inline void scaleBetween(fx32* scale, const Value (*values)[2], u32 info, fx32 frame, const NNSG3dResJntAnm* anm)
{
    KeyPair keys;
    if (!findKeys(keys, info, frame, anm)) {
        scale[0] = values[keys.first][0];
        scale[1] = values[keys.first][1];
        return;
    }
    fx32 first = values[keys.first][0];
    fx32 firstInverse = values[keys.first][1];
    fx32 second = values[keys.second][0];
    fx32 secondInverse = values[keys.second][1];
    scale[0] = between(keys, first, second) >> keys.shift;
    scale[1] = between(keys, firstInverse, secondInverse) >> keys.shift;
}

template <typename Value>
static inline void scaleAt(fx32* scale, const Value (*values)[2], u32 info, fx32 frame)
{
    u32 near, far;
    NNSG3dKeyMix mix = NNSi_G3dFindKeys(near, far, info, NNS_G3D_ANMTRACK_LAST_LEFT_OUT(info), frame >> 12);
    for (s32 i = 0; i < 2; i++) {
        switch (mix) {
        case NNS_G3D_KEY_ALONE:
            scale[i] = values[near][i];
            break;
        case NNS_G3D_KEY_HALF:
            scale[i] = (values[near][i] + values[far][i]) >> 1;
            break;
        case NNS_G3D_KEY_THREE_QUARTERS:
            scale[i] = threeQuarters(values[near][i], values[far][i]);
            break;
        }
    }
}

extern "C" {
void NNSi_G3dGetRotBetweenFrames(MtxFx33* m, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const void* rot3 = (const u8*)anm + anm->ofsRot3;
    const void* rot5 = (const u8*)anm + anm->ofsRot5;
    const u16* indices = (const u16*)((const u8*)anm + track->offset);

    KeyPair keys;
    if (!findKeys(keys, track->info, frame, anm)) {
        if (NNSi_G3dGetRotDataByIdx(m, rot3, rot5, indices[keys.first]))
            addLastRow(m);
        return;
    }

    MtxFx33 first;
    MtxFx33 second;
    BOOL rowMissing = NNSi_G3dGetRotDataByIdx(&first, rot3, rot5, indices[keys.first]);
    rowMissing |= NNSi_G3dGetRotDataByIdx(&second, rot3, rot5, indices[keys.second]);
    for (s32 i = 0; i < 2; i++) {
        for (s32 k = 0; k < 3; k++)
            m->m[i][k] = between(keys, first.m[i][k], second.m[i][k]);
    }
    VEC_Normalize(row(m, 0), row(m, 0));
    VEC_Normalize(row(m, 1), row(m, 1));
    if (rowMissing) {
        addLastRow(m);
        return;
    }
    for (s32 k = 0; k < 3; k++)
        m->m[2][k] = between(keys, first.m[2][k], second.m[2][k]);
    VEC_Normalize(row(m, 2), row(m, 2));
}

void NNSi_G3dGetScaleBetweenFrames(fx32* scale, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const u8* values = (const u8*)anm + track->offset;
    if (track->info & NNS_G3D_ANMTRACK_FX16)
        scaleBetween(scale, (const fx16 (*)[2])values, track->info, frame, anm);
    else
        scaleBetween(scale, (const fx32 (*)[2])values, track->info, frame, anm);
}

void NNSi_G3dGetScaleAtFrame(fx32* scale, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const u8* values = (const u8*)anm + track->offset;
    if (track->info & NNS_G3D_ANMTRACK_FX16)
        scaleAt(scale, (const fx16 (*)[2])values, track->info, frame);
    else
        scaleAt(scale, (const fx32 (*)[2])values, track->info, frame);
}

// The translation along one axis.
void NNSi_G3dGetTransBetweenFrames(fx32* trans, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const u8* values = (const u8*)anm + track->offset;
    KeyPair keys;
    bool mix = findKeys(keys, track->info, frame, anm);

    fx32 first, second = 0;
    if (track->info & NNS_G3D_ANMTRACK_FX16) {
        first = ((const fx16*)values)[keys.first];
        if (mix)
            second = ((const fx16*)values)[keys.second];
    } else {
        first = ((const fx32*)values)[keys.first];
        if (mix)
            second = ((const fx32*)values)[keys.second];
    }
    *trans = mix ? between(keys, first, second) >> keys.shift : first;
}

void NNSi_G3dGetTransAtFrame(fx32* trans, fx32 frame, const NNSG3dResJntAnmTrack* track, const NNSG3dResJntAnm* anm)
{
    const u8* values = (const u8*)anm + track->offset;
    u32 near, far;
    NNSG3dKeyMix mix = NNSi_G3dFindKeys(near, far, track->info, NNS_G3D_ANMTRACK_LAST_LEFT_OUT(track->info), frame >> 12);

    if (track->info & NNS_G3D_ANMTRACK_FX16) {
        const fx16* at = (const fx16*)values;
        switch (mix) {
        case NNS_G3D_KEY_ALONE:
            *trans = at[near];
            break;
        case NNS_G3D_KEY_HALF:
            *trans = (at[near] + at[far]) >> 1;
            break;
        case NNS_G3D_KEY_THREE_QUARTERS:
            *trans = threeQuarters(at[near], at[far]);
            break;
        }
    } else {
        const fx32* at = (const fx32*)values;
        switch (mix) {
        case NNS_G3D_KEY_ALONE:
            *trans = at[near];
            break;
        case NNS_G3D_KEY_HALF:
            *trans = (at[near] >> 1) + (at[far] >> 1);
            break;
        case NNS_G3D_KEY_THREE_QUARTERS:
            *trans = threeQuarters(at[near], at[far]);
            break;
        }
    }
}
}

// ---------------------------------------------------------------- from the model

// The node of the command that is drawn.
static inline const NNSG3dResNodeData* currentNode()
{
    return NNS_G3dGetNodeDataByIdx(NNS_G3dRS->pResNodeInfo, NNS_G3dRS->c[1]);
}

extern "C" {
void NNSi_G3dGetRotOfModel(NNSG3dJntAnmResult* result)
{
    const NNSG3dResNodeData* node = currentNode();
    const fx16* values = (const fx16*)(node + 1);
    if (!(node->flag & NNS_G3D_RESNODE_TRANS_ZERO))
        values += sizeof(VecFx32) / sizeof(fx16);
    if (node->flag & NNS_G3D_RESNODE_ROT_ZERO) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
        return;
    }

    if (node->flag & NNS_G3D_RESNODE_PIVOT) {
        u32 place = NNS_G3D_RESNODE_PIVOT_PLACE(node->flag);
        const u8* others = NNSi_G3dPivotPlaces[place];
        fx32* m = result->rot.m[0];
        fx32 a = values[0];
        fx32 b = values[1];
        MI_Zero36B(&result->rot);
        m[place] = node->flag & NNS_G3D_RESNODE_PIVOT_MINUS ? -FX32(1) : FX32(1);
        m[others[0]] = a;
        m[others[1]] = b;
        m[others[2]] = node->flag & NNS_G3D_RESNODE_PIVOT_C_MINUS ? -b : b;
        m[others[3]] = node->flag & NNS_G3D_RESNODE_PIVOT_D_MINUS ? -a : a;
        return;
    }

    result->rot.m[0][0] = node->_00;
    result->rot.m[0][1] = values[0];
    result->rot.m[0][2] = values[1];
    result->rot.m[1][0] = values[2];
    result->rot.m[1][1] = values[3];
    result->rot.m[1][2] = values[4];
    result->rot.m[2][0] = values[5];
    result->rot.m[2][1] = values[6];
    result->rot.m[2][2] = values[7];
}

void NNSi_G3dGetScaleOfModel(NNSG3dJntAnmResult* result)
{
    NNSG3dRS* state = NNS_G3dRS;
    const NNSG3dResNodeData* node = currentNode();
    const fx32* values = (const fx32*)(node + 1);
    if (!(node->flag & NNS_G3D_RESNODE_TRANS_ZERO))
        values += 3;
    if (!(node->flag & NNS_G3D_RESNODE_ROT_ZERO))
        values += node->flag & NNS_G3D_RESNODE_PIVOT ? 1 : 4;       // two fx16, or eight
    state->funcJntScale(result, values, state->c, node->flag);
}

void NNSi_G3dGetTransOfModel(NNSG3dJntAnmResult* result)
{
    const NNSG3dResNodeData* node = currentNode();
    if (node->flag & NNS_G3D_RESNODE_TRANS_ZERO) {
        result->flag |= NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO;
        return;
    }
    result->trans = *(const VecFx32*)(node + 1);
}

// The nodes are found by number, so the file must have been made for this model.
void NNSi_G3dAnmObjInitNsBca(NNSG3dAnmObj* object, NNSG3dResAnm* anm, const NNSG3dResMdl* mdl)
{
    NNSG3dResJntAnm* file = (NNSG3dResJntAnm*)anm;
    object->resAnm = file;
    object->funcAnm = (void*)NNSi_G3dFuncAnmJnt;
    object->numMapData = mdl->info.numNode;
    MI_CpuClear16(object->mapData, object->numMapData * sizeof(u16));
    if (file->numNode > mdl->info.numNode)
        file->numNode = mdl->info.numNode;
    for (u32 i = 0; i < file->numNode; i++) {
        u32 tag = *(const u32*)((const u8*)file + file->ofsTag[i]);
        object->mapData[i] = tag >> 24 | NNS_G3D_ANMOBJ_MAPDATA_EXIST;
    }
}
}
