// ov010
#include "Game/Game.hpp"
#include "Game/PlayerHit.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"

#define ROTATION_STEP 0x800

enum { FILE_MODEL = 0x589 };

const fx32 Projectile::sledgehammerVelocitiesX[2] = { FX32(1.25), FX32(-1.25) };
const FxRect Projectile::sledgehammerActiveBox = { 0, FX32(16), FX32(16), FX32(16) };
const AcConfig Projectile::sledgehammerAcConfigs[2] = {
    { { 0, FX32(16), FX32(4), FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, NULL },
    { { 0, FX32(16), FX32(8), FX32(4) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, NULL }
};

bool Projectile::updateSledgehammerCollider()
{
    activeCollider.clearCollision();
    s16 angle = MATH_ABS(rotation.z);
    u16 groups;
    if (angle >= 0x2000 && angle <= 0x6000)
        groups = activeCollider.processAnonymous(position, sledgehammerAcConfigs[0], 0);
    else
        groups = activeCollider.processAnonymous(position, sledgehammerAcConfigs[1], 0);
    if (groups & AC_BIT(GROUP_PLAYER)) {
        Player* player = activeCollider.getPlayer();
        if (StageEntity::isBelowCamera(position.y, activeCollider, activeCollider.collidedPlayerID))
            return false;
        if (player != NULL && !player->isMega() && player->getShellState() != SHELL_IDLE)
            hurtByNobody(*player);
    }
    return false;
}

bool Projectile::updateSledgehammer()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = sledgehammerVelocitiesX[direction];
        velocity.y = FX32(2.5);
        accelY = FX32(-0.125);
        targetVelocityY = FX32(-8);
        rotation.x = 0;
        rotation.y = 0;
        rotation.z = 0;
    } else if (updateStep != -1) {
        if (direction == StageActor::RIGHT)
            rotation.z -= ROTATION_STEP;
        else
            rotation.z += ROTATION_STEP;
        updateVerticalVelocity();
        applyVelocity();
        if (!updateSledgehammerCollider()
                && (Stage::isOutsidePlayerRange(position, sledgehammerActiveBox, viewID)
                    || StageEntity::isOutOfView(position, sledgehammerActiveBox, viewID)))
            destroy();
    }
    return true;
}

bool Projectile::renderSledgehammer()
{
    if (renderStep == 0)
        renderStep++;
    else
        Projectiles::renderSingle(*this);
    return true;
}

bool Projectile::createSledgehammer()
{
    modelID = SLEDGEHAMMER;
    switchRender(&Projectile::renderSledgehammer);
    switchUpdate(&Projectile::updateSledgehammer);
    return true;
}

void SledgehammerModel::render(Projectile& projectile)
{
    Vec3 place = projectile.position;
    Vec3s angles = projectile.rotation;
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::translate(Game::modelMatrix, 0, FX32(16), 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    MTX::translate(Game::modelMatrix, 0, FX32(-16), 0);
    model.drawAt(Game::modelMatrix, &projectile.scale);
}

bool SledgehammerModel::create()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (file == NULL)
        return false;
    return model.create(file, 0, 0);
}

SledgehammerModel::~SledgehammerModel()
{
}

SledgehammerModel::SledgehammerModel()
{
}
