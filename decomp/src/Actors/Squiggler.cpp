// ov077
#include "Actors/Squiggler.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BODY = 0x559,
    FILE_HEAD = 0x60B,
    FILE_HEAD_SIDEWAYS = 0x60C
};

enum { SFX_SQUIGGLER_APPEAR = 0x7F };

enum {
    WAIT_TIME = 40,
    LOOK_OUT_TIME = 64,
    LOOK_TIME = 8,
    LIE_TIME = 4,
    TAIL_DELAY = 5,                     // in the air, in frames
    STRAIGHT_TIME = 26,                 // then it raises its head
    RAISE_DELAY = 15,
    RAISED_TIME = 5
};

// Where it starts in the trails: the head is 7 steps long to both sides.
enum {
    TRAIL_FILL_BEGIN = 0x38,
    TRAIL_FRONT = 0x39,
    TRAIL_MIDDLE = 0x40,
    TRAIL_BACK = 0x47,
    TRAIL_FILL_END = 0x48,
    TAIL_DISTANCE = 8
};

#define CRAWL_SPEED 0xA80
#define CORNER_SPEED FX32(0.375)
#define RAISED_HEAD_ANGLE 0xB00
#define PART_DISTANCE_Z FX32(1)
#define BODY_Z FX32(-32)                // from the head
#define INSIDE_Z FX32(-16)              // in the stage

const s16 Squiggler::exitRotationsY[4] = { 0, -0x8000, 0x2000, -0x2000 };
const s16 Squiggler::exitRotationsX[4] = { 0, -0x8000, 0, 0 };
const CollisionMgr::PointSensor Squiggler::sideSensor(CollisionMgr::SENSOR_POINT, FX32(4), FX32(4));
const fx32 Squiggler::startOffsetsX[4] = { FX32(16), FX32(16), FX32(-8), FX32(24) };
const fx32 Squiggler::startOffsetsY[4] = { FX32(-32), FX32(8), FX32(-24), FX32(-24) };
const CollisionMgr::PointSensor Squiggler::centerSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const fx32 Squiggler::emergeAccelsX[4] = { 0, 0, FX32(0.25), FX32(-0.25) };
const fx32 Squiggler::emergeAccelsY[4] = { FX32(0.25), FX32(-0.25), 0, 0 };
const fx32 Squiggler::exitEndsX[4] = { 0, 0, FX32(18), FX32(-2) };
const fx32 Squiggler::fallOffsetsX[4] = { 0, 0, FX32(4), FX32(-4) };
const fx32 Squiggler::exitEndsY[4] = { 0, FX32(-16), 0, 0 };
const AcConfig Squiggler::acConfig = {
    { 0, FX32(8), FX32(6), FX32(6) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const AcConfig Squiggler::tailAcConfig = {
    { 0, FX32(2), FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const s16 Squiggler::sidewaysLookAngles[2] = { 0x1000, -0x1000 };
const VecFx32Pair Squiggler::surfaceWays[4] = { { FX32(1), 0 }, { 0, FX32(1) }, { FX32(-1), 0 }, { 0, FX32(-1) } };

const ActorProfile Squiggler::profile = { Squiggler::construct, 0x7E, 0x91, Squiggler::loadResources };

const Squiggler::StateFunction Squiggler::lookOutFunction = &Squiggler::lookOutState;
const Squiggler::StateFunction Squiggler::fallFunction = &Squiggler::fallState;
const Squiggler::StateFunction Squiggler::crawlFunction = &Squiggler::crawlState;
const Squiggler::StateFunction Squiggler::landFunction = &Squiggler::landState;
const Squiggler::StateFunction Squiggler::defeatedFunction = &Squiggler::defeatedState;
const Squiggler::StateFunction Squiggler::emergeFunction = &Squiggler::emergeState;
const Squiggler::StateFunction Squiggler::lookAroundFunction = &Squiggler::lookAroundState;
const Squiggler::StateFunction Squiggler::waitFunction = &Squiggler::waitState;

s32 Squiggler::onDestroy()
{
    activeCollider.unlink();
    tailCollider.unlink();
    return 1;
}

void Squiggler::onCleanupResources()
{
    activeCollider.unlink();
    tailCollider.unlink();
}

s32 Squiggler::onRender()
{
    Vec3 drawn = position;
    Vec3s turned = rotation;
    applyFireballWiggle();
    if (manualTimerA != 0)
        turned.y = playerSide == RIGHT ? 0x2000 : -0x2000;
    wrapPosition(drawn, &turned, true);
    MTX::setTranslation(Game::modelMatrix, drawn.x, drawn.y, drawn.z);
    MTX::rotateZ(Game::modelMatrix, turned.z);
    MTX::rotateX(Game::modelMatrix, direction != RIGHT ? turned.x : -turned.x);
    MTX::rotateY(Game::modelMatrix, turned.y);
    if (looksOutSideways)
        sideModel.drawAt(Game::modelMatrix, &wiggleScale);
    else
        model.drawAt(Game::modelMatrix, &wiggleScale);

    turned.x = 0;
    turned.y = 0;
    turned.z = rotation.z;
    for (s32 i = 0; i < BODY_COUNT; i++) {
        drawn = bodyPositions[i];
        wrapPosition(drawn, &turned, true);
        MTX::setTranslation(Game::modelMatrix, drawn.x, drawn.y, drawn.z);
        MTX::rotateY(Game::modelMatrix, turned.y);
        MTX::rotateX(Game::modelMatrix, direction != RIGHT ? turned.x : -turned.x);
        MTX::rotateZ(Game::modelMatrix, turned.z);
        bodyModel.drawAt(Game::modelMatrix, &scale);
    }
    return 1;
}

s32 Squiggler::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    NNSi_G3dModifyMatFlag(sideModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(sideModel.data, true, NNS_G3D_MATFLAG_EMISSION);
    NNSi_G3dModifyMatFlag(bodyModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(bodyModel.data, true, NNS_G3D_MATFLAG_EMISSION);

    exitDirection = settings & SETTING_EXIT;
    if (exitsSideways()) {
        looksOutSideways = true;
        exitEnd = position.x + exitEndsX[exitDirection];
    } else {
        looksOutSideways = false;
        exitEnd = position.y + exitEndsY[exitDirection];
    }
    activeSize.x = 512;
    activeSize.y = 192;
    renderSize.x = 512;
    renderSize.y = 192;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 0xFF;
    fogFlag = false;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    tailCollider.init(this, tailAcConfig, LAYER_FRONT);
    position.x += startOffsetsX[exitDirection];
    position.y += startOffsetsY[exitDirection];
    position.z = INSIDE_Z;
    tailPosition = position;
    rotation.x = exitRotationsX[exitDirection];
    rotation.y = exitRotationsY[exitDirection];
    lookStep = LOOK_AWAY;
    stepCount = 0;
    outside = false;
    unk17C4 = false;
    manualTimerA = 0;
    tailCatchesUp = false;
    straightFrames = 0;
    switchState(waitFunction);
    return 1;
}

bool Squiggler::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_HEAD), 0, 0))
        return false;
    if (!sideModel.create(FS::Cache::getFile(FILE_HEAD_SIDEWAYS), 0, 0))
        return false;
    if (!bodyModel.create(FS::Cache::getFile(FILE_BODY), 0, 0))
        return false;
    return true;
}

bool Squiggler::updateMain()
{
    if (manualTimerA != 0)
        manualTimerA--;
    updateState();
    updateBodyPositions();
    FxRect box = getBoxAround(activeSize);
    if (Stage::isOutsideCamera(position, box, 0))
        destroy(permanentDestroy);
    return true;
}

inline void Squiggler::recordVelocity()
{
    velocityTrail[velocityTrailEnd] = velocity;
    velocityTrailEnd++;
    if (velocityTrailEnd >= VELOCITY_TRAIL_LENGTH)
        velocityTrailEnd = 0;
}

inline void Squiggler::moveTailInAir()
{
    tailPosition += velocityTrail[velocityTrailBegin];
    velocityTrailBegin++;
    if (velocityTrailBegin >= VELOCITY_TRAIL_LENGTH)
        velocityTrailBegin = 0;
}

bool Squiggler::defeatedState()
{
    if (updateStep == 0) {
        activeCollider.unlink();
        tailCollider.unlink();
        tailPosition = position;
        velocity.x >>= 1;
        velocityTrailEnd = 0;
        velocityTrailBegin = 0;
        timer = TAIL_DELAY;
        outside = true;
        updateStep++;
    } else if (updateStep != -1) {
        recordVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (timer == 0)
            moveTailInAir();
        else
            timer--;
    }
    return true;
}

inline void Squiggler::setTrailPoint(s32 index, fx32 x, fx32 y)
{
    headTrail[index].x = x;
    headTrail[index].y = y;
    tailTrail[index].x = x;
    tailTrail[index].y = y;
}

inline void Squiggler::beginCrawl()
{
    collisionMgr.attachToTile(CollisionMgr::UP, direction);
    rotation.z = collisionMgr.surfaceAngle;
    headCollisionMgr.init(this, &centerSensor, &centerSensor, &centerSensor, NULL);
    headCollisionMgr.attachToTile(CollisionMgr::UP, direction);
    headCollisionMgr.linkedPosition = &headPosition;

    const VecFx32Pair& way = surfaceWays[(u8)(direction << 1)];
    fx32 x = position.x - way.x;
    fx32 y = position.y - way.y;
    s32 i = TRAIL_FILL_BEGIN;
    do {
        setTrailPoint(i, position.x, position.y);
        i++;
    } while (i < TRAIL_FILL_END);
    if (direction == RIGHT) {
        for (; i < TRAIL_LENGTH; i++) {
            setTrailPoint(i, x, y);
            x += FX_Mul(way.x, CRAWL_SPEED);
            y += FX_Mul(way.y, CRAWL_SPEED);
        }
    } else {
        for (; i > 0; i--) {
            setTrailPoint(i, x, y);
            x += FX_Mul(way.x, CRAWL_SPEED);
            y += FX_Mul(way.y, CRAWL_SPEED);
        }
    }

    headPlace.middle = TRAIL_MIDDLE;
    tailPlace.middle = TRAIL_MIDDLE;
    if (direction != RIGHT) {
        trailStep = -1;
        headPlace.front = TRAIL_FRONT;
        headPlace.back = TRAIL_BACK;
        tailPlace.front = TRAIL_FRONT;
        tailPlace.back = TRAIL_BACK;
    } else {
        trailStep = 1;
        headPlace.front = TRAIL_BACK;
        headPlace.back = TRAIL_FRONT;
        tailPlace.front = TRAIL_BACK;
        tailPlace.back = TRAIL_FRONT;
    }
    headPosition.x = headTrail[headPlace.front].x;
    headPosition.y = headTrail[headPlace.front].y;
    position.x = headTrail[headPlace.middle].x;
    position.y = headTrail[headPlace.middle].y;
    surfaceAngle = collisionMgr.surfaceAngle;
    tailDistance = TAIL_DISTANCE;
    if (direction != RIGHT)
        tailDistance = -TAIL_DISTANCE;
    tailPosition = position;
    velH = unitDirection[direction] * CRAWL_SPEED;
    cornerVelocity = unitDirection[direction] * CORNER_SPEED;
    moveStep = CRAWL;
    straightFrames = 0;
    stepCount = 0;
    outside = true;
}

// It covers the body, up to the head.
inline void Squiggler::updateTailCollider()
{
    const Vec3& first = bodyPositions[0];
    const Vec3& last = bodyPositions[BODY_COUNT - 1];
    FxRect& rect = tailCollider.config.rect;
    bool other = surfaceAngle & 0x8000;             // the ceiling or the wall to the other side
    if (!(surfaceAngle & 0x4000)) {
        fx32 length = first.x - last.x;
        if (length < 0)
            length = -length;
        fx32 x = first.x - position.x;
        x += (direction == RIGHT) != other ? FX32(-4) : FX32(4);
        rect.x = x;
        rect.y = other ? FX32(-4) : FX32(4);
        rect.halfWidth = length;
        rect.halfHeight = FX32(4);
    } else {
        fx32 length = first.y - last.y;
        if (length < 0)
            length = -length;
        fx32 y = first.y - position.y;
        y += (direction == RIGHT) != other ? FX32(-4) : FX32(4);
        rect.x = other ? FX32(4) : FX32(-4);
        rect.y = y;
        rect.halfWidth = FX32(4);
        rect.halfHeight = length;
    }
}

inline void Squiggler::crawl(fx32 speed)
{
    s16 angle = headCollisionMgr.surfaceAngle;
    headPosition += Vec3(FX_Mul(speed, FX_Cos(angle)), FX_Mul(speed, FX_Sin(angle)), 0);
    if (headCollisionMgr.updateAttached() == CollisionMgr::NOTHING)
        velH = 0;
    headPlace.advance(trailStep);
    setTrailPoint(headPlace.front, headPosition.x, headPosition.y);
    position.x = headTrail[headPlace.middle].x;
    position.y = headTrail[headPlace.middle].y;
}

inline void Squiggler::turnAlongTrail()
{
    const Vec2& back = headTrail[headPlace.back];
    if (direction != RIGHT)
        rotation.z = FX_Atan2Idx(back.y - headPosition.y, back.x - headPosition.x);
    else
        rotation.z = FX_Atan2Idx(headPosition.y - back.y, headPosition.x - back.x);
}

inline void Squiggler::moveTailAlongTrail()
{
    tailPlace.advance(trailStep);
    tailPosition.x = tailTrail[tailPlace.middle].x;
    tailPosition.y = tailTrail[tailPlace.middle].y;
}

inline bool Squiggler::updateTailCatchUp()
{
    stepCount++;
    moveTailAlongTrail();
    if (tailPlace.middle != (headPlace.middle - tailDistance & TRAIL_LENGTH - 1))
        return false;
    tailCatchesUp = false;
    return true;
}

inline void Squiggler::setMoveStep(u16 step, u16 time)
{
    moveStep = step;
    timer = time;
}

inline void Squiggler::stopForTail(u16 step)
{
    setMoveStep(step, RAISED_TIME);
    tailCatchesUp = true;
    stepCount = 0;
    unk17C4 = true;
}

inline void Squiggler::setLowered()
{
    setMoveStep(CRAWL, 0);
    straightFrames = 0;
}

bool Squiggler::crawlState()
{
    if (updateStep == 0) {
        beginCrawl();
        updateStep++;
    } else if (updateStep != -1) {
        updateTailCollider();
        switch (moveStep) {
        case CRAWL:
            crawl(velH);
            turnAlongTrail();
            activeCollider.rotatePosition(rotation.z, 0, FX32(8));
            if (surfaceAngle == rotation.z) {
                straightFrames++;
                if (straightFrames >= STRAIGHT_TIME) {
                    stopForTail(CRAWL_RAISE_HEAD);
                    loweredAngle = rotation.z;
                    raisedAngle = rotation.z + (direction == RIGHT ? RAISED_HEAD_ANGLE : -RAISED_HEAD_ANGLE);
                }
            } else {
                stopForTail(CRAWL_GATHER);
            }
            break;
        case CRAWL_RAISE_HEAD:
            if (tailCatchesUp)
                updateTailCatchUp();
            if (stepCount >= RAISE_DELAY && Math::stepFx(rotation.z, raisedAngle, (s16)0x180))
                setMoveStep(CRAWL_WAIT, RAISED_TIME);
            break;
        case CRAWL_WAIT:
            if (tailCatchesUp) {
                updateTailCatchUp();
            } else {
                timer--;
                if (timer == 0)
                    setMoveStep(CRAWL_LOWER_HEAD, 1);
            }
            break;
        case CRAWL_LOWER_HEAD:
            if (Math::stepFx(rotation.z, loweredAngle, (s16)0x180))
                setLowered();
            break;
        case CRAWL_GATHER:
            if (tailCatchesUp && updateTailCatchUp())
                moveStep = CRAWL_CORNER;
            break;
        case CRAWL_CORNER: {
            s16 angle = headCollisionMgr.surfaceAngle;
            crawl(cornerVelocity);
            moveTailAlongTrail();
            turnAlongTrail();
            loweredAngle = rotation.z;
            activeCollider.rotatePosition(rotation.z, 0, FX32(8));
            if (!(rotation.z & 0xFFF)) {
                surfaceAngle = angle;
                setLowered();
            }
            break;
        }
        }
    }
    return true;
}

inline void Squiggler::setLook(u16 step)
{
    timer = LOOK_TIME;
    lookStep = step;
}

bool Squiggler::lookAroundState()
{
    if (updateStep == 0) {
        timer = 1;
        lookStep = LOOK_AWAY;
        stepCount = 0;
        updateStep++;
    } else if (updateStep != -1) {
        s16 angle;
        switch (lookStep) {
        case LOOK_AWAY:
            if (timer != 0) {
                timer--;
                break;
            }
            if (exitsSideways())
                angle = exitDirection == EXIT_RIGHT ? 0x5000 : -0x5000;
            else
                angle = directionalRotationY[direction ^ 1];
            if (Math::stepFx(rotation.y, angle, (s16)0x200))
                setLook(LOOK_BACK);
            break;
        case LOOK_BACK:
            if (timer != 0) {
                timer--;
                break;
            }
            if (exitsSideways())
                angle = exitDirection == EXIT_RIGHT ? 0xC00 : -0xC00;
            else
                angle = directionalRotationY[direction];
            if (Math::stepFx(rotation.y, angle, (s16)0x200)) {
                stepCount++;
                if (stepCount >= 1) {
                    direction = getHorizontalDirectionToPlayer(position);
                    setLook(direction == exitDirection ? LOOK_END : LOOK_AT_PLAYER);
                } else {
                    setLook(LOOK_AWAY);
                }
            }
            break;
        case LOOK_AT_PLAYER:
            if (timer != 0)
                timer--;
            else if (Math::stepFx(rotation.y, directionalRotationY[direction], (s16)0x200))
                setLook(LOOK_END);
            break;
        case LOOK_END:
            timer--;
            if (timer == 0)
                switchState(crawlFunction);
            break;
        }
    }
    return true;
}

bool Squiggler::landState()
{
    if (updateStep == 0) {
        accelV = FX32(-0.125);
        targetVelocity.y = FX32(-2);
        velocity.y = FX32(1);
        moveStep = LAND_BOUNCE;
        updateStep++;
    } else if (updateStep != -1) {
        if (moveStep < LAND_LIES) {
            if (moveStep == LAND_BOUNCE) {
                updateVerticalVelocity();
                applyMovement();
                if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
                    velocity.y >>= 1;
                    if (velocity.y < FX32(0.25)) {
                        velocity.y = 0;
                        moveStep = LAND_HEAD_LIES;
                    }
                }
            }
            moveTailInAir();
            if (moveStep != LAND_BOUNCE && tailPosition.y >= position.y)
                setMoveStep(LAND_LIES, LIE_TIME);
        } else if (timer == 0) {
            switchState(exitsSideways() ? lookAroundFunction : crawlFunction);
        } else {
            timer--;
        }
    }
    return true;
}

bool Squiggler::fallState()
{
    if (updateStep == 0) {
        tailPosition = position;
        velocityTrailEnd = 0;
        velocityTrailBegin = 0;
        timer = TAIL_DELAY;
        targetVelV = FX32(-3);
        accelV = FX32(-0.125);
        updateStep++;
    } else if (updateStep != -1) {
        recordVelocity();
        updateVerticalVelocityClamped();
        applyMovement();
        if (timer == 0)
            moveTailInAir();
        else
            timer--;

        bool upright = true;
        if (exitDirection == EXIT_DOWN) {
            Math::stepFx(rotation.y, directionalRotationY[direction], (s16)0x400);
            upright = Math::stepFx(rotation.x, (s16)0, (s16)0x800);
        }
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING && upright)
            switchState(landFunction);
    }
    return true;
}

bool Squiggler::lookOutState()
{
    if (updateStep == 0) {
        collisionMgr.init(this, &centerSensor, &centerSensor, &sideSensor, NULL);
        timer = LOOK_OUT_TIME;
        tailPosition = position;
        velocity.x = 0;
        velocity.y = 0;
        direction = getHorizontalDirectionToPlayer(position) ^ 1;
        activeCollider.link();
        tailCollider.link();
        updateStep++;
        return true;
    }
    if (updateStep == -1) {
        position.z = FX32(128);
        return true;
    }

    if (!exitsSideways()) {
        s16 angle = directionalRotationY[direction];
        if (exitDirection == EXIT_DOWN)
            angle = 0x8000 - angle;
        switch (lookStep) {
        case LOOK_AWAY:
            if (timer != 0) {
                timer--;
            } else if (Math::lerp(rotation.y, angle, 3, 0x7000, 0x200) == 0) {
                setLook(LOOK_BACK);
                direction ^= 1;
            }
            break;
        case LOOK_BACK:
            if (timer != 0) {
                timer--;
            } else if (Math::lerp(rotation.y, angle, 3, 0x7000, 0x200) == 0) {
                stepCount++;
                if (stepCount < 2) {
                    setLook(LOOK_AWAY);
                    direction ^= 1;
                } else if (direction == getHorizontalDirectionToPlayer(position)) {
                    setLook(LOOK_END);
                } else {
                    direction = getHorizontalDirectionToPlayer(position);
                    setLook(LOOK_AT_PLAYER);
                }
            }
            break;
        case LOOK_AT_PLAYER:
            if (timer != 0)
                timer--;
            else if (Math::lerp(rotation.y, angle, 3, 0x7000, 0x200) == 0)
                setLook(LOOK_END);
            break;
        case LOOK_END:
            if (timer != 0)
                timer--;
            else if (collisionMgr.updateGroundCollision() == CollisionMgr::NOTHING)
                switchState(fallFunction);
            else
                switchState(crawlFunction);
            break;
        }
        return true;
    }

    switch (lookStep) {
    case LOOK_AWAY:
        if (timer != 0) {
            timer--;
        } else if (Math::lerp(rotation.z, sidewaysLookAngles[direction], 4, 0x4000, 0x200) == 0) {
            setLook(LOOK_BACK);
            direction ^= 1;
        }
        break;
    case LOOK_BACK:
        if (timer != 0) {
            timer--;
        } else if (Math::lerp(rotation.z, sidewaysLookAngles[direction], 4, 0x4000, 0x200) == 0) {
            stepCount++;
            if (stepCount < 2) {
                setLook(LOOK_AWAY);
                direction ^= 1;
            } else {
                direction = exitDirection & 1;
                setLook(LOOK_AT_PLAYER);
            }
        }
        break;
    case LOOK_AT_PLAYER:                    // here: straight on again
        if (timer != 0)
            timer--;
        else if (Math::lerp(rotation.z, 0, 4, 0x4000, 0x200) == 0)
            setLook(LOOK_END);
        break;
    case LOOK_END:
        if (timer != 0) {
            timer--;
            break;
        }
        position.x += fallOffsetsX[exitDirection];
        tailPosition = position;
        looksOutSideways = false;
        if (collisionMgr.updateGroundCollision() == CollisionMgr::NOTHING)
            switchState(fallFunction);
        else
            switchState(crawlFunction);
        break;
    }
    return true;
}

bool Squiggler::emergeState()
{
    if (updateStep == 0) {
        emergeAccel.x = emergeAccelsX[exitDirection];
        emergeAccel.y = emergeAccelsY[exitDirection];
        SND::playSFX(SFX_SQUIGGLER_APPEAR, &position);
        updateStep++;
    } else if (updateStep != -1) {
        velocity += emergeAccel;
        applyMovement();

        bool out;
        fx32& place = exitsSideways() ? position.x : position.y;
        if (exitDirection == EXIT_UP || exitDirection == EXIT_RIGHT)
            out = place >= exitEnd;
        else
            out = place <= exitEnd;
        if (out) {
            place = exitEnd;
            switchState(lookOutFunction);
        }
    }
    return true;
}

bool Squiggler::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = WAIT_TIME;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        else
            switchState(emergeFunction);
    }
    return true;
}

// The state moves it then, not StageEntity's own function for defeated ones.
inline void Squiggler::beginDefeat()
{
    updateStateID = UPDATE_MAIN;
    switchState(defeatedFunction);
}

void Squiggler::onMegaHit()
{
    StageEntity::onMegaHit();
    beginDefeat();
}

void Squiggler::onBlockHit()
{
    targetVelocity.y = FX32(-4);
    SND::playSFX(SFX_HIT, &position);
    StageEntity::defeat(directionalDefeatedHVelocity[blockHitDirection], FX32(3), FX32(-0.1875), 0);
    beginDefeat();
}

void Squiggler::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    beginDefeat();
}

void Squiggler::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    beginDefeat();
}

void Squiggler::onEntityHit()
{
    StageEntity::onEntityHit();
    beginDefeat();
}

void Squiggler::onStarmanHit()
{
    StageEntity::onStarmanHit();
    beginDefeat();
}

void Squiggler::onFireballHit()
{
    StageEntity::onFireballHit();
    beginDefeat();
}

void Squiggler::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.getShellState() == SHELL_IDLE)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, 0x480, false, true);
    if (stomp == STOMP_NORMAL) {
        StageEntity::onEntityHit();
        updateStateID = UPDATE_MAIN;
        velocity.y >>= 1;
        switchState(defeatedFunction);
        return;
    }
    if (stomp != STOMP_NONE)
        return;
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT)) {
        playerSide = isInFrontOfTarget(player);
        manualTimerA = 2;
        player.velH = 0;
    }
}

// Evenly between the tail and the head, which is one more step away.
void Squiggler::updateBodyPositions()
{
    fx32 stepX = (position.x - tailPosition.x) / 3;
    fx32 stepY = (position.y - tailPosition.y) / 3;
    fx32 z = outside ? position.z + BODY_Z : INSIDE_Z;
    bodyPositions[2] = tailPosition;
    bodyPositions[1] = bodyPositions[2];
    bodyPositions[1].x += stepX;
    bodyPositions[1].y += stepY;
    bodyPositions[0] = bodyPositions[1];
    bodyPositions[0].x += stepX;
    bodyPositions[0].y += stepY;
    for (s32 i = 0; i < BODY_COUNT; i++)
        bodyPositions[i].z = z - i * PART_DISTANCE_Z;
}

bool Squiggler::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool Squiggler::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        lastUpdateFunction = updateFunction;
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Squiggler::loadResources()
{
    FS::Cache::loadFile(FILE_HEAD, false);
    FS::Cache::loadFile(FILE_HEAD_SIDEWAYS, false);
    FS::Cache::loadFile(FILE_BODY, false);
    return true;
}

Object* Squiggler::construct()
{
    return new Squiggler;
}
