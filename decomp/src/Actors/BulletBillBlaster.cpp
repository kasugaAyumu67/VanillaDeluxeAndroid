// ov042
#include "Actors/BulletBillBlaster.hpp"
#include "Actors/BulletBill.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {
    FILE_STAND_MODEL = FS_EXT_FILE_ID(0x52F, 0xC705),
    FILE_BODY_MODEL = FS_EXT_FILE_ID(0x530, 0xC706),
    FILE_CANNON_MODEL = FS_EXT_FILE_ID(0x531, 0xC707),
    FILE_BANZAI_CANNON_ANIMATION = 0x58C,
    FILE_BANZAI_CANNON_MODEL = 0x58D,
    FILE_BANZAI_STAND_MODEL = 0x58E
};

enum { SFX_BREAK = 0x171 };

enum {
    FIRST_SHOT_TIME = 48,
    SHOT_TIME = 192,
    AFTER_SHOT_TIME = 32,                       // it doesn't even count down
    MAX_BULLET_BILLS = 10,
    MAX_BULLET_BILLS_VS = 4,
    SHARDS_TIME = 600
};

#define SHARD_GRAVITY FX32(0.21875)
#define SHARD_FALL_SPEED FX32(-4)
#define SHARD_ROTATION_SPEED 0x1000
#define CANNON_SCALE_STEP FX32(0.0625)

const u32 BulletBillBlaster::resourceHeapSizes[2] = { 0x60, 0x40 };
const fx32 BulletBillBlaster::verticalShootOffsets[2] = { FX32(48), FX32(24) };
const fx32 BulletBillBlaster::shardAccelerationsX[2] = { FX32(0.0625), FX32(-0.0625) };
const fx32 BulletBillBlaster::shardVelocitiesY[SHARD_VELOCITY_COUNT] = { FX32(4), FX32(3.5), FX32(3), FX32(4.5) };
const fx32 BulletBillBlaster::shardVelocitiesX[SHARD_VELOCITY_COUNT][2] = {
    { FX32(-7), FX32(7) }, { FX32(-6), FX32(6) }, { FX32(-6.5), FX32(6.5) }, { FX32(-7.5), FX32(7.5) }
};

const BulletBillBlaster::StateFunction BulletBillBlaster::sDestroyed = &BulletBillBlaster::updateDefeated;
const BulletBillBlaster::StateFunction BulletBillBlaster::sMain = &BulletBillBlaster::mainState;

const ActorProfile BanzaiBillBlaster::profile = {
    BanzaiBillBlaster::construct, 0xF9, 0x25, BanzaiBillBlaster::loadResources
};
const ActorProfile BulletBillBlaster::profile = { construct, 0xF8, 0x24, loadResources };

inline void BulletBillBlaster::drawPiece(Model& model, const Vec3& position, const Vec3s& rotation, const Vec3& scale)
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
}

inline void BulletBillBlaster::slowDown(fx32& velocityX)
{
    velocityX += shardAcceleration;
    if (megaCollisionDirection != RIGHT) {
        if (velocityX <= 0)
            velocityX = 0;
    } else {
        if (velocityX >= 0)
            velocityX = 0;
    }
}

inline fx32 BulletBillBlaster::getRandomShardVelocityX() const
{
    return shardVelocitiesX[Net::getRandomBelow(SHARD_VELOCITY_COUNT)][megaCollisionDirection];
}

inline fx32 BulletBillBlaster::getRandomShardVelocityY()
{
    return shardVelocitiesY[Net::getRandomBelow(SHARD_VELOCITY_COUNT)];
}

inline void BulletBillBlaster::setCannonScale(fx32 target)
{
    cannonScaleStep = CANNON_SCALE_STEP;
    cannonScaleTarget = target;
}

static inline void fallShard(fx32& velocityY)
{
    velocityY -= SHARD_GRAVITY;
    if (velocityY <= SHARD_FALL_SPEED)
        velocityY = SHARD_FALL_SPEED;
}

static inline void useOwnLight(Model& model)
{
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
}

// Of the tile whose lower edge is at y.
static inline u16 getTileY(fx32 y)
{
    return -TILE_CORNER(TILE_PIXEL(y + TILE_SIZE));
}

s32 BulletBillBlaster::onDestroy()
{
    collider.unlink();
    return true;
}

void BulletBillBlaster::onCleanupResources()
{
}

s32 BulletBillBlaster::onRender()
{
    Vec3s angle(rotation);
    Vec3 place(position);
    Vec3 size(scale);
    wrapPosition(place, &angle, true);

    if (!shootsBulletBills) {
        place.z -= FX32(1);
        drawPiece(bodyModel, place, rotation, size);
        size = cannonScale;
        drawPiece(banzaiCannonModel, place, rotation, size);
        return true;
    }
    if (broken) {
        for (u8 i = 0; i < height; i++) {
            place.x = bodyPositions[i].x;
            place.y = bodyPositions[i].y;
            angle = bodyRotations[i];
            wrapPosition(place, &angle, true);
            drawPiece(bodyModel, place, angle, size);
        }
        place.x = standPosition.x;
        place.y = standPosition.y;
        angle = standRotation;
        wrapPosition(place, &angle, true);
        drawPiece(standModel, place, angle, size);
        place.x = cannonPosition.x;
        place.y = cannonPosition.y;
        angle = cannonRotation;
        wrapPosition(place, &angle, true);
        drawPiece(cannonModel, place, angle, size);
        return true;
    }
    place.y += size.y * 8;
    for (u8 i = 0; i < height; i++) {
        drawPiece(bodyModel, place, rotation, size);
        place.y += size.y * 16;
    }
    drawPiece(standModel, place, rotation, scale);
    size = cannonScale;
    place.z -= FX32(1);
    place.y += scale.y * 16;
    drawPiece(cannonModel, place, rotation, size);
    return true;
}

s32 BulletBillBlaster::onUpdate()
{
    updateState();
    updateBulletShotScale();
    collider.updatePosition();
    if (!broken)
        destroyInactive(0);
    megaCollided = false;
    megaPlayerIDs[0] = -1;
    megaPlayerIDs[1] = -1;
    return true;
}

s32 BulletBillBlaster::onCreate()
{
    shootsBulletBills = id == BULLET_BILL_BLASTER;
    if (!prepareResourcesSafe(resourceHeapSizes[shootsBulletBills], Memory::gameHeapPtr))
        return 0;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    position.y -= FX32(1);
    useOwnLight(bodyModel);
    if (shootsBulletBills) {
        useOwnLight(cannonModel);
        useOwnLight(standModel);
    } else {
        useOwnLight(banzaiCannonModel);
        banzaiCannonModel.init(0, FrameCtrl::ONCE, FX32(1), 0);
    }

    unkA20 = settings & SETTING_UNK0;
    height = settings >> SETTING_HEIGHT_SHIFT & 0xF;
    shootDirection = settings >> SETTING_DIRECTION_SHIFT & 0xF;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    cannonRotation.x = 0;
    cannonRotation.y = 0;
    cannonRotation.z = 0;
    standRotation.x = 0;
    standRotation.y = 0;
    standRotation.z = 0;
    for (u8 i = 0; i < BODY_COUNT; i++) {
        bodyRotations[i].x = 0;
        bodyRotations[i].y = 0;
        bodyRotations[i].z = 0;
    }
    broken = false;
    megaCollided = false;

    fx32 bodyHeight = 0;
    if (!shootsBulletBills) {
        height = 0;
        position.x -= FX32(8);
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        setCannonScale(scale.x * 20 / 16);
    } else {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        if (height != 0)
            bodyHeight = height * TILE_SIZE;
        setCannonScale(scale.x * 24 / 16);
    }
    cannonScale.x = scale.x;
    cannonScale.y = scale.x;
    cannonScale.z = scale.x;
    cannonScaleValue = cannonScale.x;
    cannonShrinks = false;
    shotStep = SHOT_NONE;

    if (!shootsBulletBills) {
        colliderInfo.left = FX32(-32);
        colliderInfo.top = FX32(78);
        colliderInfo.right = FX32(32);
        colliderInfo.bottom = 0;
    } else {
        colliderInfo.left = FX32(-8);
        colliderInfo.top = bodyHeight + FX32(33);
        colliderInfo.right = FX32(8);
        colliderInfo.bottom = 0;
    }
    colliderInfo.topCallback = topCollision;
    colliderInfo.bottomCallback = NULL;
    colliderInfo.sideCallback = sideCollision;
    colliderScale = scale;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    if (shootsBulletBills) {
        collider.tileType = TILE_BREAKABLE;
        collider.optionFlag = Collider::NO_BREAK_PARTICLES;
    }
    collider.link();
    switchState(sMain);
    return true;
}

bool BulletBillBlaster::onPrepareResources()
{
    if (!shootsBulletBills) {
        void* modelFile = FS::Cache::getFile(FILE_BANZAI_CANNON_MODEL);
        if (!banzaiCannonModel.create(modelFile, FS::Cache::getFile(FILE_BANZAI_CANNON_ANIMATION), 0, 0, 0))
            return false;
        return bodyModel.create(FS::Cache::getFile(FILE_BANZAI_STAND_MODEL), 0, 0);
    }
    if (!cannonModel.create(FS::Cache::getFile(FILE_CANNON_MODEL), 0, 0))
        return false;
    if (!standModel.create(FS::Cache::getFile(FILE_STAND_MODEL), 0, 0))
        return false;
    return bodyModel.create(FS::Cache::getFile(FILE_BODY_MODEL), 0, 0);
}

bool BulletBillBlaster::updateDefeated()
{
    if (updateStep == 0) {
        updateStep++;
        Vec3 place(position);
        standPosition.x = place.x;
        cannonPosition.x = place.x;
        place.y += scale.y * 8;
        u16 tileX = TILE_CORNER(TILE_PIXEL(position.x - HALF_TILE));
        for (u8 i = 0; i < height; i++) {
            fx32 velocityX = getRandomShardVelocityX();
            bodyPositions[i].x = place.x;
            bodyPositions[i].y = place.y;
            bodyVelocities[i].x = velocityX;
            bodyVelocities[i].y = getRandomShardVelocityY();
            Stage::stageLayout->changeTile(tileX, getTileY(place.y), StageLayout::REPLACE_WITH_NOTHING);
            place.y += scale.y * 16;
        }
        standPosition.y = place.y;
        Stage::stageLayout->changeTile(tileX, getTileY(place.y), StageLayout::REPLACE_WITH_NOTHING);
        place.y += scale.y * 16;
        Stage::stageLayout->changeTile(tileX, getTileY(place.y), StageLayout::REPLACE_WITH_NOTHING);
        cannonPosition.y = place.y;
        cannonVelocity.x = getRandomShardVelocityX();
        standVelocity.x = getRandomShardVelocityX();
        cannonVelocity.y = getRandomShardVelocityY();
        standVelocity.y = getRandomShardVelocityY();
        shardAcceleration = shardAccelerationsX[megaCollisionDirection];
        SND::playSFX(SFX_BREAK, &place);
        broken = true;
        shardDestroyTimer = SHARDS_TIME;
        collider.unlink();
        permanentDestroy = true;
    } else if (updateStep != -1) {
        cannonRotation.z += SHARD_ROTATION_SPEED;
        standRotation.z += SHARD_ROTATION_SPEED;
        slowDown(cannonVelocity.x);
        slowDown(standVelocity.x);
        fallShard(cannonVelocity.y);
        fallShard(standVelocity.y);
        cannonPosition += cannonVelocity;
        standPosition += standVelocity;
        position.x = cannonPosition.x;
        position.y = cannonPosition.y;
        for (u8 i = 0; i < height; i++) {
            bodyRotations[i].z += SHARD_ROTATION_SPEED;
            slowDown(bodyVelocities[i].x);
            fallShard(bodyVelocities[i].y);
            bodyPositions[i] += bodyVelocities[i];
        }
        countDown(shardDestroyTimer);
        if (shardDestroyTimer == 0)
            destroy(permanentDestroy);
    }
    return true;
}

bool BulletBillBlaster::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        shootCooldown = FIRST_SHOT_TIME;
        unkA3D = 0;
    } else if (updateStep != -1) {
        if (megaCollided && shootsBulletBills) {
            s32 playerID;
            if (megaPlayerIDs[0] != -1)
                playerID = megaPlayerIDs[0];
            if (megaPlayerIDs[1] != -1)
                playerID = megaPlayerIDs[1];
            Game::addMegaDestructionScore(playerID, 100);
            switchState(sDestroyed);
        } else if (updateShoot()) {
            cooldownA = AFTER_SHOT_TIME;
        }
        if (!shootsBulletBills && banzaiBillShot) {
            if (banzaiCannonModel.finished())
                banzaiBillShot = false;
            banzaiCannonModel.update();
        }
    }
    return true;
}

bool BulletBillBlaster::updateShoot()
{
    if (cooldownA != 0)
        return false;
    if (shootCooldown != 0) {
        shootCooldown--;
        return false;
    }

    s32 max;
    if (shootsBulletBills)
        max = Game::getPlayerCount() == 2 ? MAX_BULLET_BILLS_VS : MAX_BULLET_BILLS;
    shootCooldown = SHOT_TIME;
    Vec3 place(position.x, position.y + verticalShootOffsets[shootsBulletBills], 0);
    if (height != 0)
        place.y += scale.y * (height * 16);

    u8 side;
    u32 bulletSettings;
    if (shootDirection == SHOOTS_TO_PLAYER) {
        bulletSettings = BulletBill::TO_PLAYER;
        side = getHorizontalDirectionToPlayer(position);
    } else if (shootDirection == SHOOTS_LEFT) {
        bulletSettings = BulletBill::FIXED | LEFT << BulletBill::SETTING_DIRECTION_SHIFT;
        side = LEFT;
    } else {
        bulletSettings = BulletBill::FIXED | RIGHT << BulletBill::SETTING_DIRECTION_SHIFT;
        side = RIGHT;
    }
    if (!shootsBulletBills)
        BulletBill::spawnBanzaiBill(place, bulletSettings);
    else if (BulletBill::spawnBulletBill(place, bulletSettings, max) == NULL)
        return false;

    place.z = FX32(256);
    if (!shootsBulletBills) {
        place.x = side != RIGHT ? position.x - FX32(32) : position.x + FX32(32);
        Particle::Handler::createParticle(0xDE, place);
        place.x = side != RIGHT ? place.x - FX32(8) : place.x + FX32(8);
        Particle::Handler::createParticle(0xDF, place);
        Particle::Handler::createParticle(0xE0, place);
        banzaiBillShot = true;
        banzaiCannonModel.setFrame(0);
    } else {
        place.x = side != RIGHT ? position.x - FX32(8) : position.x + FX32(8);
        Particle::Handler::createParticle(0xD0, place);
        Particle::Handler::createParticle(0xD1, place);
        cannonShrinks = false;
        shotStep = SHOT_SWELLS;
    }
    return true;
}

void BulletBillBlaster::updateBulletShotScale()
{
    if (shotStep == SHOT_NONE)
        return;
    if (shotStep == SHOT_SWELLS) {
        if (!cannonShrinks) {
            cannonScale.y += cannonScaleStep;
            if (cannonScale.y >= cannonScaleTarget) {
                cannonScale.y = cannonScaleTarget;
                cannonShrinks ^= 1;
            }
        } else {
            cannonScale.y -= cannonScaleStep;
            if (cannonScale.y <= cannonScaleValue) {
                cannonScale.y = cannonScaleValue;
                cannonShrinks = false;
                shotStep = SHOT_TREMBLES;
                trembleCount = 0;
            }
        }
        cannonScale.x = cannonScale.y;
        return;
    }
    if (cannonShrinks) {
        cannonScale.x = cannonScaleValue + FX32(0.25);
        cannonShrinks ^= 1;
        return;
    }
    cannonScale.x = cannonScaleValue;
    cannonShrinks ^= 1;
    trembleCount++;
    if (trembleCount >= 4) {
        cannonShrinks = false;
        shotStep = SHOT_NONE;
        trembleCount = 0;
    }
}

void BulletBillBlaster::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool BulletBillBlaster::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool BanzaiBillBlaster::loadResources()
{
    FS::Cache::loadFile(FILE_BANZAI_CANNON_MODEL, false);
    FS::Cache::loadFile(FILE_BANZAI_STAND_MODEL, false);
    FS::Cache::loadFile(FILE_BANZAI_CANNON_ANIMATION, false);
    BanzaiBill::loadResources();
    return true;
}

bool BulletBillBlaster::loadResources()
{
    FS::Cache::loadFile(FILE_STAND_MODEL, false);
    FS::Cache::loadFile(FILE_BODY_MODEL, false);
    FS::Cache::loadFile(FILE_CANNON_MODEL, false);
    BulletBill::loadResources();
    return true;
}

inline void BulletBillBlaster::collideWithMega(StageActor& other)
{
    megaPlayerIDs[other.linkedPlayerID] = other.linkedPlayerID;
    megaCollided = true;
    megaCollisionDirection = isInFrontOfTarget(other);
}

// Everything stands still, or the player changes.
static inline bool isFrozen()
{
    return Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY || Stage::requests & Stage::REQUEST_LOCK_PLAYER_0;
}

void BulletBillBlaster::sideCollision(StageActor& self, StageActor& other)
{
    BulletBillBlaster& blaster = static_cast<BulletBillBlaster&>(self);
    if (other.actorType != ACTOR_PLAYER)
        return;
    if (static_cast<Player&>(other).isMega() && blaster.shootsBulletBills) {
        if (!isFrozen())
            blaster.collideWithMega(other);
        return;
    }
    blaster.shootCooldown = SHOT_TIME;
}

void BulletBillBlaster::topCollision(StageActor& self, StageActor& other)
{
    BulletBillBlaster& blaster = static_cast<BulletBillBlaster&>(self);
    if (other.actorType != ACTOR_PLAYER)
        return;
    if (isFrozen())
        return;
    if (static_cast<Player&>(other).isMega() && blaster.shootsBulletBills) {
        blaster.collideWithMega(other);
        return;
    }
    blaster.shootCooldown = SHOT_TIME;
}

BulletBillBlaster::~BulletBillBlaster()
{
}

BulletBillBlaster::BulletBillBlaster()
{
}

Object* BanzaiBillBlaster::construct()
{
    return new BanzaiBillBlaster;
}

Object* BulletBillBlaster::construct()
{
    return new BulletBillBlaster;
}

BanzaiBillBlaster::~BanzaiBillBlaster()
{
}
