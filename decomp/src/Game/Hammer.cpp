// ov010
#include "Game/Game.hpp"
#include "Game/PlayerHit.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"

enum { FILE_MODEL = 0x527 };

enum { FRONT_TIMER = 4 };                   // userWords: then it is in front of the one who threw it

const s16 Projectile::hammerRotationsY[2] = { 0, -0x8000 };
const fx32 Projectile::hammerVelocitiesX[2] = { FX32(0.9375), FX32(-0.9375) };
const FxRect Projectile::hammerActiveBox = { 0, FX32(8), FX32(8), FX32(8) };
const AcConfig Projectile::hammerAcConfig = {
    { 0, 0, FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, NULL
};

bool Projectile::updateHammerCollider()
{
    activeCollider.clearCollision();
    if (activeCollider.processAnonymous(position, hammerAcConfig, 0) & AC_BIT(GROUP_PLAYER)) {
        Player* player = activeCollider.getPlayer();
        if (StageEntity::isBelowCamera(position.y, activeCollider, activeCollider.collidedPlayerID))
            return false;
        if (player != NULL && !player->isMega() && player->getShellState() != SHELL_IDLE)
            hurtByNobody(*player);
    }
    return false;
}

bool Projectile::updateHammer()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = hammerVelocitiesX[param & 1];
        velocity.y = FX32(2.375);
        targetVelocityY = FX32(-4);
        accelY = FX32(-0.1171875);
        rotation.y = hammerRotationsY[param & 1];
        userWords[FRONT_TIMER] = 9;
    } else if (updateStep != -1) {
        if (userWords[FRONT_TIMER] != 0)
            userWords[FRONT_TIMER]--;
        if (userWords[FRONT_TIMER] == 1)
            position.z = FX32(448);
        rotation.z -= 0x800;
        updateVerticalVelocity();
        applyVelocity();
        if (!updateHammerCollider()
                && (Stage::isOutsidePlayerRange(position, hammerActiveBox, viewID)
                    || StageEntity::isOutOfView(position, hammerActiveBox, viewID)))
            destroy();
    }
    return true;
}

bool Projectile::renderHammer()
{
    Projectiles::renderSingle(*this);
    return true;
}

bool Projectile::createHammer()
{
    modelID = HAMMER;
    switchRender(&Projectile::renderHammer);
    switchUpdate(&Projectile::updateHammer);
    return true;
}

void HammerModel::render(Projectile& projectile)
{
    Vec3 place = projectile.position;
    Vec3s angles = projectile.rotation;
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    model.drawAt(Game::modelMatrix, &projectile.scale);
}

bool HammerModel::create()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (file == NULL)
        return false;
    if (model.create(file, 0, 0))
        return true;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);      // seems meant for the other case
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    return false;
}

HammerModel::~HammerModel()
{
}

HammerModel::HammerModel()
{
}
