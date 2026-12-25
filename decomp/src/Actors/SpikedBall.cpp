// ov121
#include "Actors/SpikedBall.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x55D };

enum {
    SFX_BALL_ROLL = 0x6A,
    SFX_BALL_CRASH = 0x6B
};

enum {
    PARTICLE_DUST = 0xC9,
    PARTICLE_CRASH_RIGHT = 0x106,
    PARTICLE_CRASH_LEFT = 0x109
};

#define BREAKING_SENSOR (CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_BREAK_SOUND)

const CollisionMgr::LineSensorH SpikedBall::topSensor(BREAKING_SENSOR, FX32(-8), FX32(7), FX32(30));
const CollisionMgr::LineSensorH SpikedBall::bottomSensor(CollisionMgr::SENSOR_LINE, FX32(-8), FX32(7), 0);
const CollisionMgr::LineSensorV SpikedBall::sideSensor(BREAKING_SENSOR, FX32(8), FX32(23), FX32(14));
const fx16 SpikedBall::velocitiesX[3][2] = { { 0, 0 }, { FX32(1), FX32(-1) }, { FX32(1.5), FX32(-1.5) } };
const fx16 SpikedBall::slopeVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 SpikedBall::slopeAccelerationsX[CollisionMgr::STEEPNESS_COUNT] = { 0x10, 0x20, 0x40, 0x60, 0x80 };
const AcConfig SpikedBall::acConfig = {
    { 0, FX32(16), FX32(16), FX32(16) }, GROUP_ENTITY, ATTACK_ENTITY,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, 0, activeCallback
};

const ActorProfile SpikedBall::profile = { SpikedBall::construct, 0x67, 0xE0, SpikedBall::loadResources };

void SpikedBall::onBlockHit()
{
}

s32 SpikedBall::onDestroy()
{
    return 1;
}

void SpikedBall::onCleanupResources()
{
}

s32 SpikedBall::onRender()
{
    Vec3 place(position);
    Vec3s angles(rotation);
    place.y += renderY;
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool SpikedBall::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 SpikedBall::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (Stage::eventData[0] != 0 && (Stage::spawningEvents & Stage::events) != 0)
        return 0;
    u8 directionSetting = (settings & SETTING_DIRECTION) >> SETTING_DIRECTION_SHIFT;
    if (directionSetting < 2)
        direction = directionSetting ^ 1;
    else
        direction = getHorizontalDirectionToPlayer(position);
    if (settings & SETTING_ONLY_TO_PLAYER) {
        s32 distanceX;
        getClosestPlayer(&distanceX, NULL);
        if (getDirectionOf(distanceX) != direction)
            return 0;
    }
    rotation.y = 0;
    rotation.z = 0x2000;
    renderY = FX32(12);
    spikedBallID = (settings & SETTING_ID) >> SETTING_ID_SHIFT;
    velocity.x = velocitiesX[settings & SETTING_SPEED][direction];
    targetVelocity.x = velocity.x;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeSize.x = 256;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 32;
    renderSize.y = 32;
    centerOffset.x = 0;
    centerOffset.y = FX32(16);
    centerOffset.z = 0;
    hitbox.x = 0;
    hitbox.y = FX32(12);
    hitbox.halfWidth = FX32(12);
    hitbox.halfHeight = FX32(12);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.config.rect = hitbox;
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.updateGroundCollision();
    groundCollision = collisionMgr.collisionResult & CollisionMgr::GROUND_ANY;
    bouncing = !(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY);
    switchState(&SpikedBall::mainState);
    collisionType = COLLISION_UNK1;
    return 1;
}

void SpikedBall::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    SpikedBall& ball = *(SpikedBall*)self.owner;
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
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)) && actor.id != SPIKED_BALL)
            return;
        if (actor.id == SPIKED_BALL) {
            ball.direction = side ^ 1;
            if (side == getDirectionOf(ball.velocity.x)) {
                ball.velocity.x = -ball.velocity.x;
                SND::playSFX(SFX_BALL_CRASH, &ball.position);
            }
        } else {
            StageEntity& entity = (StageEntity&)actor;
            entity.collisionDirection = side;
            entity.collisionType |= COLLISION_ENTITY;
            SND::playSFX(SFX_HIT, &ball.position);
        }
    }
}

bool SpikedBall::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (spikedBallID != 0 && !triggered) {
            updateVerticalVelocity();
            position.y += velocity.y;
            if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
                velocity.y = 0;
            return true;
        }
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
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
                SND::playSFX(SFX_BALL_CRASH, &position);
                bouncing = true;
            }
        } else {
            accelH = 0;
        }
        if (updateTopSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (velocity.x > 0)
            direction = RIGHT;
        else if (velocity.x < 0)
            direction = LEFT;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
                bouncing = true;
            u16 frames = 20;
            Vec3 place(position.x, position.y + FX32(12), position.z);
            if (direction != RIGHT) {
                place.x -= FX32(12);
                Particle::Handler::createParticleLife(PARTICLE_CRASH_LEFT, place, &frames);
            } else {
                place.x += FX32(12);
                Particle::Handler::createParticleLife(PARTICLE_CRASH_RIGHT, place, &frames);
            }
            direction ^= 1;
            if (settings & SETTING_BOUNCES)
                velocity.x = -velocity.x;
            else
                velocity.x = -velocity.x >> 1;
            targetVelocity.x = -targetVelocity.x;
            SND::playSFX(SFX_BALL_CRASH, &position);
        }
        rotation.z -= velocity.x >> 2;
        if (velocity.x != 0) {
            renderY += FX32(0.25);
            if (renderY > FX32(14))
                renderY = FX32(14);
            SND::playSFXContinuous(SFX_BALL_ROLL, &position);
        }
    }
    return true;
}

void SpikedBall::updateVelocity()
{
    u32 steepness = collisionMgr.getGroundSteepness();
    bool uphill = collisionMgr.isGroundUphillAbs();
    accelH = slopeAccelerationsX[steepness];
    if ((settings & SETTING_SPEED) != 0)
        targetVelocity.x = velocitiesX[settings & SETTING_SPEED][direction];
    else if (steepness != CollisionMgr::STEEPNESS_FLAT)
        targetVelocity.x = slopeVelocitiesX[uphill];
}

void SpikedBall::updateState()
{
    (this->*updateFunction)();
}

bool SpikedBall::switchState(StateFunction function)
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

bool SpikedBall::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool SpikedBall::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* SpikedBall::construct()
{
    return new SpikedBall;
}
