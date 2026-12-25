// ov023
#include "Actors/FireSnake.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_FLAME = 0x4FC,
    FILE_FLAME_ANIMATION = 0x4FD,
    FILE_MODEL = 0x4FE,
    FILE_ANIMATION = 0x4FF
};

enum { WAIT_TIME = 16 };

#define GRAVITY FX32(-0.0625)
#define FALL_SPEED FX32(-4)

const s16 FireSnake::jumpVelocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 FireSnake::jumpVelocitiesY[2] = { FX32(2), FX32(2.5) };
const CollisionMgr::PointSensor FireSnake::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const AcConfig FireSnake::tailAcConfig = {
    { 0, FX32(4), FX32(4), FX32(4) }, GROUP_CHASER, ATTACK_NONE,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY), AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};
const AcConfig FireSnake::acConfig = {
    { 0, FX32(4), FX32(4), FX32(4) }, GROUP_CHASER, ATTACK_NONE,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const ActorProfile FireSnake::profile = { FireSnake::construct, 0x2E, 0x3C, FireSnake::loadResources };
const ActorProfile FireSnake::otherProfile = { FireSnake::constructOther, 0x6A, 0x7A, FireSnake::loadResources };

void FireSnake::defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY)
{
    StageEntity::defeatMega(velocityX, velocityY, accelY);
    updateStateID = UPDATE_MAIN;
    switchState(&FireSnake::defeatedState, NULL);
}

void FireSnake::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    updateStateID = UPDATE_MAIN;
    switchState(&FireSnake::defeatedState, NULL);
}

void FireSnake::onMegaWalkShockwave()
{
}

s32 FireSnake::onDestroy()
{
    unlinkTail();
    return 1;
}

s32 FireSnake::onRender()
{
    applyFireballWiggle();
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    renderTail();
    return 1;
}

bool FireSnake::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    turnToPlayer();
    frame++;
    fx32 animationFrame = (frame & 7) << 12;
    headAnimation.setFrame(animationFrame);
    flameAnimation.setFrame(animationFrame);
    updateTail();
    clearTailCollisions();
    return true;
}

s32 FireSnake::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    turnToPlayer();
    updateFunction = NULL;
    switchState(&FireSnake::jumpState, NULL);
    createTail();
    return 1;
}

bool FireSnake::defeatedState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        removeTail();
        velocity.x = 0;
        velocity.y = FX32(3);
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
    }
    return true;
}

bool FireSnake::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        waitTimer = WAIT_TIME;
    } else if (updateStep != -1) {
        waitTimer--;
        if (waitTimer == 0)
            switchState(&FireSnake::jumpState, NULL);
    }
    return true;
}

bool FireSnake::jumpState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        direction = getHorizontalDirectionToPlayer(position);
        fx32 velocityX = jumpVelocitiesX[direction];
        fx32 velocityY = jumpVelocitiesY[Net::getRandomBelow(2)];
        velocity.x = velocityX;
        velocity.y = velocityY;
        velocity.z = 0;
        targetVelocity.x = velocityX;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (velocity.y < 0 && collisionMgr.updateBottomSensor(false) != CollisionMgr::NOTHING)
            switchState(&FireSnake::waitState, NULL);
    }
    return true;
}

void FireSnake::turnToPlayer()
{
    s32 distanceX, distanceY;
    Vec2 way;
    if (getClosestPlayer(&distanceX, &distanceY) == NULL) {
        way.x = 0;
        way.y = 0;
    } else {
        way.x = distanceX << 12;
        way.y = distanceY << 12;
    }
    s16 angle = FX_Atan2Idx(way.y, way.x);
    rotation.x = -FX_Sin(angle);
    rotation.y = FX_Cos(angle);
}

void FireSnake::renderTail()
{
    fx32 z = position.z - FX32(32);
    for (s32 i = 0; i < TAIL_COUNT; i++) {
        Vec3 place(tailPositions[i].x, tailPositions[i].y, z);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        static const Vec3 size(FX32(1), FX32(1), FX32(1));
        flameModel.drawAt(Game::modelMatrix, &size);
        z -= FX32(1);
    }
}

void FireSnake::removeTail()
{
    unlinkTail();
}

void FireSnake::clearTailCollisions()
{
    for (s32 i = 0; i < TAIL_COUNT; i++)
        tailColliders[i].clearCollision();
}

void FireSnake::updateTail()
{
    s32 index = trailIndex++;
    trail[index & TRAIL_LENGTH - 1].x = position.x;
    trail[index & TRAIL_LENGTH - 1].y = position.y;
    for (s32 i = 0; i < TAIL_COUNT; i++) {
        index -= TAIL_DELAY;
        tailPositions[i].x = trail[index & TRAIL_LENGTH - 1].x;
        tailPositions[i].y = trail[index & TRAIL_LENGTH - 1].y;
    }
    for (s32 i = 0; i < TAIL_COUNT; i++) {
        tailColliders[i].config.rect.x = tailPositions[i].x - position.x;
        tailColliders[i].config.rect.y = tailPositions[i].y - position.y + FX32(4);
    }
}

void FireSnake::unlinkTail()
{
    for (s32 i = 0; i < TAIL_COUNT; i++)
        tailColliders[i].unlink();
}

void FireSnake::createTail()
{
    fillTrail();
    trailIndex = 0;
    for (s32 i = 0; i < TAIL_COUNT; i++) {
        tailPositions[i].x = position.x;
        tailPositions[i].y = position.y;
    }
    for (s32 i = 0; i < TAIL_COUNT; i++) {
        tailColliders[i].init(this, tailAcConfig, LAYER_FRONT);
        tailColliders[i].link();
    }
}

void FireSnake::fillTrail()
{
    fx32 x = position.x;
    fx32 y = position.y;
    for (s32 i = 0; i < TRAIL_LENGTH; i++) {
        trail[i].x = x;
        trail[i].y = y;
    }
}

bool FireSnake::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool FireSnake::switchState(StateFunction function, void* arg)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)(arg);
        }
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

bool FireSnake::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    if (!headAnimation.create(&model.renderObj, FS::Cache::getFile(FILE_ANIMATION), 0, model.texture))
        return false;
    headAnimation.setFrame(0);
    if (!flameModel.create(FS::Cache::getFile(FILE_FLAME), 0, 0))
        return false;
    if (!flameAnimation.create(&flameModel.renderObj, FS::Cache::getFile(FILE_FLAME_ANIMATION), 0, flameModel.texture))
        return false;
    flameAnimation.setFrame(0);
    return true;
}

bool FireSnake::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_FLAME, false);
    FS::Cache::loadFile(FILE_FLAME_ANIMATION, false);
    return true;
}

Object* FireSnake::construct()
{
    return new FireSnake;
}

Object* FireSnake::constructOther()
{
    return new FireSnake;
}
