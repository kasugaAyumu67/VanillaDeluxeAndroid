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

#define PIECES_Z FX32(257)
#define PIECES_FLOOR FX32(160)              // where the pieces bounce, down from the top of the screen
#define SPEED FX32(2.5)

enum {
    FILE_MODEL = 0x54F,
    SFX_BREAKS = 0x177,
    SFX_HITS_SHELL = 0x1B4
};

enum {                                      // userWords
    FLYING = 0,
    TRAIL_EMITTER = 4,
    DUST_EMITTER = 5
};

enum {                                      // of the boss's file
    PARTICLE_TRAIL = 0x14,
    PARTICLE_DUST = 0x15,
    PARTICLE_BREAK_1 = 0x1B,
    PARTICLE_BREAK_2 = 0x1C,
    PARTICLE_BREAK_3 = 0x1D,
    PARTICLE_PIECES = 0x1E
};

const CollisionMgr::PointSensor Projectile::mummipokeyStoneSideSensor(CollisionMgr::SENSOR_POINT, FX32(4), 0);
const CollisionMgr::PointSensor Projectile::mummipokeyStoneTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(4));
const CollisionMgr::PointSensor Projectile::mummipokeyStoneBottomSensor(CollisionMgr::SENSOR_POINT, 0, FX32(-4));
const FxRect Projectile::mummipokeyStoneActiveBox = { 0, FX32(8), FX32(16), FX32(16) };
const AcConfig Projectile::mummipokeyStoneAcConfig = {
    { 0, 0, FX32(6), FX32(6) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, NULL
};

Projectile::CollisionSide Projectile::updateMummipokeyStoneCollisionMgr()
{
    CollisionMgr::Result result = collisionManager.updateCombined(&position, &velocity, (s8*)&playerID,
        &mummipokeyStoneBottomSensor, &mummipokeyStoneTopSensor, &mummipokeyStoneSideSensor, &platformManager, 0);
    if (result & CollisionMgr::GROUND_ANY)
        return TOUCHES_GROUND;
    if (result & CollisionMgr::CEILING_ANY)
        return TOUCHES_CEILING;
    if (velocity.x > 0 && result & CollisionMgr::getWallMask(StageActor::RIGHT))
        return TOUCHES_WALL;
    if (velocity.x < 0 && result & CollisionMgr::getWallMask(StageActor::LEFT))
        return TOUCHES_WALL;
    return TOUCHES_NOTHING;
}

bool Projectile::updateMummipokeyStoneCollider()
{
    activeCollider.clearCollision();
    if (!(activeCollider.processAnonymous(position, mummipokeyStoneAcConfig, 0) & AC_BIT(GROUP_PLAYER)))
        return false;
    Player* player = activeCollider.getPlayer();
    if (player == NULL)
        return false;
    Vec3 place(position.x, position.y, PIECES_Z);
    if (player->getShellState() == SHELL_IDLE) {
        SND::playSFX(SFX_HITS_SHELL, &position);
        Particle::Handler::createSmokePuff(place);
    } else if (player->getShellState() == SHELL_SLIDING) {
        SND::playSFX(SFX_HITS_SHELL, &position);
        Particle::Handler::createSmokePuff(place);
    } else if (player->isMega()) {
        SND::playSFX(SFX_HIT, &position);
        Particle::Handler::createSmokePuff(place);
    } else if (!StageEntity::isBelowCamera(position.y, activeCollider, player->linkedPlayerID)) {
        fx32 floor = -PIECES_FLOOR - Stage::cameraY[Game::localPlayerID];
        Particle::Handler::createParticleBoss(PARTICLE_BREAK_1, place);
        Particle::Handler::createParticleBoss(PARTICLE_BREAK_2, place);
        Particle::Handler::createParticleBoss(PARTICLE_BREAK_3, place);
        Particle::Handler::createParticleBossSimpleCollisionY(PARTICLE_PIECES, place, &floor);
        hurtByNobody(*player);
    }
    return true;
}

bool Projectile::updateMummipokeyStone()
{
    if (updateStep == 0) {
        userWords[TRAIL_EMITTER] = 0;
        userWords[DUST_EMITTER] = 0;
        userWords[FLYING] = true;
        velocity.x = FX_Mul(FX_Cos(param), SPEED);
        velocity.y = FX_Mul(FX_Sin(param), SPEED);
        velocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        rotation.z += 0x400;
        Vec3 place = position;
        place.z = PIECES_Z;
        if (updateMummipokeyStoneCollisionMgr() != TOUCHES_NOTHING) {
            userWords[FLYING] = false;
            Particle::Handler::createParticleBoss(PARTICLE_BREAK_1, place);
            Particle::Handler::createParticleBoss(PARTICLE_BREAK_2, place);
            Particle::Handler::createParticleBoss(PARTICLE_BREAK_3, place);
            fx32 floor = -PIECES_FLOOR - Stage::cameraY[Game::localPlayerID];
            Particle::Handler::createParticleBossSimpleCollisionY(PARTICLE_PIECES, place, &floor);
            SND::playSFX(SFX_BREAKS, &position);
            destroy();
        } else if (updateMummipokeyStoneCollider()) {
            userWords[FLYING] = false;
            destroy();
        } else if (Stage::isOutsidePlayerRange(position, mummipokeyStoneActiveBox, viewID)
                || StageEntity::isOutOfView(position, mummipokeyStoneActiveBox, viewID)) {
            userWords[FLYING] = false;
            destroy();
        }
        if (userWords[FLYING]) {
            Vec3 direction = velocity;
            direction = direction.normalize();
            VecFx16 backwards;
            backwards.x = -direction.x;
            backwards.y = -direction.y;
            backwards.z = -direction.z;
            place = position;
            userWords[TRAIL_EMITTER] = Particle::Handler::runEmitterBoss(userWords[TRAIL_EMITTER], PARTICLE_TRAIL, place,
                &backwards, NULL, NULL, Particle::ControllerManual::getHandlerController());
            place = position;
            userWords[DUST_EMITTER] = Particle::Handler::runEmitterBoss(userWords[DUST_EMITTER], PARTICLE_DUST, place,
                &backwards, NULL, NULL, NULL);
        }
    }
    return true;
}

bool Projectile::renderMummipokeyStone()
{
    if (renderStep == 0)
        renderStep++;
    else
        Projectiles::renderSingle(*this);
    return true;
}

bool Projectile::createMummipokeyStone()
{
    modelID = MUMMIPOKEY_STONE;
    switchRender(&Projectile::renderMummipokeyStone);
    switchUpdate(&Projectile::updateMummipokeyStone);
    return true;
}

void MummipokeyStoneModel::render(Projectile& projectile)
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

bool MummipokeyStoneModel::create()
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

MummipokeyStoneModel::~MummipokeyStoneModel()
{
}

MummipokeyStoneModel::MummipokeyStoneModel()
{
}
