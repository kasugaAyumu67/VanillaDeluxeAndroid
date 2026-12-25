// ov096
#include "Actors/RollingWheelLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_AXLE_MODEL = 0x587,
    FILE_SEAT_TEXTURES = 0x588
};

#define SEAT_WIDTH FX32(32)
#define SEAT_HEIGHT FX32(8)
#define SEAT_HALF_WIDTH FX32(20)            // of the platform: a little wider

enum {
    WHEEL_RADIUS = 32,                      // pixels
    START_ANGLE = -0x1000,
    BOTTOM_ANGLE = -0x4000,
    BOTTOM_WIDTH = 0x200,
    TOP_WIDTH = 0x200,

    TURN_ACCELERATION = 12,
    TURN_FRICTION = 4,
    TURN_SPEED_MAX = 0x100,
    SETTLE_SPEED = 0x48                     // with the player almost at the bottom
};

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const ActorProfile RollingWheelLift::profile = {
    RollingWheelLift::construct, 0xB7, 0xDE, RollingWheelLift::loadResources
};

s32 RollingWheelLift::onDestroy()
{
    removeSeats();
    return 1;
}

s32 RollingWheelLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool RollingWheelLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    updateSeats();
    return true;
}

s32 RollingWheelLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    picture.setup(0);
    startPosition.x = position.x;
    startPosition.y = position.y;
    startPosition.z = position.z;
    wheelAngle = START_ANGLE;
    turnSpeed = 0;
    initSeats();
    placeSeats();
    rememberPositions();
    onLine = (settings & SETTING_ON_LINE) >> 20;
    updateFunction = NULL;
    needsEvent = settings & SETTING_EVENT;
    if (needsEvent)
        switchState(&RollingWheelLift::hiddenState, NULL);
    else
        switchState(&RollingWheelLift::rollState, NULL);
    return 1;
}

bool RollingWheelLift::rollState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        position.x = startPosition.x;
        position.y = startPosition.y;
        position.z = startPosition.z;
        wheelAngle = START_ANGLE;
        turnSpeed = 0;
        if (onLine) {
            line.create(Vec2(position.x, position.y), 0, true);
            line.start();
        }
        linkSeats();
        renderFunction = &RollingWheelLift::renderAll;
    } else if (updateStep != -1) {
        if (needsEvent && !(Stage::events & eventMask)) {
            switchState(&RollingWheelLift::hiddenState, NULL);
            return true;
        }
        Vec3 oldPosition(position);
        s16 oldAngle = wheelAngle;
        bool followsLine = onLine;
        updateTurnSpeed();
        if (turnSpeed < -TURN_SPEED_MAX)
            turnSpeed = -TURN_SPEED_MAX;
        else if (turnSpeed > TURN_SPEED_MAX)
            turnSpeed = TURN_SPEED_MAX;
        wheelAngle += turnSpeed;
        fx32 speed = -turnSpeed << 3;
        if (!followsLine) {
            position.x += speed;
        } else {
            line.setSpeed(speed);
            line.update();
            Vec2 place = line.getPosition();
            position.x = place.x;
            position.y = place.y;
        }
        placeSeats();
        if (isBlocked()) {
            wheelAngle = oldAngle;
            turnSpeed = 0;
            position.x = oldPosition.x;
            position.y = oldPosition.y;
            position.z = oldPosition.z;
            placeSeats();
            if (followsLine)
                line.setPosition(Vec2(oldPosition.x, oldPosition.y));
        }
        updateSplashes();
        rememberPositions();
    }
    return true;
}

bool RollingWheelLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &RollingWheelLift::renderNothing;
        unlinkSeats();
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&RollingWheelLift::rollState, NULL);
    }
    return true;
}

void RollingWheelLift::updateTurnSpeed()
{
    s16 angle;
    if (!getPlayerAngle(&angle)) {
        slowDown();
        return;
    }
    angle -= BOTTOM_ANGLE;
    if (angle < -BOTTOM_WIDTH && angle > -(0x8000 - TOP_WIDTH)) {
        turnSpeed += TURN_ACCELERATION;
        slowDown();
        return;
    }
    if (angle > BOTTOM_WIDTH && angle < 0x8000 - TOP_WIDTH) {
        turnSpeed -= TURN_ACCELERATION;
        slowDown();
        return;
    }
    if ((u16)(s16)(angle - (0x8000 - TOP_WIDTH)) <= TOP_WIDTH * 2) {
        slowDown();
        return;
    }
    if ((u16)(s16)(turnSpeed + SETTLE_SPEED) > SETTLE_SPEED * 2)
        return;
    s16 speed;
    if (angle < 0) {
        speed = SETTLE_SPEED;
        angle += SETTLE_SPEED;
        if (angle > 0)
            speed -= angle;
    } else {
        speed = -SETTLE_SPEED;
        angle -= SETTLE_SPEED;
        if (angle < 0)
            speed -= angle;
    }
    turnSpeed = speed;
}

void RollingWheelLift::slowDown()
{
    s32 speed = turnSpeed;
    if (speed < 0) {
        speed += TURN_FRICTION;
        if (speed > 0)
            speed = 0;
    } else {
        speed -= TURN_FRICTION;
        if (speed < 0)
            speed = 0;
    }
    turnSpeed = speed;
}

bool RollingWheelLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool RollingWheelLift::switchState(StateFunction function, void* arg)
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

void RollingWheelLift::renderAll()
{
    NNS_G3dGeFlushBuffer();
    renderSeats();
    Vec3 place(position);
    place.z -= FX32(0.25);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, wheelAngle);
    axle.matrix = Game::modelMatrix;
    static const Vec3 fullSize(FX32(1), FX32(1), FX32(1));
    axle.draw(&fullSize);
}

void RollingWheelLift::renderNothing()
{
}

void RollingWheelLift::linkSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++)
        seat->platform.link();
}

void RollingWheelLift::unlinkSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++)
        seat->platform.unlink();
}

void RollingWheelLift::updateSplashes()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        Vec3 place(seat->position.x, seat->position.y - SEAT_HEIGHT, position.z);
        Vec3 lastPlace(seat->lastPosition.x, seat->lastPosition.y - SEAT_HEIGHT, position.z);
        checkLiquidCollision(place, lastPlace, 1, true);
    }
}

bool RollingWheelLift::isBlocked()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        Vec2 place(seat->position.x, seat->position.y);
        place.x -= SEAT_WIDTH / 2;
        if (isSolid(place))
            return true;
        place.x += SEAT_WIDTH;
        if (isSolid(place))
            return true;
    }
    return false;
}

bool RollingWheelLift::getPlayerAngle(s16* angle)
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        for (PlatformMgr* manager = seat->platform.managers; manager != NULL; manager = manager->next) {
            if (manager->owner->actorType == ACTOR_PLAYER) {
                *angle = seat->angle;
                return true;
            }
        }
    }
    return false;
}

void RollingWheelLift::rememberPositions()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        seat->lastPosition.x = seat->position.x;
        seat->lastPosition.y = seat->position.y;
    }
}

void RollingWheelLift::placeSeats()
{
    s32 angle = (u16)wheelAngle;
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        u16 seatAngle = angle;
        angle += 0x4000;
        seat->position.x = FX_Cos(seatAngle) * WHEEL_RADIUS;
        seat->position.y = FX_Sin(seatAngle) * WHEEL_RADIUS;
        seat->platform.center.x = seat->position.x;
        seat->platform.center.y = seat->position.y;
        seat->position.x += position.x;
        seat->position.y += position.y;
        seat->angle = seatAngle;
    }
}

void RollingWheelLift::renderSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        Vec3 place(seat->position.x, seat->position.y, position.z);
        place.x = toWholePixels(place.x);
        place.y = toWholePixels(place.y);
        G3_LoadMtx43(&Game::viewMatrix);
        static const Vec3 offset(-SEAT_WIDTH / 2, SEAT_HEIGHT, 0);
        picture.render(place, offset, SEAT_WIDTH, 0);
    }
}

void RollingWheelLift::updateSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++)
        seat->platform.follow();
}

void RollingWheelLift::removeSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++)
        seat->platform.unlink();
}

void RollingWheelLift::initSeats()
{
    for (Seat* seat = seats; seat < seats + SEAT_COUNT; seat++) {
        seat->platform.init(this, 0, 0, SEAT_HEIGHT, SEAT_HALF_WIDTH, -SEAT_HALF_WIDTH, 0, 0, NULL);
        seat->position.x = position.x;
        seat->position.y = position.y;
        seat->lastPosition.x = seat->position.x;
        seat->lastPosition.y = seat->position.y;
        seat->angle = 0;
    }
}

bool RollingWheelLift::isSolid(const Vec2& place)
{
    return (CollisionMgr::getTileType(place.x, place.y) & TILE_SOLID) != 0;
}

bool RollingWheelLift::onPrepareResources()
{
    if (!axle.create(FS::Cache::getFile(FILE_AXLE_MODEL), 0, 0))
        return false;
    return picture.load(FILE_SEAT_TEXTURES);
}

bool RollingWheelLift::loadResources()
{
    FS::Cache::loadFile(FILE_AXLE_MODEL, false);
    LiftPicture::loadFile(FILE_SEAT_TEXTURES);
    return resetDepth();
}

Object* RollingWheelLift::construct()
{
    return new RollingWheelLift;
}
