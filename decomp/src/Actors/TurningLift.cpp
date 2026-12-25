// ov100
#include "Actors/TurningLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_RECTANGLE = 0x5C1,
    FILE_SQUARE = 0x5D7,
    FILE_TRIANGLE = 0x5ED
};

#define STEEPEST_SIDE 0x3F00                // to stand on
#define RIDER_PUSH 8
#define RIDDEN_FRICTION 2
#define RIDDEN_SPEED_MAX 0xA0

const LiftShape PolygonLift::noShape = { NULL, 0 };
const u8 TurningLift::stopTimes[2] = { 128, 64 };
const s16 TurningLift::stopSpeeds[2][2] = { { 0x180, -0x180 }, { 0x300, -0x300 } };
const s16 TurningLift::evenSpeeds[2][2] = { { 0x80, -0x80 }, { 0x100, -0x100 } };
const LiftShape RectangleLift::rectangle = { sides, SIDE_COUNT };
const LiftSide RectangleLift::sides[SIDE_COUNT] = {
    { FX32(16), FX32(32), FX32(-32), 0 }, { FX32(32), FX32(16), FX32(-16), 0x4000 },
    { FX32(16), FX32(32), FX32(-32), -0x8000 }, { FX32(32), FX32(16), FX32(-16), -0x4000 }
};
const LiftShape TriangleLift::triangle = { sides, SIDE_COUNT };
const LiftSide TriangleLift::sides[SIDE_COUNT] = {
    { FX32(13), FX32(24), FX32(-24), 0 }, { FX32(13), FX32(24), FX32(-24), 0x5555 },
    { FX32(13), FX32(24), FX32(-24), -0x5556 }
};
const LiftShape SquareLift::square = { sides, SIDE_COUNT };
const LiftSide SquareLift::sides[SIDE_COUNT] = {
    { FX32(24), FX32(24), FX32(-24), 0 }, { FX32(24), FX32(24), FX32(-24), 0x4000 },
    { FX32(24), FX32(24), FX32(-24), -0x8000 }, { FX32(24), FX32(24), FX32(-24), -0x4000 }
};
const ActorProfile RectangleLift::profile = { RectangleLift::construct, 0xB3, 0xDA, RectangleLift::loadResources };
const ActorProfile TriangleLift::profile = { TriangleLift::construct, 0xB4, 0xDB, TriangleLift::loadResources };
const ActorProfile SquareLift::profile = { SquareLift::construct, 0xB5, 0xDC, SquareLift::loadResources };

inline bool TurningLift::isEventOff() const
{
    return needsEvent && !(Stage::events & eventMask);
}

inline void TurningLift::setScale(fx32 factor)
{
    scale.x = factor;
    scale.y = factor;
    scale.z = factor;
}

inline void TurningLift::begin(StateFunction shownState, StateFunction hiddenState)
{
    if (needsEvent && !(Stage::spawningEvents & Stage::events)) {
        switchState(hiddenState, NULL);
    } else {
        appear();
        show();
        switchState(shownState, NULL);
    }
}

s32 PolygonLift::onDestroy()
{
    if (!created)
        return 1;
    if (sidePlatforms != NULL) {
        RotatingPlatform* end = sidePlatforms + shape->sideCount;
        for (RotatingPlatform* platform = sidePlatforms; platform < end; platform++)
            platform->unlink();
    }
    created = false;
    return 0;
}

bool PolygonLift::updateMain()
{
    const LiftSide* side = shape->sides;
    RotatingPlatform* end = sidePlatforms + shape->sideCount;
    for (RotatingPlatform* platform = sidePlatforms; platform < end; platform++, side++) {
        if (isSolid) {
            s16 angle = side->angle + rotation.z;
            if (angle >= -STEEPEST_SIDE && angle <= STEEPEST_SIDE) {
                platform->link();
                platform->angle = angle;
                platform->follow();
            } else {
                platform->unlink();
            }
        } else {
            platform->unlink();
        }
    }
    destroyInactive(0);
    return true;
}

Player** PolygonLift::findRiders()
{
    for (Player** rider = riders; rider < riders + 2; rider++)
        *rider = NULL;
    RotatingPlatform* end = sidePlatforms + shape->sideCount;
    for (RotatingPlatform* platform = sidePlatforms; platform < end; platform++) {
        for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
            StageActor* actor = manager->owner;
            if (actor->actorType == ACTOR_PLAYER && (u32)actor->linkedPlayerID < 2)
                riders[actor->linkedPlayerID] = (Player*)actor;
        }
    }
    return riders;
}

s32 PolygonLift::onCreate()
{
    collisionType = COLLISION_UNK1;
    created = true;
    shape = &noShape;
    sidePlatforms = NULL;
    isSolid = false;
    line.create(Vec2(position.x, position.y), 0, false);
    return 1;
}

void PolygonLift::clearPlatforms()
{
    sidePlatforms = NULL;
}

void PolygonLift::setupPlatforms(const LiftShape& liftShape, RotatingPlatform* platforms)
{
    shape = &liftShape;
    sidePlatforms = platforms;
    const LiftSide* side = liftShape.sides;
    RotatingPlatform* end = platforms + liftShape.sideCount;
    for (RotatingPlatform* platform = platforms; platform < end; platform++, side++) {
        platform->init(this, 0, 0, side->height, side->right, side->left, side->angle, 0, NULL);
        platform->modifier = TILE_MODIFIER_NO_SLIDING;
        platform->flags |= Platform::EXACT_RIGHT | Platform::EXACT_LEFT;
    }
}

PolygonLift::~PolygonLift()
{
}

bool TurningLift::updateMain()
{
    updateState(NULL);
    line.update();
    Vec2 place = line.getPosition();
    position.x = place.x;
    position.y = place.y;
    updateSize();
    return PolygonLift::updateMain();
}

s32 TurningLift::onCreate()
{
    if (!PolygonLift::onCreate())
        return 0;
    setScale(FX32(1));
    hide();
    if (settings & SETTING_LOWER)
        position.y -= HALF_TILE;
    spawnPosition = position;
    rotation.z = 0;
    needsEvent = Stage::spawningEvents != 0;
    followsLine = (settings & SETTING_FOLLOWS_LINE) != 0;
    if (followsLine)
        line.start();
    updateFunction = 0;

    u32 kind = (settings & SETTING_KIND) >> 8;
    bool isFast = (settings & SETTING_FAST) != 0;
    bool isClockwise = (settings & SETTING_CLOCKWISE) != 0;
    switch (kind) {
    case KIND_STOPS:
        side = 0;
        stopTime = stopTimes[isFast];
        turnSpeed = stopSpeeds[isFast][isClockwise];
        if (isClockwise)
            begin(&TurningLift::clockwiseStopState, &TurningLift::clockwiseHiddenState);
        else
            begin(&TurningLift::counterclockwiseStopState, &TurningLift::counterclockwiseHiddenState);
        break;
    case KIND_TURNED_BY_RIDERS:
        begin(&TurningLift::riddenState, &TurningLift::riddenHiddenState);
        break;
    default:
        turnSpeed = evenSpeeds[isFast][isClockwise];
        begin(&TurningLift::evenTurnState, &TurningLift::evenHiddenState);
        break;
    }
    return 1;
}

bool TurningLift::riddenState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        turnSpeed = 0;
    } else if (updateStep != -1) {
        if (isEventOff()) {
            switchState(&TurningLift::riddenHiddenState, NULL);
        } else {
            turnSpeed += getRiderPush();
            if (turnSpeed < 0) {
                turnSpeed += RIDDEN_FRICTION;
                if (turnSpeed > 0)
                    turnSpeed = 0;
            } else {
                turnSpeed -= RIDDEN_FRICTION;
                if (turnSpeed < 0)
                    turnSpeed = 0;
            }
            if (turnSpeed < -RIDDEN_SPEED_MAX)
                turnSpeed = -RIDDEN_SPEED_MAX;
            else if (turnSpeed > RIDDEN_SPEED_MAX)
                turnSpeed = RIDDEN_SPEED_MAX;
            rotation.z += turnSpeed;
        }
    }
    updateLineSpeed();
    return true;
}

bool TurningLift::riddenHiddenState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        disappear();
    } else if (updateStep != -1 && (Stage::events & eventMask)) {
        appear();
        switchState(&TurningLift::riddenState, NULL);
    }
    return true;
}

bool TurningLift::clockwiseTurnState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        updateLineSpeed();
        if (side == 0)
            side = shape->sideCount;
        side--;
    } else if (updateStep == -1) {
        line.setSpeed(0);
    } else if (isEventOff()) {
        switchState(&TurningLift::clockwiseHiddenState, NULL);
    } else {
        rotation.z += turnSpeed;
        s16 target = shape->sides[side].angle;
        if ((s16)(target - rotation.z) >= 0) {
            rotation.z = target;
            switchState(&TurningLift::clockwiseStopState, NULL);
        } else {
            updateLineSpeed();
        }
    }
    return true;
}

bool TurningLift::clockwiseStopState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        stopTimer = stopTime;
    } else if (updateStep != -1) {
        if (isEventOff()) {
            switchState(&TurningLift::clockwiseHiddenState, NULL);
        } else {
            stopTimer--;
            if (stopTimer == 0)
                switchState(&TurningLift::clockwiseTurnState, NULL);
        }
    }
    return true;
}

bool TurningLift::clockwiseHiddenState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        disappear();
    } else if (updateStep != -1 && (Stage::events & eventMask)) {
        appear();
        switchState(&TurningLift::clockwiseStopState, NULL);
    }
    return true;
}

bool TurningLift::counterclockwiseTurnState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        updateLineSpeed();
        side++;
        if (side >= shape->sideCount)
            side = 0;
    } else if (updateStep == -1) {
        line.setSpeed(0);
    } else if (isEventOff()) {
        switchState(&TurningLift::counterclockwiseHiddenState, NULL);
    } else {
        rotation.z += turnSpeed;
        s16 target = shape->sides[side].angle;
        if ((s16)(target - rotation.z) <= 0) {
            rotation.z = target;
            switchState(&TurningLift::counterclockwiseStopState, NULL);
        } else {
            updateLineSpeed();
        }
    }
    return true;
}

bool TurningLift::counterclockwiseStopState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        stopTimer = stopTime;
    } else if (updateStep != -1) {
        if (isEventOff()) {
            switchState(&TurningLift::counterclockwiseHiddenState, NULL);
        } else {
            stopTimer--;
            if (stopTimer == 0)
                switchState(&TurningLift::counterclockwiseTurnState, NULL);
        }
    }
    return true;
}

bool TurningLift::counterclockwiseHiddenState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        disappear();
    } else if (updateStep != -1 && (Stage::events & eventMask)) {
        appear();
        switchState(&TurningLift::counterclockwiseStopState, NULL);
    }
    return true;
}

bool TurningLift::evenTurnState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isEventOff())
            switchState(&TurningLift::evenHiddenState, NULL);
        else
            rotation.z += turnSpeed;
    }
    updateLineSpeed();
    return true;
}

bool TurningLift::evenHiddenState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        disappear();
    } else if (updateStep != -1 && (Stage::events & eventMask)) {
        appear();
        switchState(&TurningLift::evenTurnState, NULL);
    }
    return true;
}

s32 TurningLift::getRiderPush()
{
    s32 push = 0;
    Player** first = findRiders();
    for (Player** rider = first; rider < first + 2; rider++) {
        if (*rider != NULL) {
            if ((*rider)->position.x - position.x < 0)
                push += RIDER_PUSH;
            else
                push -= RIDER_PUSH;
        }
    }
    return push;
}

void TurningLift::disappear()
{
    isSolid = false;
    shrink();
}

void TurningLift::appear()
{
    position = spawnPosition;
    rotation.z = 0;
    side = 0;
    line.create(Vec2(position.x, position.y), 0, true);
    if (followsLine)
        line.start();
    isSolid = true;
    grow();
}

// It rolls down a slope faster than up.
void TurningLift::updateLineSpeed()
{
    switch (line.stateID) {
    case LineController::ASC_SLOPE:
        line.setSpeed(turnSpeed * (turnSpeed < 0 ? -10 : -21));
        break;
    case LineController::DESC_SLOPE:
        line.setSpeed(turnSpeed * (turnSpeed < 0 ? -21 : -10));
        break;
    default:
        line.setSpeed(turnSpeed * -14);
        break;
    }
}

void TurningLift::show()
{
    size = FX32(1);
    setScale(FX32(1));
    sizeState = SIZE_FULL;
}

void TurningLift::shrink()
{
    sizeState = size != 0 ? SIZE_SHRINKING : SIZE_HIDDEN;
}

void TurningLift::grow()
{
    size = 0;
    swing = FX32(1);
    swingAngle = 0x2000;
    sizeState = SIZE_GROWING;
}

void TurningLift::updateSize()
{
    if (sizeState == SIZE_GROWING) {
        s32 newSize = FX32(1);
        s32 newSwing = swing - ((swing >> 4) + 0x80);
        if (newSwing < 0)
            newSwing = 0;
        if (newSwing == 0) {
            sizeState = SIZE_FULL;
        } else {
            swingAngle += 0x1000;
            newSize = FX32(1) - FX_Mul(newSwing, FX_Cos(swingAngle));
        }
        swing = newSwing;
        size = newSize;
        setScale(newSize);
    } else if (sizeState == SIZE_SHRINKING) {
        s32 newSize = size - 0x1C0;
        if (newSize <= 0x200) {
            newSize = 0;
            sizeState = SIZE_HIDDEN;
        }
        size = newSize;
        setScale(newSize);
    }
}

void TurningLift::hide()
{
    size = 0;
    swing = FX32(1);
    swingAngle = 0;
    sizeState = SIZE_HIDDEN;
}

bool TurningLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool TurningLift::switchState(StateFunction function, void* arg)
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

s32 RectangleLift::onRender()
{
    if (sizeState != SIZE_HIDDEN) {
        MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
        MTX::rotateZ(Game::modelMatrix, rotation.z);
        model.matrix = Game::modelMatrix;
        model.draw(&scale);
    }
    return 1;
}

s32 RectangleLift::onCreate()
{
    clearPlatforms();
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!TurningLift::onCreate())
        return 0;
    setupPlatforms(rectangle, platforms);
    return 1;
}

bool RectangleLift::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_RECTANGLE), 0, 0);
}

bool RectangleLift::loadResources()
{
    FS::Cache::loadFile(FILE_RECTANGLE, false);
    return true;
}

Object* RectangleLift::construct()
{
    return new RectangleLift;
}

s32 TriangleLift::onRender()
{
    if (sizeState != SIZE_HIDDEN) {
        MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
        MTX::rotateZ(Game::modelMatrix, rotation.z + 0x8000);       // the model stands on its tip
        model.matrix = Game::modelMatrix;
        model.draw(&scale);
    }
    return 1;
}

s32 TriangleLift::onCreate()
{
    clearPlatforms();
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!TurningLift::onCreate())
        return 0;
    setupPlatforms(triangle, platforms);
    return 1;
}

bool TriangleLift::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_TRIANGLE), 0, 0);
}

bool TriangleLift::loadResources()
{
    FS::Cache::loadFile(FILE_TRIANGLE, false);
    return true;
}

Object* TriangleLift::construct()
{
    return new TriangleLift;
}

s32 SquareLift::onRender()
{
    if (sizeState != SIZE_HIDDEN) {
        MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
        MTX::rotateZ(Game::modelMatrix, rotation.z);
        model.matrix = Game::modelMatrix;
        model.draw(&scale);
    }
    return 1;
}

s32 SquareLift::onCreate()
{
    clearPlatforms();
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!TurningLift::onCreate())
        return 0;
    setupPlatforms(square, platforms);
    return 1;
}

bool SquareLift::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_SQUARE), 0, 0);
}

bool SquareLift::loadResources()
{
    FS::Cache::loadFile(FILE_SQUARE, false);
    return true;
}

Object* SquareLift::construct()
{
    return new SquareLift;
}
