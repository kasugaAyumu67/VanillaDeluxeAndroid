// ov010
#include "Player/Player.hpp"
#include "Actors/Door.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Player/PlayerAnimations.hpp"

Vec3 Player::renderPosition;
Vec3 Player::renderScale;

Vec3 Player::getCenterOffset(s8 powerup)
{
    return Vec3(0, powerupParams[powerup].constants->bodyHeight >> 1, 0);
}

s32 Player::onDestroy()
{
    return 1;
}

void Player::onCleanupResources()
{
}

s32 Player::onRender()
{
    if (constrainedMovement == CONSTRAINED_CARRIED)
        updateCarriedPosition();

    renderPosition = position;
    renderScale.x = FX_Mul(FX_Mul(scale.x, perspectiveScale), modelWidth);
    renderScale.y = FX_Mul(FX_Mul(FX_Mul(scale.y, perspectiveScale), modelHeight), stompScale);
    renderScale.z = FX_Mul(FX_Mul(scale.z, perspectiveScale), modelWidth);
    Vec3s angles = rotation;
    StageActor::wrapPosition(renderPosition, &angles, true);

    if (animID == ANIM_LOW_WALK)
        renderPosition.y += FX32(4);
    else if (animID != ANIM_DOOR_WALK)
        renderPosition.y -= FX32(1);
    renderPosition.y += powerupScaleOffset;

    fx32 pivotY = 0;                // what it leans around
    fx32 offsetZ = 0;
    if (mainState != &Player::idleState) {
        switch (animID) {
        case ANIM_TREE_START:
        case ANIM_TREE_WAIT:
        case ANIM_TREE_CLIMB:
        case ANIM_ROPE_SWING:
            break;

        case ANIM_SHOOT:
            pivotY = FX_Mul(modelScale, FX32(2));
            break;

        case ANIM_FENCE_CLIMB:
        case ANIM_FENCE_WAIT:
        case ANIM_FENCE_ATTACK:
        case ANIM_FENCE_CLIMB_SIDE:
            // BUG: the game leaves pivotY without any value here. That shows only if rotation.x isn't 0.
            if (currentPowerup == POWERUP_SMALL)
                offsetZ = FX32(-2);
            else if (currentPowerup != POWERUP_MEGA)
                offsetZ = FX32(-1);
            break;

        default:
            pivotY = FX_Mul(modelScale, FX32(8));
            break;
        }
    }

    MTX::setRotationZ(Game::modelMatrix, rotationAngle);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::translate(Game::modelMatrix, 0, pivotY, offsetZ);
    MTX::rotateX(Game::modelMatrix, -angles.x);
    MTX::translate(Game::modelMatrix, 0, -pivotY, 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    MtxFx43 turned = Game::modelMatrix;
    MTX::scale(Game::modelMatrix, renderScale.x, renderScale.y, renderScale.z);
    handsMatrix = Game::modelMatrix;
    MTX::setTranslation(Game::modelMatrix, renderPosition.x, renderPosition.y, renderPosition.z);
    MTX_Concat43(&turned, &Game::modelMatrix, &Game::modelMatrix);

    if (subActionFlag & SUB_ACTION_DISABLE_CAP)
        model.flags |= PlayerModel::RENDER_NO_CAP_HEAD;
    else
        model.flags &= ~PlayerModel::RENDER_NO_CAP_HEAD;
    if (renderShell)
        model.flags |= PlayerModel::RENDER_SHELL;
    else
        model.flags &= ~PlayerModel::RENDER_SHELL;

    renderModel();
    if (physicsFlag & PHYSICS_STANDARD_DOOR && door != NULL)
        door->render();
    if (physicsFlag & PHYSICS_BOSS_DOOR && bossDoor != NULL)
        bossDoor->render();
    return 1;
}

inline u16 getShownColor(const BlendColor& blend)
{
    return GX_RGB(blend.color.r >> 8, blend.color.g >> 8, blend.color.b >> 8);
}

void Player::renderModel(bool skip)
{
    model.render(Game::modelMatrix, renderScale, textureID, skip, getShownColor(diffuse), getShownColor(ambient),
                 physicsFlag & PHYSICS_STARMAN);
}

void Player::renderModel()
{
    if (Game::wrapType == Game::WRAP_STATIC) {
        // One screen that goes around: near its edge the player shows at both ends.
        bool skip = !visibleFlag;
        renderModel(skip);
        if (renderPosition.x < FX32(48))
            renderPosition.x += FX32(256);
        else if (renderPosition.x > FX32(208))
            renderPosition.x -= FX32(256);
        else
            return;
        Game::modelMatrix.m[3][0] = renderPosition.x;
        renderModel(skip);
        return;
    }

    bool skip;
    if (!visibleFlag)
        skip = true;
    else if (constrainedMovement == CONSTRAINED_DAMAGED)
        skip = false;
    else
        skip = Stage::isOutsideCamera(renderPosition, boundingBox, linkedPlayerID);
    renderModel(skip);
}
