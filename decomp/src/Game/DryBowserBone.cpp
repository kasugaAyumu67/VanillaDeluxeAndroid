// ov010
#include "Game/Game.hpp"
#include "Game/PlayerHit.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_MODEL = 0x4D2,
    SFX_BOUNCES = 0xE2,
    SFX_FLIES = 0x137
};

enum {                                      // userShorts
    ROTATION_SPEED = 0,
    DANGEROUS = 1
};

const FxRect Projectile::dryBowserBoneActiveBox = { 0, FX32(8), FX32(16), FX32(16) };
const AcConfig Projectile::dryBowserBoneAcConfig = {
    { 0, 0, FX32(6), FX32(6) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, NULL
};

Projectile::BoneHit Projectile::updateDryBowserBoneCollider()
{
    activeCollider.clearCollision();
    if (!(activeCollider.processAnonymous(position, dryBowserBoneAcConfig, 0) & AC_BIT(GROUP_PLAYER)))
        return BONE_HITS_NOTHING;
    Player* player = activeCollider.getPlayer();
    if (player == NULL)
        return BONE_HITS_NOTHING;
    if (player->isMega()) {
        SND::playSFX(SFX_HIT, &position);
        return BONE_BOUNCES;
    }
    if (player->getShellState() == SHELL_IDLE) {
        SND::playSFX(SFX_BOUNCES, &position);
        return BONE_BOUNCES;
    }
    if (player->getShellState() == SHELL_SLIDING) {
        SND::playSFX(SFX_BOUNCES, &position);
        return BONE_BOUNCES;
    }
    hurtByNobody(*player);
    return BONE_HURTS;
}

bool Projectile::updateDryBowserBone()
{
    if (updateStep == 0) {
        userShorts[ROTATION_SPEED] = 0x800;
        userShorts[DANGEROUS] = true;
        velocity.x = FX32(-1.75);
        velocity.y = FX32(4.75);
        velocity.z = 0;
        accelY = FX32(-0.1875);
        targetVelocityY = FX32(-4.5);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyVelocity();
        SND::playSFXContinuous(SFX_FLIES, &position);
        rotation.z += userShorts[ROTATION_SPEED];
        if (userShorts[DANGEROUS] && updateDryBowserBoneCollider() == BONE_BOUNCES) {
            velocity.x = -velocity.x;
            velocity.y = 0;
            userShorts[ROTATION_SPEED] = -0xC00;
            Particle::Handler::createParticle(0x86, position);
            SND::playSFXContinuous(SFX_FLIES, &position);
            userShorts[DANGEROUS] = false;
        }
        if (Stage::isOutsidePlayerRange(position, dryBowserBoneActiveBox, viewID)
                || StageEntity::isOutOfView(position, dryBowserBoneActiveBox, viewID))
            destroy();
    }
    return true;
}

bool Projectile::renderDryBowserBone()
{
    if (renderStep == 0)
        renderStep++;
    else
        Projectiles::renderSingle(*this);
    return true;
}

bool Projectile::createDryBowserBone()
{
    modelID = DRY_BOWSER_BONE;
    switchRender(&Projectile::renderDryBowserBone);
    switchUpdate(&Projectile::updateDryBowserBone);
    return true;
}

void DryBowserBoneModel::render(Projectile& projectile)
{
    Vec3 place = projectile.position;
    Vec3s angles = projectile.rotation;
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::translate(Game::modelMatrix, 0, 0, 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    MTX::translate(Game::modelMatrix, 0, 0, 0);
    model.drawAt(Game::modelMatrix, &projectile.scale);
}

bool DryBowserBoneModel::create()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (file == NULL)
        return false;
    return model.create(file, 0, 0);
}

DryBowserBoneModel::~DryBowserBoneModel()
{
}

DryBowserBoneModel::DryBowserBoneModel()
{
}
