// ov130
#include "Minigame/Model.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"

namespace Minigame {

#define POLYGON_ID_SHIFT 24
#define POLYGON_ID_MASK (0x3F << POLYGON_ID_SHIFT)
#define POLYGON_ALPHA_SHIFT 16
#define POLYGON_ALPHA_MASK (0x1F << POLYGON_ALPHA_SHIFT)
#define POLYGON_MODE_AND_SIDES_MASK 0xF0
#define SHADOW_ON_BACK (GX_POLYGONMODE_SHADOW << 4 | GX_CULL_FRONT << 6)
#define SHADOW_ON_FRONT (GX_POLYGONMODE_SHADOW << 4 | GX_CULL_BACK << 6)
#define SHADOW_POLYGON_ID 1
#define SHADOW_HEIGHT FX32(2)           // it floats a little

// The shape is a body that goes through the ground: its back sides with polygon ID 0 mark what is covered, its front sides
// draw the rest.
void ShapeModel::renderShadow(const MtxFx43* matrix, fx32 scaleX, fx32 scaleY, fx32 scaleZ, u8 alpha)
{
    VecFx32 scale;
    scale.x = scaleX;
    scale.y = scaleY;
    scale.z = scaleZ;
    NNSG3dResMat* materials = NNS_G3dGetMat(data);
    NNSG3dResMatData* material = NNS_G3dGetMatDataByIdx(materials, 0);
    material->polyAttr &= ~(POLYGON_ID_MASK | POLYGON_ALPHA_MASK | POLYGON_MODE_AND_SIDES_MASK);
    material->polyAttr |= alpha << POLYGON_ALPHA_SHIFT | SHADOW_ON_BACK;
    Game::modelMatrix = *matrix;
    Game::modelMatrix.m[3][1] += SHADOW_HEIGHT;
    render(&Game::modelMatrix, true, &scale, 0, 0);

    material = NNS_G3dGetMatDataByIdx(materials, 0);
    material->polyAttr &= ~(POLYGON_ID_MASK | POLYGON_MODE_AND_SIDES_MASK);
    material->polyAttr |= SHADOW_POLYGON_ID << POLYGON_ID_SHIFT | SHADOW_ON_FRONT;
    render(&Game::modelMatrix, true, &scale, 0, 0);
}

void ShapeModel::render(const MtxFx43* matrix, BOOL sendMaterial, const VecFx32* scale, u32 materialID, u32 shapeID)
{
    NNS_G3dGeBufferOP_N(G3OP_MTX_LOAD_4x3, (const u32*)&NNS_G3dGlb.cameraMtx, 12);
    NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_4x3, (const u32*)matrix, 12);
    if (scale != NULL)
        NNS_G3dGeBufferOP_N(G3OP_MTX_SCALE, (const u32*)scale, 3);
    NNS_G3dDraw1Mat1Shp(data, materialID, shapeID, sendMaterial);
}

void ShapeModel::create(void* file, u32 modelID, void* textureFile)
{
    data = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), modelID);
    if (textureFile != NULL)
        texture = NNS_G3dGetTex(textureFile);
}

ShapeModel::~ShapeModel()
{
}

ShapeModel::ShapeModel()
{
}

void BlendModelAnm::pushAnimation(void* animFile, u32 animID, s32 steps, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, animID);
    if (currentAnimation == anm) {
        frameController.setAnimationType(type);
        frameController.speed = speed;
        return;
    }
    if (lastAnimID == animID && blendRatio != FX32(1))
        blendRatio = blendAnims[last].animation->ratio;     // back again: from where it is
    else
        blendRatio = 0;
    lastAnimation = currentAnimation;
    currentAnimation = anm;
    lastAnimID = currentAnimID;
    currentAnimID = animID;
    last = current;
    current = (current + 1) & 1;
    detachAnimation(&blendAnims[current]);
    NNS_G3dAnmObjInit(blendAnims[current].animation, anm, data, NULL);
    attachAnimation(&blendAnims[current]);
    frameController.init(currentAnimation->numFrame, type, speed, startFrame);
    if (steps <= 0) {
        blendRatio = FX32(1);
        detachAnimation(&blendAnims[last]);
        return;
    }
    blendStep = FX_Div(FX32(1), (steps + 1) << 12);
    blendAnims[current].animation->ratio = blendRatio;
    blendAnims[last].animation->ratio = FX32(1) - blendRatio;
}

void BlendModelAnm::update()
{
    frameController.update();
    if (blendRatio >= FX32(1))
        return;
    blendRatio += blendStep;
    if (blendRatio >= FX32(1)) {
        blendRatio = FX32(1);
        detachAnimation(&blendAnims[last]);
    }
}

inline void BlendModelAnm::applyBlend()
{
    blendAnims[current].animation->frame = frameController.currentFrame;
    blendAnims[current].animation->ratio = blendRatio;
    blendAnims[last].animation->ratio = FX32(1) - blendRatio;
}

void BlendModelAnm::renderScaled(const VecFx32* scale)
{
    applyBlend();
    Model::renderScaled(scale);
}

void BlendModelAnm::render()
{
    applyBlend();
    Model::render();
}

void BlendModelAnm::render(const VecFx32* scale)
{
    applyBlend();
    Model::render(scale);
}

void BlendModelAnm::detachAnimation(BlendAnimation* anim)
{
    if (!anim->attached)
        return;
    NNS_G3dRenderObjRemoveAnmObj(&renderObj, anim->animation);
    anim->attached = false;
}

void BlendModelAnm::attachAnimation(BlendAnimation* anim)
{
    NNS_G3dRenderObjAddAnmObj(&renderObj, anim->animation);
    anim->attached = true;
}

bool BlendModelAnm::create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID)
{
    if (!Model::create(modelFile, modelID, polygonID))
        return false;
    this->animFile = animFile;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(this->animFile, animID);
    if (anm == NULL)
        return false;
    u32 size = NNS_G3dAnmObjCalcSizeRequired(anm, data);
    for (s32 i = 0; i < 2; i++) {
        blendAnims[i].animation = (NNSG3dAnmObj*)new u8[size];
        if (blendAnims[i].animation == NULL)
            return false;
        NNS_G3dAnmObjInit(blendAnims[i].animation, anm, data, NULL);
    }
    currentAnimation = anm;
    currentAnimID = animID;
    frameController.init(anm->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    attachAnimation(&blendAnims[current]);
    return true;
}

BlendModelAnm::~BlendModelAnm()
{
    for (s32 i = 0; i < 2; i++) {
        if (blendAnims[i].animation != NULL) {
            delete[] (u8*)blendAnims[i].animation;
            blendAnims[i].animation = NULL;
        }
    }
}

BlendModelAnm::BlendModelAnm()
{
    for (s32 i = 0; i < 2; i++) {
        blendAnims[i].animation = NULL;
        blendAnims[i].attached = false;
    }
    lastAnimation = NULL;
    currentAnimID = 0;
    lastAnimID = 0;
    current = 0;
    last = 0;
    frameController.currentFrame = 0;
    frameController.speed = FX32(1);
    blendRatio = FX32(1);
}

void ModelAnm::init(void* animFile, u32 animID, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, animID);
    if (resAnimation == anm) {
        frameController.setAnimationType(type);
        frameController.speed = speed;
        return;
    }
    resAnimation = anm;
    this->animFile = animFile;
    this->animID = animID;
    NNS_G3dRenderObjRemoveAnmObj(&renderObj, animation);
    NNS_G3dAnmObjInit(animation, anm, data, NULL);
    frameController.init(anm->numFrame, type, speed, startFrame);
    NNS_G3dRenderObjAddAnmObj(&renderObj, animation);
}

void ModelAnm::renderScaled(const VecFx32* scale)
{
    animation->frame = frameController.currentFrame;
    Model::renderScaled(scale);
}

void ModelAnm::render()
{
    animation->frame = frameController.currentFrame;
    Model::render();
}

void ModelAnm::render(const VecFx32* scale)
{
    animation->frame = frameController.currentFrame;
    Model::render(scale);
}

bool ModelAnm::create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID)
{
    if (!Model::create(modelFile, modelID, polygonID))
        return false;
    this->animFile = animFile;
    if (this->animFile == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(this->animFile, animID);
    if (anm == NULL)
        return false;
    u32 size = NNS_G3dAnmObjCalcSizeRequired(anm, data);
    resAnimation = anm;
    animation = (NNSG3dAnmObj*)new u8[size];
    if (animation == NULL)
        return false;
    this->animID = animID;
    NNS_G3dAnmObjInit(animation, resAnimation, data, NULL);
    frameController.init(resAnimation->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    NNS_G3dRenderObjAddAnmObj(&renderObj, animation);
    return true;
}

ModelAnm::~ModelAnm()
{
    if (animation != NULL) {
        delete[] (u8*)animation;
        animation = NULL;
    }
}

ModelAnm::ModelAnm()
{
    resAnimation = NULL;
    animation = NULL;
    animID = 0;
    frameController.currentFrame = 0;
    frameController.speed = FX32(1);
}

NNSG3dResMatData* Model::getMaterialData(u32 index)
{
    return NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(data), index);
}

void Model::setInitFunction(NNSG3dSbcCallBackFunc function)
{
    NNS_G3dRenderObjSetInitFunc(&renderObj, function);
}

void Model::setCommandCallback(NNSG3dSbcCallBackFunc function, u8* address, u8 command, NNSG3dSbcCallBackTiming timing)
{
    NNS_G3dRenderObjSetCallBack(&renderObj, function, address, command, timing);
}

void Model::renderScaled(const VecFx32* scale)
{
    static const VecFx32 unitScale = { FX32(1), FX32(1), FX32(1) };
    NNS_G3dGlbSetBaseRot((const MtxFx33*)&matrix);
    NNS_G3dGlbSetBaseTrans((const VecFx32*)matrix.m[3]);
    if (scale != NULL)
        NNS_G3dGlbSetBaseScale(scale);
    else
        NNS_G3dGlbSetBaseScale(&unitScale);
    flush();
    renderModel();
}

void Model::render()
{
    renderModel();
}

void Model::render(const VecFx32* scale)
{
    static const VecFx32 unitScale = { FX32(1), FX32(1), FX32(1) };
    NNS_G3dGlbSetBaseRot((const MtxFx33*)&matrix);
    NNS_G3dGlbSetBaseTrans((const VecFx32*)matrix.m[3]);
    if (scale != NULL)
        NNS_G3dGlbSetBaseScale(scale);
    else
        NNS_G3dGlbSetBaseScale(&unitScale);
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
    NNS_G3dMdlSetMdlPolygonIDAll(data, polygonID);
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

NNSG3dResMdl* ModelBase::loadModel(void* file, u32 modelID, NNSG3dResTex** texture)
{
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

}
