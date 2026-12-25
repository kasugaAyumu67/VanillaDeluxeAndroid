// ov068
#include "Actors/SpikeTop.hpp"
#include "Actors/GroundPound.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x58F,                 // the Buzzy Beetle's
    FILE_MODEL = 0x5E7
};

enum { OBJECT_HIT_BLOCK = 0xF0 };

#define CRAWL_SPEED FX32(0.25)
#define GRAVITY FX32(-0.1875)
#define BOX_DISTANCE FX32(8)                // from the surface to the middle of its collider

const u8 SpikeTop::backIndices[2] = { TRAIL_MIDDLE - TRAIL_REACH, TRAIL_MIDDLE + TRAIL_REACH };
const u8 SpikeTop::frontIndices[2] = { TRAIL_MIDDLE + TRAIL_REACH, TRAIL_MIDDLE - TRAIL_REACH };
const s16 SpikeTop::defeatedRotationSpeeds[2] = { 0x300, -0x300 };
const u8 SpikeTop::surfaceDirections[SURFACE_COUNT] = {
    CollisionMgr::UP, CollisionMgr::LEFT, CollisionMgr::DOWN, CollisionMgr::RIGHT
};
const s16 SpikeTop::defeatedMegaRotationSpeeds[2] = { 0xC00, -0xC00 };
const s16 SpikeTop::crossAngles[2] = { 0x4000, -0x4000 };
const fx32 SpikeTop::crawlSpeeds[2] = { CRAWL_SPEED, -CRAWL_SPEED };
const CollisionMgr::PointSensor SpikeTop::sensor(CollisionMgr::SENSOR_POINT, 0, 0);
const s32 SpikeTop::viewOffsetsX[SURFACE_COUNT] = { 0, -8, 0, 8 };
const s32 SpikeTop::viewOffsetsY[SURFACE_COUNT] = { 8, 0, -8, 0 };
const fx32 SpikeTop::directionsY[SURFACE_COUNT] = { 0, FX32(1), 0, FX32(-1) };
const fx32 SpikeTop::positionOffsetsX[SURFACE_COUNT] = { 0, FX32(8), 0, FX32(-9) };
const fx32 SpikeTop::positionOffsetsY[SURFACE_COUNT] = { 0, FX32(8), FX32(17), FX32(8) };
const fx32 SpikeTop::crawlOffsetsX[SURFACE_COUNT] = { FX32(7), 0, FX32(-7), 0 };
const fx32 SpikeTop::crawlOffsetsY[SURFACE_COUNT] = { 0, FX32(-7), 0, FX32(7) };
const AcConfig SpikeTop::acConfig = {
    { 0, FX32(8), FX32(6), FX32(6) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0,
    damagePlayerCallback
};

const ActorProfile SpikeTop::profile = { construct, 0x93, 0xAA, loadResources };
fx32 SpikeTop::directionsX[SURFACE_COUNT] = { FX32(1), 0, FX32(-1), 0 };

void SpikeTop::onBlockHit()
{
}

void SpikeTop::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    s16 angle = rotation.y;
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    rotation.y = angle;
}

bool SpikeTop::updateDefeatedMega()
{
    if (moveDirection != 0)
        rotation.x -= defeatedMegaRotationSpeeds[direction];
    else
        rotation.x += defeatedMegaRotationSpeeds[direction];
    applyVelocity();
    updateVerticalVelocity();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool SpikeTop::updateDefeated()
{
    if (moveDirection != 0)
        rotation.x -= defeatedRotationSpeeds[direction];
    else
        rotation.x += defeatedRotationSpeeds[direction];
    updateVerticalVelocity();
    applyMovement();
    updateLiquids(GRAVITY);
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool SpikeTop::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

void SpikeTop::entityCollision(ActiveCollider& self, StageActor& actor)
{
    if (actor.id == OBJECT_HIT_BLOCK) {
        collisionDirection = getDirectionOf(self.intersectionDistX[GROUP_ENTITY]);
        getScorePointsRegular(1, 0, FX32(24), 0);
        SND::playSFX(SFX_HIT, &position);
        collisionType |= COLLISION_ENTITY;
        return;
    }
    // It turns around when the other one is ahead.
    fx32 speed, distance;
    if (surface & ON_SIDES) {
        speed = velocity.y;
        distance = self.intersectionDistY[GROUP_ENTITY];
    } else {
        speed = velocity.x;
        distance = self.intersectionDistX[GROUP_ENTITY];
    }
    if ((speed < 0 && distance > 0) || (speed > 0 && distance < 0))
        switchState(&SpikeTop::turnState, NULL);
}

bool SpikeTop::updateMain()
{
    if (isMegaGroundPounded(viewID)) {
        onMegaGroundPound();
        return true;
    }
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 SpikeTop::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    applyFireballWiggle();
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::rotateY(Game::modelMatrix, crossAngles[moveDirection] - angle.y);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::rotateY(Game::modelMatrix, angle.y - crossAngles[moveDirection]);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

void SpikeTop::onCleanupResources()
{
}

s32 SpikeTop::onDestroy()
{
    return true;
}

bool SpikeTop::turnState(void* arg)
{
    if (updateStep == 0) {
        collisionMgr.updateAttachedDirection(trail[backIndex]);
        surface = collisionMgr.surfaceDirection;
        moveDirection = collisionMgr.moveDirection;
        trailStep = unitDirection[moveDirection];
        u8 front = frontIndex;
        frontIndex = backIndex;
        backIndex = front;
        rotation.x = -rotation.x;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        rotation.y += directionalRotationYVelocity[moveDirection];
        if (rotation.y == directionalRotationY[moveDirection])
            switchState(&SpikeTop::crawlState, NULL);
    }
    return true;
}

inline void SpikeTop::loseSurface()
{
    velH = 0;
    activeCollider.unlink();
    targetVelocity.y = FX32(-4);
    SND::playSFX(SFX_HIT, &position);
    direction = (position.x & HALF_TILE) >> 15 ^ 1;     // away from the middle of the tile it was on
    getScorePointsRegular(1, 0, FX32(24), 0);
    defeat(directionalDefeatedHVelocity[direction], FX32(3), GRAVITY, 0);
}

// Takes the next step on the trail and looks along it.
inline void SpikeTop::followTrail()
{
    frontIndex += trailStep;
    ownIndex += trailStep;
    backIndex += trailStep;
    frontIndex &= TRAIL_LENGTH - 1;
    ownIndex &= TRAIL_LENGTH - 1;
    backIndex &= TRAIL_LENGTH - 1;
    trail[frontIndex].x = crawlPosition.x;
    trail[frontIndex].y = crawlPosition.y;
    position.x = trail[ownIndex].x;
    position.y = trail[ownIndex].y;
}

bool SpikeTop::crawlState(void* arg)
{
    if (updateStep == 0) {
        velH = crawlSpeeds[moveDirection];
        updateStep++;
    } else if (updateStep != -1 && velH != 0) {
        velocity.x = FX_Mul(velH, FX_Cos(collisionMgr.surfaceAngle));
        velocity.y = FX_Mul(velH, FX_Sin(collisionMgr.surfaceAngle));
        velocity.z = 0;
        VEC_Add(&crawlPosition, &velocity, &crawlPosition);
        if (!collisionMgr.updateAttached()) {
            loseSurface();
            return true;
        }
        followTrail();
        // The quarter turn that is closest.
        if (moveDirection != 0)
            surface = ((u16)rotation.x + 0x2000 & 0xC000) >> 14;
        else
            surface = (0x2000 - rotation.x & 0xC000) >> 14;
        model.update();
        const Vec2& back = trail[backIndex];
        if (moveDirection != 0) {
            rotation.x = FX_Atan2Idx(back.y - crawlPosition.y, back.x - crawlPosition.x);
            activeCollider.rotatePosition(rotation.x, 0, BOX_DISTANCE);
        } else {
            rotation.x = FX_Atan2Idx(back.y - crawlPosition.y, crawlPosition.x - back.x);
            activeCollider.rotatePosition(-rotation.x, 0, BOX_DISTANCE);
        }
        viewOffset.x = activeCollider.config.rect.x >> 12;
        viewOffset.y = activeCollider.config.rect.y >> 12;
    }
    return true;
}

bool SpikeTop::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool SpikeTop::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool SpikeTop::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    return true;
}

s32 SpikeTop::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    surface = (settings & SETTING_SURFACE) >> SETTING_SURFACE_SHIFT;
    moveDirection = settings & SETTING_MOVE_DIRECTION;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.y = directionalRotationY[moveDirection];
    position.x += positionOffsetsX[surface];
    position.y += positionOffsetsY[surface];
    if (CollisionMgr::getSolidTileType(position.x, position.y) == 0)
        return 0;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    activeSize.x = 48;
    activeSize.y = 48;
    viewOffset.x = viewOffsetsX[surface];
    viewOffset.y = viewOffsetsY[surface];
    renderSize.x = 16;
    renderSize.y = 16;

    collisionMgr.init(this, &sensor, &sensor, &sensor, NULL);
    crawlPosition.x = position.x + crawlOffsetsX[surface];
    crawlPosition.y = position.y + crawlOffsetsY[surface];
    crawlPosition.z = position.z;
    collisionMgr.linkedPosition = &crawlPosition;
    collisionMgr.attachToTile(surfaceDirections[surface], moveDirection);
    rotation.x = collisionMgr.surfaceAngle;
    if (moveDirection == 0)
        rotation.x = -rotation.x;

    // As if it had come along here already: a straight way of 16 pixels, with it in the middle.
    trailStep = unitDirection[moveDirection];
    frontIndex = frontIndices[moveDirection];
    ownIndex = TRAIL_MIDDLE;
    backIndex = backIndices[moveDirection];
    fx32 x = position.x - directionsX[surface] * 8;
    fx32 y = position.y - directionsY[surface] * 8;
    for (s32 i = 0; i < TRAIL_LENGTH; i++) {
        trail[i].x = x;
        trail[i].y = y;
        x += FX_Mul(directionsX[surface], CRAWL_SPEED);
        y += FX_Mul(directionsY[surface], CRAWL_SPEED);
    }
    crawlPosition.x = trail[frontIndex].x;
    crawlPosition.y = trail[frontIndex].y;
    position.x = trail[ownIndex].x;
    position.y = trail[ownIndex].y;
    switchState(&SpikeTop::crawlState, NULL);
    return true;
}

Object* SpikeTop::construct()
{
    return new SpikeTop;
}
