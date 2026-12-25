// ov121
#include "Actors/BigSpikedBall.hpp"
#include "Actors/SpikedBall.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x4BD };

enum {
    SFX_BALL_LAND = 0x6B,
    SFX_BIG_BALL_CRASH = 0x6C,
    SFX_BIG_BALL_ROLL = 0x6D
};

enum {
    PARTICLE_DUST = 0x83,
    PARTICLE_CRASH_RIGHT = 0x106,
    PARTICLE_CRASH_LEFT = 0x109
};

#define BREAKING_SENSOR (CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_BREAK_SOUND)

const CollisionMgr::LineSensorH BigSpikedBall::topSensor(BREAKING_SENSOR | CollisionMgr::SENSOR_THROUGH_BROKEN,
                                                         FX32(-20), FX32(19), FX32(48));
const CollisionMgr::LineSensorH BigSpikedBall::bottomSensor(BREAKING_SENSOR, FX32(-20), FX32(19), 0);
const CollisionMgr::LineSensorV BigSpikedBall::sideSensor(BREAKING_SENSOR | CollisionMgr::SENSOR_THROUGH_BROKEN,
                                                          FX32(4), FX32(44), FX32(24));
const fx16 BigSpikedBall::velocitiesX[3][2] = { { 0, 0 }, { FX32(1), FX32(-1) }, { FX32(1.5), FX32(-1.5) } };
const fx16 BigSpikedBall::slopeVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 BigSpikedBall::slopeAccelerationsX[CollisionMgr::STEEPNESS_COUNT] = { 0x10, 0x20, 0x40, 0x60, 0x80 };
const AcConfig BigSpikedBall::acConfig = {
    { 0, FX32(31), FX32(24), FX32(24) }, GROUP_ENTITY, ATTACK_ENTITY,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, 0, activeCallback
};

const ActorProfile BigSpikedBall::profile = { BigSpikedBall::construct, 0xB9, 0xE2, BigSpikedBall::loadResources };

void BigSpikedBall::onBlockHit()
{
}

s32 BigSpikedBall::onDestroy()
{
    return 1;
}

void BigSpikedBall::onCleanupResources()
{
}

s32 BigSpikedBall::onRender()
{
    Vec3 place(position);
    Vec3s angles(rotation);
    place.y += FX32(26);
    angles.z = rotation.z;
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool BigSpikedBall::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 BigSpikedBall::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (Stage::eventData[0] != 0 && (Stage::spawningEvents & Stage::events) != 0)
        return 0;
    u8 directionSetting = (settings & SpikedBall::SETTING_DIRECTION) >> SpikedBall::SETTING_DIRECTION_SHIFT;
    if (directionSetting < 2)
        direction = directionSetting ^ 1;
    else
        direction = getHorizontalDirectionToPlayer(position);
    if (settings & SpikedBall::SETTING_ONLY_TO_PLAYER) {
        s32 distanceX;
        getClosestPlayer(&distanceX, NULL);
        if (getDirectionOf(distanceX) != direction)
            return 0;
    }
    velocity.x = velocitiesX[settings & SpikedBall::SETTING_SPEED][direction];
    targetVelocity.x = velocity.x;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    rotation.y = 0;
    rotation.z = 0x2000;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeSize.x = 288;
    activeSize.y = 80;
    viewOffset.x = 0;
    viewOffset.y = 36;
    renderSize.x = 80;
    renderSize.y = 80;
    centerOffset.x = 0;
    centerOffset.y = FX32(32);
    centerOffset.z = 0;
    hitbox.x = 0;
    hitbox.y = FX32(26);
    hitbox.halfWidth = FX32(26);
    hitbox.halfHeight = FX32(26);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.config.rect = hitbox;
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.updateGroundCollision();
    groundCollision = collisionMgr.collisionResult & CollisionMgr::GROUND_ANY;
    bouncing = !(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY);
    switchState(&BigSpikedBall::mainState);
    collisionType = COLLISION_UNK1;
    return 1;
}

void BigSpikedBall::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    BigSpikedBall& ball = *(BigSpikedBall*)self.owner;
    StageActor& actor = *other.owner;
    if (actor.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)actor;
        if (isBelowCamera(ball.position.y, self, player.linkedPlayerID))
            return;
        if (ball.playerCollision(self, other))
            self.collisionState |= ActiveCollider::DONE;
        else
            player.dealDamage(ball, 0, FX32(4), DAMAGE_HIT);
    } else if (actor.actorType == ACTOR_STAGE_ENTITY) {
        u32 side = ball.isInFrontOfTarget(actor);
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)) && actor.id != BIG_SPIKED_BALL
            && actor.id != SpikedBall::SPIKED_BALL)
            return;
        if (actor.id == BIG_SPIKED_BALL) {
            ball.direction = side ^ 1;
            ball.velocity.x = -ball.velocity.x;
            SND::playSFX(SFX_BIG_BALL_CRASH, &ball.position);
        } else {
            StageEntity& entity = (StageEntity&)actor;
            entity.collisionDirection = side;
            entity.collisionType |= COLLISION_ENTITY;
            SND::playSFX(actor.id == SpikedBall::SPIKED_BALL ? SFX_BIG_BALL_CRASH : SFX_HIT, &ball.position);
        }
    }
}

bool BigSpikedBall::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        direction = velocity.x > 0 ? RIGHT : LEFT;
        groundCollision = collisionMgr.collisionResult & CollisionMgr::GROUND_ANY;
        collisionMgr.updateGroundCollision();
        if (bouncing) {
            updateBounce(FX32(0.1875), FX32(1), FX32(0.5));
            if (velocity.y == 0)
                bouncing = false;
        }
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            if (velocity.x != 0) {
                Vec3 place(position);
                place.z = FX32(512);
                dustEmitterID = Particle::Handler::runEmitter(dustEmitterID, PARTICLE_DUST, place, NULL, NULL, NULL, NULL);
            }
            if (velocity.y < FX32(-2))
                velocity.y = FX32(-2);
            updateVelocity();
            if (groundCollision == CollisionMgr::NOTHING) {
                SND::playSFX(SFX_BALL_LAND, &position);
                bouncing = true;
            }
        } else {
            accelH = 0;
        }
        if (updateTopSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
                bouncing = true;
            u16 frames = 30;
            Vec3 place(position.x, position.y + FX32(28), position.z);
            if (direction != RIGHT) {
                place.x -= FX32(24);
                Particle::Handler::createParticleLife(PARTICLE_CRASH_LEFT, place, &frames);
            } else {
                place.x += FX32(24);
                Particle::Handler::createParticleLife(PARTICLE_CRASH_RIGHT, place, &frames);
            }
            direction ^= 1;
            if (settings & SpikedBall::SETTING_BOUNCES)
                velocity.x = -velocity.x;
            else
                velocity.x = -velocity.x >> 1;
            targetVelocity.x = -targetVelocity.x;
            SND::playSFX(SFX_BIG_BALL_CRASH, &position);
        }
        rotation.z -= velocity.x >> 4;
        if (velocity.x != 0)
            SND::playSFXContinuous(SFX_BIG_BALL_ROLL, &position);
    }
    return true;
}

void BigSpikedBall::updateVelocity()
{
    u32 steepness = collisionMgr.getGroundSteepness();
    bool uphill = collisionMgr.isGroundUphillAbs();
    accelH = slopeAccelerationsX[steepness];
    if ((settings & SpikedBall::SETTING_SPEED) != 0)
        targetVelocity.x = velocitiesX[settings & SpikedBall::SETTING_SPEED][direction];
    else if (steepness != CollisionMgr::STEEPNESS_FLAT)
        targetVelocity.x = slopeVelocitiesX[uphill];
}

void BigSpikedBall::updateState()
{
    (this->*updateFunction)();
}

bool BigSpikedBall::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool BigSpikedBall::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool BigSpikedBall::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* BigSpikedBall::construct()
{
    return new BigSpikedBall;
}
