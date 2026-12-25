#include "Graphics/Model.hpp"
#include "Graphics/Texture.hpp"

inline s32 getMatrixSlot(NNSG3dResNodeInfo* nodeInfo, u32 node)
{
    return (NNS_G3dGetNodeDataByIdx(nodeInfo, node)->flag & 0xF800) >> 11;
}

inline void restoreMatrix(u32 slot)
{
    NNS_G3dGeBufferOP_N(G3OP_MTX_RESTORE, &slot, 1);
}

bool Model::restoreNodeMatrix(u32 node)
{
    s32 slot = getMatrixSlot(NNS_G3dGetNodeInfo(data), node);
    if (slot == NNS_G3D_RESNODE_NO_STACK)
        return false;
    restoreMatrix(slot);
    return true;
}

bool Model::getNodePosition(u32 node, Vec3& position)
{
    MtxFx43 matrix;
    if (!getNodeMatrixInternal(NNS_G3dGetNodeInfo(data), node, &matrix))
        return false;
    position.x = matrix.m[3][0];
    position.y = matrix.m[3][1];
    position.z = matrix.m[3][2];
    return true;
}

bool Model::getNodeMatrix(u32 node, MtxFx43* matrix)
{
    return getNodeMatrixInternal(NNS_G3dGetNodeInfo(data), node, matrix);
}

bool Model::getNodeMatrixInternal(NNSG3dResNodeInfo* nodeInfo, u32 node, MtxFx43* matrix)
{
    s32 slot = getMatrixSlot(nodeInfo, node);
    if (slot == NNS_G3D_RESNODE_NO_STACK)
        return false;
    restoreMatrix(slot);
    NNS_G3dGetCurrentMtx(matrix, NULL);
    MTX_Concat43(matrix, NNS_G3dGlbGetInvV(), matrix);
    return true;
}

s32 Model::getNodeIndex(const NNSG3dResName* name)
{
    return NNS_G3dGetResDictIdxByName(&getNodeInfo()->dict, name);
}

NNSG3dResNodeInfo* Model::getNodeInfo()
{
    return NNS_G3dGetNodeInfo(data);
}

s32 Model::getMaterialIndex(const NNSG3dResName* name)
{
    return NNS_G3dGetResDictIdxByName(&getMaterialCollection()->dict, name);
}

NNSG3dResMat* Model::getMaterialCollection()
{
    return NNS_G3dGetMat(data);
}

NNSG3dResMatData* Model::getMaterialData(u32 index)
{
    return NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(data), index);
}

void Model::setCommandCallback(NNSG3dSbcCallBackFunc function, u8* address, u8 command, NNSG3dSbcCallBackTiming timing)
{
    NNS_G3dRenderObjSetCallBack(&renderObj, function, address, command, timing);
}

void Model::render()
{
    renderModel();
}

inline void setBase(const MtxFx43& transform, const VecFx32* scale)
{
    NNS_G3dGlbSetBaseRot((const MtxFx33*)&transform);
    NNS_G3dGlbSetBaseTrans((const VecFx32*)transform.m[3]);
    if (scale != NULL)
        NNS_G3dGlbSetBaseScale(scale);
}

void Model::render(const MtxFx43& transform, const VecFx32* scale)
{
    setBase(transform, scale);
    flush();
    renderModel();
}

void Model::render(const VecFx32* scale)
{
    setBase(matrix, scale);
    flush();
    renderModel();
}

void Model::flush() const
{
    NNS_G3dGlbFlushP();
}

void Model::renderModel()
{
    NNS_G3dDraw(&renderObj);
}

void Model::null()
{
}

bool Model::create(void* file, u32 modelID, u32 polygonID)
{
    data = loadModel(file, modelID, &texture);
    if (data == NULL)
        return false;
    NNS_G3dRenderObjInit(&renderObj, data);
    renderObj.ptrUser = NULL;
    NNS_G3dMdlSetMdlPolygonIDAll(data, polygonID);
    NNSi_G3dModifyMatFlag(data, false, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(data, false, NNS_G3D_MATFLAG_EMISSION);
    return true;
}

Model::~Model()
{
}

Model::Model()
{
    data = NULL;
    texture = NULL;
}

// Texture memory is addressed in 8 bytes, palettes in 16; those of 4 colors in 8.
bool G3D::getPaletteParams(NNSG3dResTex* texture, u32 paletteID, u32& params)
{
    NNSG3dResDict* dict = (NNSG3dResDict*)((u8*)texture + texture->plttInfo.ofsDict);
    NNSG3dResDictPlttData* palette = (NNSG3dResDictPlttData*)NNS_G3dGetResDataByIdx(dict, paletteID);
    if (palette == NULL)
        return false;
    u32 base = palette->offset;
    u32 vram = texture->plttInfo.vramKey & 0xFFFF;
    if (!(palette->flag & 1)) {
        base >>= 1;
        vram >>= 1;
    }
    params = base + vram;
    return true;
}

bool G3D::getTextureParams(NNSG3dResTex* texture, u32 textureID, u32& params)
{
    NNSG3dResDictTexData* data = (NNSG3dResDictTexData*)NNS_G3dGetResDataByIdx(&texture->dict, textureID);
    if (data == NULL)
        return false;
    u32 vram;
    if ((data->texImageParam & 0x1C000000) != 0x14000000)
        vram = texture->texInfo.vramKey & 0xFFFF;
    else                                                    // compressed
        vram = texture->tex4x4Info.vramKey & 0xFFFF;
    params = vram + data->texImageParam;
    return true;
}

void G3D::initialize()
{
    NNS_G3dInit();
}

void G3D::shutdown()
{
}

NNSG3dResMdl* ModelBase::loadModel(void* file, u32 modelID, NNSG3dResTex** texture)
{
    if (file == NULL)
        return NULL;
    NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), modelID);
    *texture = NNS_G3dGetTex(file);
    return model;
}

ModelBase::~ModelBase()
{
}

ModelBase::ModelBase()
{
}
