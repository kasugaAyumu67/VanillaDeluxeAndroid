// ov082
#include "Actors/SnowSpike.hpp"
#include "Actors/Snowball.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x505,
    FILE_MODEL = 0x506,
    FILE_SNOWBALL = 0x55C
};

enum {
    SFX_STOMPED = 0x6F,
    SFX_SPIT = 0xB3,
    SFX_THROW = 0xB4
};

enum { NODE_MOUTH = 7 };

enum { TURN_TIME = 2 };                     // frames in which it looks to the player it hit
enum { IDLE_TIME = 128 };

#define ANIMATION_SPEED FX32(0.5)
#define SNOWBALL_LEAVES_FRAME FX32(12)      // the mouth, and the hands when it throws
#define SNOWBALL_SCALE FX32(0.25)
#define SNOWBALL_RADIUS FX32(8)
#define SPIT_VELOCITY_Y FX32(3)
#define GRAVITY FX32(-0.1875)
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define MIDDLE_Y FX32(16)                   // what it turns around

const s16 SnowSpike::rotationsY[2] = { 0x4000, -0x4000 };
const u32 SnowSpike::handNodes[2] = { 2, 1 };
const fx32 SnowSpike::spitVelocitiesX[2] = { FX32(-0.28125), FX32(0.28125) };
const fx32 SnowSpike::throwVelocitiesX[2] = { FX32(2), FX32(-2) };
const VecFx32 SnowSpike::snowballOffset = { FX32(16), 0, 0 };
const CollisionMgr::PointSensor SnowSpike::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(24));
const CollisionMgr::PointSensor SnowSpike::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor SnowSpike::sideSensor(CollisionMgr::SENSOR_POINT, FX32(12), FX32(12));
const AcConfig SnowSpike::acConfig = {
    { 0, FX32(12), FX32(12), FX32(12) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile SnowSpike::profile = { SnowSpike::construct, 0x9B, 0xB4, SnowSpike::loadResources };

void SnowSpike::destroyInactive()
{
    if (isInState(&SnowSpike::idleState) || isInState(&SnowSpike::turnState)) {
        StageEntity::destroyInactive(0);
        return;
    }
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return;
    if (collisionMgr.getActorGroundCollision() != CollisionMgr::NOTHING)
        return;

    u32 awayCount = 0;
    FxRect box = getBoxAround(activeSize);
    if (Stage::isOutsidePlayerRange(position, box, viewID) || isOutOfView(position, box, viewID))
        awayCount++;
    box.x = viewOffset.x << 12;
    box.halfWidth = FX32(24);
    box.halfHeight = FX32(24);
    box.y = viewOffset.y << 12;
    if (Stage::isOutsidePlayerRange(snowballPosition, box, viewID) || isOutOfView(snowballPosition, box, viewID))
        awayCount++;
    if (awayCount == 2)
        destroy(permanentDestroy);
}

void SnowSpike::updateAnimation()
{
    if (isInState(&SnowSpike::createSnowballState)) {
        if (model.frameController.currentFrame < SNOWBALL_LEAVES_FRAME) {
            snowballPosition = mouthPosition;
        } else {
            snowballPosition.x += snowballVelocity.x;
            snowballPosition.y += snowballVelocity.y;
            snowballVelocity.y += GRAVITY;
        }
    } else if (isInState(&SnowSpike::grabSnowballState)) {
        snowballPosition = handsPosition;
    } else if (isInState(&SnowSpike::throwSnowballState)) {
        if (model.frameController.currentFrame < SNOWBALL_LEAVES_FRAME)
            snowballPosition = handsPosition;
    }
}

// Its nodes are needed in any case.
bool SnowSpike::skipRender()
{
    modelHidden = false;
    if (StageEntity::skipRender())
        modelHidden = true;
    return false;
}

s32 SnowSpike::onDestroy()
{
    return 1;
}

void SnowSpike::onCleanupResources()
{
}

s32 SnowSpike::onRender()
{
    Vec3 place = position;
    Vec3s angles = rotation;
    if (manualTimerA != 0)
        angles.y = hitRotationY;
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::translate(Game::modelMatrix, 0, MIDDLE_Y, 0);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::translate(Game::modelMatrix, 0, -MIDDLE_Y, 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    applyFireballWiggle();
    model.matrix = Game::modelMatrix;
    model.setSkipped(modelHidden);
    model.draw(&wiggleScale);
    model.getNodePosition(NODE_MOUTH, mouthPosition);
    VecFx32 offset = snowballOffset;
    MtxFx43 matrix;
    model.getNodeMatrix(handNodes[direction], &matrix);
    MTX_MultVec43(&offset, &matrix, &handsPosition);

    if (snowballVisible && !modelHidden) {
        place = snowballPosition;
        angles.x = 0;
        angles.y = 0;
        angles.z = 0;
        wrapPosition(place, &angles, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        snowballModel.drawAt(Game::modelMatrix, &snowballScale);
    }
    return 1;
}

void SnowSpike::onStomped()
{
    activeCollider.unlink();
    direction = collisionDirection;
    targetVelocity.y = FX32(-4);
    defeat(0, FX32(0.75), GRAVITY, 0);
}

bool SnowSpike::playerCollided(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    u32 side = isInFrontOfTarget(player);
    manualTimerA = TURN_TIME;
    hitRotationY = rotation.y;
    if (direction != side)
        hitRotationY = rotationsY[side];
    return true;
}

void SnowSpike::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL) {
            linkedPlayerID = player.linkedPlayerID;
            collisionDirection = side;
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    if (player.getShellState() != SHELL_IDLE)
        playerCollided(player);
}

bool SnowSpike::updateMain()
{
    updateState();
    destroyInactive();
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 SnowSpike::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    NNSi_G3dModifyMatFlag(snowballModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(snowballModel.data, true, NNS_G3D_MATFLAG_EMISSION);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    centerOffset.x = 0;
    centerOffset.y = MIDDLE_Y;
    centerOffset.z = 0;
    stompSFX = SFX_STOMPED;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    switchState(&SnowSpike::idleState);
    return 1;
}

bool SnowSpike::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return snowballModel.create(FS::Cache::getFile(FILE_SNOWBALL), 0, 0);
}

bool SnowSpike::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_SNOWBALL, false);
    return true;
}

inline void SnowSpike::fall()
{
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
        velocity.y = 0;
}

bool SnowSpike::throwSnowballState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_THROWS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        snowballPosition = handsPosition;
        updateStep++;
    } else if (updateStep != -1) {
        fall();
        model.update();
        if (model.finished()) {
            cooldownA = IDLE_TIME;
            switchState(&SnowSpike::idleState);
            return true;
        }
        snowballPosition = handsPosition;
        if (model.frameController.currentFrame == SNOWBALL_LEAVES_FRAME) {
            snowballVisible = false;
            Vec3 place = snowballPosition;
            place.y -= SNOWBALL_RADIUS;
            Actor* ball = spawnActor(Snowball::SNOWBALL_ID, 0, &place, NULL, NULL, NULL);
            if (ball != NULL) {
                ball->velocity.x = throwVelocitiesX[direction];
                ball->velocity.y = 0;
                ball->velocity.z = 0;
                SND::playSFX(SFX_THROW, &position);
            }
        }
    }
    return true;
}

bool SnowSpike::grabSnowballState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_HOLDS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        snowballPosition = handsPosition;
        updateStep++;
    } else if (updateStep != -1) {
        fall();
        snowballPosition = handsPosition;
        model.update();
        if (model.finished())
            switchState(&SnowSpike::throwSnowballState);
    }
    return true;
}

bool SnowSpike::createSnowballState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_SPITS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        SND::playSFX(SFX_SPIT, &position);
        snowballVisible = true;
        snowballPosition = mouthPosition;
        updateStep++;
    } else if (updateStep != -1) {
        fall();
        model.update();
        fx32 frame = model.frameController.currentFrame;
        if (frame < SNOWBALL_LEAVES_FRAME) {
            snowballPosition = mouthPosition;
        } else if (frame == SNOWBALL_LEAVES_FRAME) {
            snowballVelocity.x = spitVelocitiesX[direction];
            snowballVelocity.y = SPIT_VELOCITY_Y;
        } else {
            snowballPosition.x += snowballVelocity.x;
            snowballPosition.y += snowballVelocity.y;
            snowballVelocity.y += GRAVITY;
            if (snowballVelocity.y < 0 && snowballPosition.y < handsPosition.y)
                switchState(&SnowSpike::grabSnowballState);
        }
    }
    return true;
}

bool SnowSpike::turnState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_STANDS, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        direction ^= 1;
        updateStep++;
    } else if (updateStep != -1) {
        fall();
        rotation.y += directionalRotationYVelocity[direction];
        if (rotation.y == rotationsY[direction]) {
            switchState(&SnowSpike::idleState);
            return true;
        }
        model.update();
    }
    return true;
}

bool SnowSpike::idleState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_STANDS, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        snowballScale.x = SNOWBALL_SCALE;
        snowballScale.y = SNOWBALL_SCALE;
        snowballScale.z = SNOWBALL_SCALE;
        updateStep++;
    } else if (updateStep != -1) {
        fall();
        if (cooldownA == 0) {
            switchState(&SnowSpike::createSnowballState);
        } else {
            s32 distanceX;
            getClosestPlayer(&distanceX, NULL);
            if (getDirectionOf(distanceX) != direction) {
                switchState(&SnowSpike::turnState);
                return true;
            }
        }
        model.update();
    }
    return true;
}

bool SnowSpike::updateState()
{
    return (this->*updateFunction)();
}

bool SnowSpike::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* SnowSpike::construct()
{
    return new SnowSpike;
}
