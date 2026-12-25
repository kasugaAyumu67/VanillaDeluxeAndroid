#include "Graphics/Animation.hpp"
#include "System/Heap.hpp"

void AnimationCtrl::setFrame(u16 frame)
{
    frameController.setFrame(frame);
    apply();
}

void AnimationCtrl::update()
{
    frameController.update();
    apply();
}

void AnimationCtrl::init(u32 id, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (id == animID) {
        frameController.setAnimationType(type);
        frameController.speed = speed;
        return;
    }
    detach();
    if (reset(id))
        attach();
    frameController.init(frameCount, type, speed, startFrame);
}

bool AnimationCtrl::createCtrl(NNSG3dRenderObj* model, void* file, u32 id, NNSG3dResTex* texture)
{
    if (!create(model, file, id, texture))
        return false;
    frameController.init(frameCount, FrameCtrl::LOOPING, FX32(1), 0);
    return true;
}

AnimationCtrl::~AnimationCtrl()
{
}

AnimationCtrl::AnimationCtrl()
{
}

void Animation::detach()
{
    NNS_G3dRenderObjRemoveAnmObj(renderObj, animation);
}

void Animation::attach()
{
    NNS_G3dRenderObjAddAnmObj(renderObj, animation);
}

bool Animation::reset(u32 id)
{
    animID = id;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    if (anm == NULL)
        return false;
    NNS_G3dAnmObjInit(animation, anm, modelInfo, texture);
    frameCount = anm->numFrame;
    return true;
}

void Animation::init(u32 id, u16 startFrame)
{
    if (id != animID) {
        detach();
        if (reset(id))
            attach();
    }
    setFrame(startFrame << 12);
}

bool Animation::create(NNSG3dRenderObj* model, void* file, u32 id, NNSG3dResTex* tex)
{
    animFile = file;
    if (animFile == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    if (anm == NULL)
        return false;
    renderObj = model;
    modelInfo = model->resMdl;
    texture = tex;
    animation = (NNSG3dAnmObj*)new u8[NNS_G3dAnmObjCalcSizeRequired(anm, modelInfo)];
    if (animation == NULL)
        return false;
    animID = id;
    NNS_G3dAnmObjInit(animation, anm, modelInfo, texture);
    frameCount = anm->numFrame;
    NNS_G3dRenderObjAddAnmObj(renderObj, animation);
    return true;
}

Animation::~Animation()
{
}

Animation::Animation()
{
    renderObj = NULL;
    modelInfo = NULL;
    texture = NULL;
    animFile = NULL;
    animation = NULL;
}

void BlendModelAnm::pushAnimation(u32 id, u32 steps, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (currentAnimID == id) {
        frameController.setAnimationType(type);
        frameController.speed = speed;
        return;
    }
    if (lastAnimID == id && blendRatio != FX32(1))
        blendRatio = blendAnims[last].animation->ratio;     // back again: from where it is
    else
        blendRatio = 0;
    lastAnimID = currentAnimID;
    currentAnimID = id;
    last = current;
    current = (current + 1) & 1;
    detachAnimation(&blendAnims[current]);
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    NNS_G3dAnmObjInit(blendAnims[current].animation, anm, data, NULL);
    frameController.init(anm->numFrame, type, speed, startFrame);
    attachAnimation(&blendAnims[current]);
    if ((s32)steps <= 0) {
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
    NNSG3dAnmObj* to = blendAnims[current].animation;
    NNSG3dAnmObj* from = blendAnims[last].animation;
    to->frame = frameController.currentFrame;
    to->ratio = blendRatio;
    from->ratio = FX32(1) - blendRatio;
}

void BlendModelAnm::render()
{
    applyBlend();
    Model::render();
}

void BlendModelAnm::render(const MtxFx43& transform, const VecFx32* scale)
{
    applyBlend();
    Model::render(transform, scale);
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

bool BlendModelAnm::create(void* modelFile, void* file, u32 modelID, u32 id, u32 polygonID)
{
    if (!Model::create(modelFile, modelID, polygonID))
        return false;
    animFile = file;
    if (animFile == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    if (anm == NULL)
        return false;
    u32 size = NNS_G3dAnmObjCalcSizeRequired(anm, data);
    for (s32 i = 0; i < 2; i++) {
        blendAnims[i].animation = (NNSG3dAnmObj*)new u8[size];
        if (blendAnims[i].animation == NULL)
            return false;
        NNS_G3dAnmObjInit(blendAnims[i].animation, anm, data, NULL);
    }
    currentAnimID = id;
    frameController.init(anm->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    attachAnimation(&blendAnims[current]);
    return true;
}

BlendModelAnm::~BlendModelAnm()
{
}

BlendModelAnm::BlendModelAnm()
{
    for (s32 i = 0; i < 2; i++) {
        blendAnims[i].animation = NULL;
        blendAnims[i].attached = false;
    }
    currentAnimID = 0;
    lastAnimID = 0;
    current = 0;
    last = 0;
    frameController.currentFrame = 0;
    frameController.speed = FX32(1);
    blendRatio = FX32(1);
}

void ModelAnm::init(u32 id, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (animID == id) {
        frameController.setAnimationType(type);
        frameController.speed = speed;
        return;
    }
    NNS_G3dRenderObjRemoveAnmObj(&renderObj, animation);
    animID = id;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    NNS_G3dAnmObjInit(animation, anm, data, NULL);
    frameController.init(anm->numFrame, type, speed, startFrame);
    NNS_G3dRenderObjAddAnmObj(&renderObj, animation);
}

void ModelAnm::render()
{
    animation->frame = frameController.currentFrame;
    Model::render();
}

void ModelAnm::render(const MtxFx43& transform, const VecFx32* scale)
{
    animation->frame = frameController.currentFrame;
    Model::render(transform, scale);
}

void ModelAnm::render(const VecFx32* scale)
{
    animation->frame = frameController.currentFrame;
    Model::render(scale);
}

bool ModelAnm::create(void* modelFile, void* file, u32 modelID, u32 id, u32 polygonID)
{
    if (!Model::create(modelFile, modelID, polygonID))
        return false;
    animFile = file;
    if (animFile == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(animFile, id);
    if (anm == NULL)
        return false;
    animation = (NNSG3dAnmObj*)new u8[NNS_G3dAnmObjCalcSizeRequired(anm, data)];
    if (animation == NULL)
        return false;
    animID = id;
    NNS_G3dAnmObjInit(animation, anm, data, NULL);
    frameController.init(anm->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    NNS_G3dRenderObjAddAnmObj(&renderObj, animation);
    return true;
}

ModelAnm::~ModelAnm()
{
}

ModelAnm::ModelAnm()
{
    animation = NULL;
    animID = 0;
    frameController.currentFrame = 0;
    frameController.speed = FX32(1);
}
