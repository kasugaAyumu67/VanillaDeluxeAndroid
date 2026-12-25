// ov011
#include "Player/PlayerModel.hpp"

// The nodes of the body's model.
enum BodyNode {
    NODE_LEFT_LEG = 3,
    NODE_LEFT_ANKLE,
    NODE_RIGHT_LEG = 6,
    NODE_RIGHT_ANKLE,
    NODE_BODY,
    NODE_LEFT_ARM = 10,
    NODE_LEFT_WRIST,
    NODE_RIGHT_ARM = 13,
    NODE_RIGHT_WRIST,
    NODE_FACE
};

void PlayerModel::saveNodeTransforms()
{
    Model* model = getBody();
    model->getNodeMatrix(NODE_LEFT_WRIST, &nodeTransforms.leftWrist);
    model->getNodeMatrix(NODE_RIGHT_WRIST, &nodeTransforms.rightWrist);
    model->getNodeMatrix(NODE_LEFT_ANKLE, &nodeTransforms.leftAnkle);
    model->getNodeMatrix(NODE_RIGHT_ANKLE, &nodeTransforms.rightAnkle);
    model->getNodeMatrix(NODE_BODY, &nodeTransforms.body);
    model->getNodeMatrix(NODE_FACE, &nodeTransforms.face);
    model->getNodeMatrix(NODE_LEFT_ARM, &nodeTransforms.leftArm);
    model->getNodeMatrix(NODE_RIGHT_ARM, &nodeTransforms.rightArm);
    model->getNodeMatrix(NODE_LEFT_LEG, &nodeTransforms.leftLeg);
    model->getNodeMatrix(NODE_RIGHT_LEG, &nodeTransforms.rightLeg);
}

void PlayerModel::updatePartialAnimation()
{
    partialBodyFrameController.update();
    partialBodyAnimation->frame = partialBodyFrameController.currentFrame;
}

void PlayerModel::endPartialAnimation()
{
    if (!partialBodyActive)
        return;
    for (s32 i = 0; i < 2; i++) {
        NNSG3dAnmObj* animation = bodyAnimations[i];
        for (s32 node = 0; node < animation->numMapData; node++)
            animation->mapData[node] = bodyAnimationMapData[node];
    }
    NNS_G3dRenderObjRemoveAnmObj(&getBody()->renderObj, partialBodyAnimation);
    partialBodyActive = false;
}

// The nodes from nodeDisableIndex on move by the partial animation, the ones before it by the body's.
void PlayerModel::startPartialAnimation(u32 nodeDisableIndex)
{
    animationNodeDisableIndex = nodeDisableIndex;
    for (s32 i = 0; i < 2; i++) {
        NNSG3dAnmObj* animation = bodyAnimations[i];
        for (s32 node = animationNodeDisableIndex; node < animation->numMapData; node++)
            animation->mapData[node] &= ~NNS_G3D_ANMOBJ_MAPDATA_EXIST;
    }
    NNSG3dAnmObj* animation = partialBodyAnimation;
    for (s32 node = 0; node < (s32)animationNodeDisableIndex; node++)
        animation->mapData[node] &= ~NNS_G3D_ANMOBJ_MAPDATA_EXIST;
    if (partialBodyActive)
        return;
    NNS_G3dRenderObjAddAnmObj(&getBody()->renderObj, partialBodyAnimation);
    partialBodyActive = true;
}

void PlayerModel::initPartialAnimation(void* anmResource, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (partialBodyAnmResource == anmResource) {
        partialBodyFrameController.setAnimationType(type);
        partialBodyFrameController.speed = speed;
        return;
    }
    Model* model = getBody();
    NNSG3dResMdl* data = model->data;
    NNS_G3dRenderObjRemoveAnmObj(&model->renderObj, partialBodyAnimation);
    partialBodyActive = false;
    partialBodyAnmResource = anmResource;
    NNS_G3dAnmObjInit(partialBodyAnimation, (NNSG3dResAnm*)partialBodyAnmResource, data, NULL);
    // BUG: the length of the body's animation, not of this one.
    partialBodyFrameController.init(((NNSG3dResAnm*)currentBodyAnmResource)->numFrame, type, speed, startFrame);
}

bool PlayerModel::animationPassing(s16 targetFrame) const
{
    return bodyFrameController.passing(targetFrame);
}

fx32 PlayerModel::getAnimationSpeed() const
{
    return bodyFrameController.speed;
}

void PlayerModel::setAnimationSpeed(fx32 speed)
{
    bodyFrameController.speed = speed;
}

u16 PlayerModel::getAnimationFrameCount() const
{
    return bodyFrameController.getFrameCount();
}

fx32 PlayerModel::getFullAnimationFrame() const
{
    return bodyFrameController.currentFrame;
}

u16 PlayerModel::getCurrentAnimationFrame() const
{
    return bodyFrameController.getFrame();
}

void PlayerModel::setCurrentAnimationFrame(u16 frame)
{
    bodyFrameController.setFrame(frame);
}

bool PlayerModel::animationFinished() const
{
    return bodyFrameController.finished();
}

void PlayerModel::update()
{
    headFrameController.update();
    bodyFrameController.update();
    if (bodyAnmBlendRatio >= FX32(1))
        return;
    bodyAnmBlendRatio += bodyAnmBlendStep;
    if (bodyAnmBlendRatio < FX32(1))
        return;
    bodyAnmBlendRatio = FX32(1);
    NNS_G3dRenderObjRemoveAnmObj(&getBody()->renderObj, getFadingAnimation());
}

void PlayerModel::setHeadAnimation(void* anmResource, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (headAnmResource == anmResource) {
        headFrameController.setFrame(startFrame);
        return;
    }
    if (headState >= HEAD_DEAD)
        return;
    Model* head = getHead();
    NNSG3dResMdl* data = head->data;
    NNSG3dResTex* texture = head->texture;
    headAnmResource = anmResource;
    NNS_G3dAnmObjInit(headAnimation, (NNSG3dResAnm*)headAnmResource, data, texture);
    headFrameController.init(((NNSG3dResAnm*)headAnmResource)->numFrame, type, speed, startFrame);
}

// The other body goes on where this one is.
void PlayerModel::switchBodyAnimations(u32 sourceModel, u32 targetModel)
{
    if (sourceModel == targetModel)
        return;
    NNSG3dRenderObj* source = &models[sourceModel].body->renderObj;
    NNSG3dRenderObj* target = &models[targetModel].body->renderObj;
    target->anmMat = source->anmMat;
    source->anmMat = NULL;
    target->anmJnt = source->anmJnt;
    source->anmJnt = NULL;
    target->anmVis = source->anmVis;
    source->anmVis = NULL;
}

// Over blendSteps frames the new animation takes over from the one before it.
void PlayerModel::setBodyAnimation(void* anmResource, u32 blendSteps, FrameCtrl::Type type, fx32 speed, u16 startFrame)
{
    if (currentBodyAnmResource == anmResource) {
        bodyFrameController.setAnimationType(type);
        bodyFrameController.speed = speed;
    } else {
        Model* model = getBody();
        NNSG3dResMdl* data = model->data;
        // Back to the one that is still fading out: from where it is.
        if (currentBodyAnmResource == lastBodyAnmResource && bodyAnmBlendRatio != FX32(1))
            bodyAnmBlendRatio = getActiveAnimation()->ratio;
        else
            bodyAnmBlendRatio = 0;
        lastBodyAnmResource = currentBodyAnmResource;
        currentBodyAnmResource = anmResource;
        u32 last = activeAnimationIndex;
        activeAnimationIndex ^= 1;
        NNS_G3dRenderObjRemoveAnmObj(&model->renderObj, getActiveAnimation());
        NNS_G3dAnmObjInit(getActiveAnimation(), (NNSG3dResAnm*)currentBodyAnmResource, data, NULL);
        NNS_G3dRenderObjAddAnmObj(&model->renderObj, getActiveAnimation());
        bodyFrameController.init(((NNSG3dResAnm*)currentBodyAnmResource)->numFrame, type, speed, startFrame);
        if ((s32)blendSteps <= 0) {
            bodyAnmBlendRatio = FX32(1);
            NNS_G3dRenderObjRemoveAnmObj(&model->renderObj, bodyAnimations[last]);
        } else {
            bodyAnmBlendStep = FX_Div(FX32(1), (blendSteps + 1) << 12);
        }
    }
    if (!partialBodyActive)
        return;
    NNSG3dAnmObj* animation = getActiveAnimation();
    for (s32 node = animationNodeDisableIndex; node < animation->numMapData; node++)
        animation->mapData[node] &= ~NNS_G3D_ANMOBJ_MAPDATA_EXIST;
}
