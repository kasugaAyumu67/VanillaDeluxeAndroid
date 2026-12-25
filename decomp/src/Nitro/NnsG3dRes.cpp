#include "Nitro/G3dInternal.hpp"

// Finds things in the files of models, textures and animations.

#define NAMES_TO_LOOK_THROUGH 16        // with more there is a tree
#define NOT_FOUND (-1)

// Where the parts of a file are.
static inline const u32* blockOffsets(const void* file)
{
    return (const u32*)((const u8*)file + ((const NNSBinaryFile*)file)->headerSize);
}

static inline bool sameName(const NNSG3dResName* a, const NNSG3dResName* b)
{
    return a->words[0] == b->words[0] && a->words[1] == b->words[1] && a->words[2] == b->words[2] &&
           a->words[3] == b->words[3];
}

// Goes down the tree of a list, by the bits of the name, to the only entry that can have it.
static inline s32 findInTree(const NNSG3dResDict* dict, const NNSG3dResName* name)
{
    const NNSG3dResDictTreeNode* tree = dict->tree();
    if (tree->next[0] == 0)
        return NOT_FOUND;

    const NNSG3dResDictTreeNode* previous = tree;
    const NNSG3dResDictTreeNode* node = &tree[tree->next[0]];
    while (previous->refBit > node->refBit) {
        previous = node;
        node = &tree[node->next[name->words[node->refBit >> 5] >> (node->refBit & 31) & 1]];
    }
    return sameName(NNS_G3dGetResNameByIdx(dict, node->idxEntry), name) ? node->idxEntry : NOT_FOUND;
}

static inline s32 findName(const NNSG3dResDict* dict, const NNSG3dResName* name)
{
    if (dict->numEntry >= NAMES_TO_LOOK_THROUGH)
        return findInTree(dict, name);

    NNSG3dResName wanted = *name;
    for (u32 i = 0; i < dict->numEntry; i++) {
        if (sameName(NNS_G3dGetResNameByIdx(dict, i), &wanted))
            return i;
    }
    return NOT_FOUND;
}

extern "C" {
// A model's file has the textures behind the models, if it has any.
NNSG3dResTex* NNS_G3dGetTex(const void* file)
{
    const NNSBinaryFile* head = (const NNSBinaryFile*)file;
    const u32* offsets = blockOffsets(file);
    if (head->blockCount != 1)
        return (NNSG3dResTex*)((u8*)file + offsets[1]);
    if (head->signature != NNS_FILE_SIGNATURE('B', 'T', 'X', '0'))
        return NULL;
    return (NNSG3dResTex*)((u8*)file + offsets[0]);
}

NNSG3dResMdlSet* NNS_G3dGetMdlSet(const void* file)
{
    return (NNSG3dResMdlSet*)((u8*)file + blockOffsets(file)[0]);
}

s32 NNS_G3dGetResDictIdxByName(const NNSG3dResDict* dict, const NNSG3dResName* name)
{
    return findName(dict, name);
}

void* NNS_G3dGetResDataByName(const NNSG3dResDict* dict, const NNSG3dResName* name)
{
    s32 index = findName(dict, name);
    return index != NOT_FOUND ? NNS_G3dGetResDataByIdx(dict, index) : NULL;
}

const NNSG3dResDictTexPatAnmData* NNSi_G3dGetTexPatAnmDataByIdx(const NNSG3dResTexPatAnm* anm, u32 index)
{
    return (const NNSG3dResDictTexPatAnmData*)NNS_G3dGetResDataByIdx(&anm->dict, index);
}

// The last change that isn't after a frame.
const NNSG3dResTexPatAnmFV* NNSi_G3dGetTexPatAnmFV(const NNSG3dResTexPatAnm* anm, u32 index, u32 frame)
{
    const NNSG3dResDictTexPatAnmData* data = NNSi_G3dGetTexPatAnmDataByIdx(anm, index);
    const NNSG3dResTexPatAnmFV* changes = (const NNSG3dResTexPatAnmFV*)((const u8*)anm + data->offset);
    u32 at = data->ratioDataFrame * frame >> 12;

    while (at > 0 && changes[at].idxFrame >= frame)
        at--;
    while (at + 1 < data->numFV && changes[at + 1].idxFrame <= frame)
        at++;
    return &changes[at];
}

const NNSG3dResName* NNSi_G3dGetTexPatAnmPlttNameByIdx(const NNSG3dResTexPatAnm* anm, u32 index)
{
    return (const NNSG3dResName*)((const u8*)anm + anm->ofsPlttName) + index;
}

const NNSG3dResName* NNSi_G3dGetTexPatAnmTexNameByIdx(const NNSG3dResTexPatAnm* anm, u32 index)
{
    return (const NNSG3dResName*)((const u8*)anm + anm->ofsTexName) + index;
}

NNSG3dResAnm* NNS_G3dGetAnmByIdx(const void* file, u32 index)
{
    NNSG3dResAnmSet* set = (NNSG3dResAnmSet*)((u8*)file + blockOffsets(file)[0]);
    NNSG3dResDictOffset* entry = (NNSG3dResDictOffset*)NNS_G3dGetResDataByIdx(&set->dict, index);
    return entry != NULL ? (NNSG3dResAnm*)((u8*)set + entry->offset) : NULL;
}
}
