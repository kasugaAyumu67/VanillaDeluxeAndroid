// ov010
#include "Game/Game.hpp"
#include "Game/PlayerHit.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

#define ROTATION_STEP 0x800

enum {
    FILE_MODEL = 0x4DB,
    SFX_FLIES = 0x136,
    OBJECT_BOOMERANG_BRO = 89
};

enum {                                      // userWords
    FRONT_TIMER = 0,                        // then it is in front of the one who threw it
    CATCH_TIMER = 4,                        // until it can be caught
    FRAMES = 5,
    SWINGS = 6,                             // up and down
    HORIZONTAL_DIRECTION = 7                // changes with each turn
};

enum { NO_MORE_TURNS = 0xFF };              // HORIZONTAL_DIRECTION; its bit 0x80 is looked at

const fx32 Projectile::boomerangAccelerationsY[2] = { FX32(-0.0625), FX32(0.0625) };
const fx32 Projectile::boomerangVelocitiesY[2] = { FX32(-1.125), FX32(1.125) };
const fx32 Projectile::boomerangVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 Projectile::boomerangAccelerationsX[2] = { FX32(0.0625), FX32(-0.0625) };
const u32 Projectile::boomerangDirections[2] = { 1, 0 };
const FxRect Projectile::boomerangActiveBox = { 0, FX32(8), FX32(64), FX32(8) };
const AcConfig Projectile::boomerangAcConfigs[4] = {
    { { 0, FX32(13), FX32(8), FX32(3) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY), 0, 0,
      boomerangActiveCallback },
    { { 0, FX32(1), FX32(8), FX32(3) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY), 0, 0,
      boomerangActiveCallback },
    { { FX32(-4), FX32(7), FX32(4), FX32(13) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY), 0, 0,
      boomerangActiveCallback },
    { { FX32(4), FX32(7), FX32(4), FX32(13) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY), 0, 0,
      boomerangActiveCallback }
};

bool Projectile::updateBoomerangCollider()
{
    activeCollider.sharedData = false;
    activeCollider.clearCollision();
    u16 groups;
    if (rotation.x >= 0 && rotation.x <= 0x4000)
        groups = activeCollider.processAnonymous(position, boomerangAcConfigs[0], 0);
    else if (rotation.x < -0x4000)
        groups = activeCollider.processAnonymous(position, boomerangAcConfigs[1], 0);
    else if (rotation.x > 0x4000)
        groups = activeCollider.processAnonymous(position, boomerangAcConfigs[3], 0);
    else
        groups = activeCollider.processAnonymous(position, boomerangAcConfigs[2], 0);
    if (groups & AC_BIT(GROUP_PLAYER)) {
        if (StageEntity::isBelowCamera(position.y, activeCollider, activeCollider.collidedPlayerID))
            return false;
        Player* player = activeCollider.getPlayer();
        if (player != NULL && !player->isMega() && player->getShellState() != SHELL_IDLE)
            hurtByNobody(*player);
    }
    if (userWords[CATCH_TIMER] == 0 && groups & AC_BIT(GROUP_ENTITY) && activeCollider.sharedData) {
        destroy();
        return true;
    }
    return false;
}

bool Projectile::updateBoomerang()
{
    if (updateStep == 0) {
        updateStep++;
        userWords[HORIZONTAL_DIRECTION] = boomerangDirections[direction];
        userWords[SWINGS] = 0;
        velocity.x = boomerangVelocitiesX[direction];
        velocity.y = FX32(1.375);
        velocity.z = 0;
        userWords[FRAMES] = 0;
        userTimers[1] = 64;
        userWords[CATCH_TIMER] = 32;
        userWords[FRONT_TIMER] = 9;
        userWords[3] = 0;
        rotation.x = 0;
        rotation.y = 0x4000;
        rotation.z = 0;
    } else if (updateStep != -1) {
        if (userWords[FRONT_TIMER] != 0)
            userWords[FRONT_TIMER]--;
        if (userWords[CATCH_TIMER] != 0)
            userWords[CATCH_TIMER]--;
        if (userWords[FRONT_TIMER] == 1)
            position.z = FX32(384);
        userWords[FRAMES]++;

        if (!(userWords[HORIZONTAL_DIRECTION] & 0x80) && userTimers[1] == 0) {
            u8 side = userWords[HORIZONTAL_DIRECTION] & 1;
            velocity.x += boomerangAccelerationsX[side];
            if (velocity.x == boomerangVelocitiesX[side]) {
                userTimers[1] = 48;
                userWords[HORIZONTAL_DIRECTION]++;
                if (userWords[SWINGS] != 0)
                    userWords[HORIZONTAL_DIRECTION] = NO_MORE_TURNS;
            }
        }
        if (userWords[FRAMES] % 2 == 0 && (userWords[SWINGS] < 1 || velocity.y != 0)) {
            u8 side = userWords[SWINGS] & 1;
            velocity.y += boomerangAccelerationsY[side];
            if (velocity.y == boomerangVelocitiesY[side])
                userWords[SWINGS]++;
        }

        if (direction == StageActor::RIGHT)
            rotation.x += ROTATION_STEP;
        else
            rotation.x -= ROTATION_STEP;
        SND::playSFXContinuous(SFX_FLIES, &position);
        applyVelocity();
        if (!updateBoomerangCollider()
                && (Stage::isOutsidePlayerRange(position, boomerangActiveBox, viewID)
                    || StageEntity::isOutOfView(position, boomerangActiveBox, viewID)))
            destroy();
    }
    return true;
}

bool Projectile::renderBoomerang()
{
    Projectiles::renderSingle(*this);
    return true;
}

bool Projectile::createBoomerang()
{
    modelID = BOOMERANG;
    switchRender(&Projectile::renderBoomerang);
    switchUpdate(&Projectile::updateBoomerang);
    return true;
}

void BoomerangModel::render(Projectile& projectile)
{
    Vec3 place = projectile.position;
    Vec3s angles = projectile.rotation;
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::translate(Game::modelMatrix, 0, FX32(8), 0);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::translate(Game::modelMatrix, 0, FX32(-8), 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    model.drawAt(Game::modelMatrix, &projectile.scale);
}

bool BoomerangModel::create()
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

BoomerangModel::~BoomerangModel()
{
}

BoomerangModel::BoomerangModel()
{
}

void Projectile::boomerangActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType == ACTOR_STAGE_ENTITY && other.owner->id == OBJECT_BOOMERANG_BRO)
        self.sharedData = true;
}
