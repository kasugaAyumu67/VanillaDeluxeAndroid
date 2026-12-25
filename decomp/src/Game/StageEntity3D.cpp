// ov010
#include "Game/StageEntity3D.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"

#define OPAQUE 0xFF

// Where the model stands, from the entity's position and rotation.
static inline void setModelMatrix(const Vec3& position, const Vec3s& rotation, const Vec2& rotationTranslation)
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    if (rotationTranslation.y != 0) {
        MTX::translate(Game::modelMatrix, 0, rotationTranslation.y, 0);
        MTX::rotateX(Game::modelMatrix, rotation.x);
        MTX::translate(Game::modelMatrix, 0, -rotationTranslation.y, 0);
    } else {
        MTX::rotateX(Game::modelMatrix, rotation.x);
    }
    MTX::rotateZ(Game::modelMatrix, rotation.z);
}

s32 StageEntity3D::onRender()
{
    Vec3 modelPosition(position);
    Vec3s modelRotation(rotation);
    preRender3D();
    if (alpha != OPAQUE)
        NNS_G3dMdlSetMdlAlphaAll(model.data, alpha);
    modelPosition.x += renderOffset.x;
    modelPosition.y += renderOffset.y;
    applyFireballWiggle();
    wrapPosition(modelPosition, &modelRotation, true);
    setModelMatrix(modelPosition, modelRotation, rotationTranslation);
    model.matrix = Game::modelMatrix;
    Model& drawn = model;
    drawn.render(&wiggleScale);
    postRender3D();
    return true;
}

void StageEntity3D::postRender3D()
{
}

void StageEntity3D::preRender3D()
{
}

void StageEntity3DAnm::updateAnimation()
{
    model.frameController.update();
}

s32 StageEntity3DAnm::onRender()
{
    Vec3 modelPosition(position);
    Vec3s modelRotation(rotation);
    if (manualTimerA != 0)
        modelRotation.y = initRotation;
    preRender3D();
    if (alpha != OPAQUE)
        NNS_G3dMdlSetMdlAlphaAll(model.data, alpha);
    modelPosition.x += renderOffset.x;
    modelPosition.y += renderOffset.y;
    applyFireballWiggle();
    wrapPosition(modelPosition, &modelRotation, true);
    setModelMatrix(modelPosition, modelRotation, rotationTranslation);
    model.matrix = Game::modelMatrix;
    ModelAnm& drawn = model;
    if (fogFlag) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        drawn.render(&wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        drawn.render(&wiggleScale);
    }
    postRender3D();
    return true;
}

void StageEntity3DAnm::postRender3D()
{
}

void StageEntity3DAnm::preRender3D()
{
}

StageEntity3DAnm::~StageEntity3DAnm()
{
}

StageEntity3DAnm::StageEntity3DAnm()
{
}
