// ov117
#include "Actors/Flipper.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_MODEL_0 = 0x5F5,
    FILE_MODEL_1 = 0x5F6
};

enum { SFX_FLIPPER = 0xB };

#define LENGTH FX32(42)
#define SHORT_LENGTH FX32(40)               // of its collider when it hangs down
#define HALF_WIDTH FX32(8)
#define FLOOR_BOTTOM FX32(2)                // the players below come close before they touch the ones that open up

// rotation.z; it points up without.
#define ANGLE_RIGHT -0x4000
#define ANGLE_LEFT 0x4000
#define ANGLE_DOWN -0x8000

#define PUSHED_STEP 0x400
#define FAST_STEP 0x800
#define SHAKE_ANGLE 0x200
#define SHAKE_TIME 4

// How far a player is when it shuts, in pixels.
#define NEAR_BEHIND 16
#define NEAR_AHEAD 53
#define NEAR_LEFT 50
#define NEAR_RIGHT 18
#define NEAR_HEIGHT 64
#define NEAR_HEIGHT_MEGA 80

const AcConfig Flipper::rightConfig = {
    { FX32(24), FX32(-4), FX32(16), FX32(12) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, activeCallback
};
const AcConfig Flipper::leftConfig = {
    { FX32(-24), FX32(-4), FX32(16), FX32(12) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, activeCallback
};

const ActorProfile Flipper::profile = { Flipper::construct, 0xD5, 0x103, Flipper::loadResources };

s32 Flipper::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    direction = settings & SETTING_KIND_MASK;
    position.z = FX32(96);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    switch (direction) {
    case UP_TO_LEFT:
        position.x -= FX32(1);
        // fall through
    case UP_TO_RIGHT:
        collider.initEx(this, -HALF_WIDTH, LENGTH, HALF_WIDTH, 0, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        rotation.z = 0;
        mirrored = direction & 1;
        break;
    case DOWN_TO_RIGHT:
    case DOWN_TO_LEFT:
        position.y += FX32(1);
        collider.initEx(this, -HALF_WIDTH, 0, HALF_WIDTH, -SHORT_LENGTH, topCallback, bottomCallback, sideCallback, 0, 0,
                        NULL);
        rotation.z = ANGLE_DOWN;
        mirrored = !(direction & 1);
        break;
    case RIGHT_TO_UP:
        collider.initEx(this, 0, HALF_WIDTH, LENGTH, FLOOR_BOTTOM, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        rotation.z = ANGLE_RIGHT;
        mirrored = !(direction & 1);
        break;
    case RIGHT_TO_DOWN:
        position.y += FX32(1);
        collider.initEx(this, 0, HALF_WIDTH, LENGTH, -HALF_WIDTH, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        collider.optionFlag = Collider::NOT_GROUND;
        rotation.z = ANGLE_RIGHT;
        mirrored = !(direction & 1);
        break;
    case LEFT_TO_UP:
        position.x -= FX32(1);
        collider.initEx(this, -LENGTH, HALF_WIDTH, 0, FLOOR_BOTTOM, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        rotation.z = ANGLE_LEFT;
        mirrored = direction & 1;
        break;
    case LEFT_TO_DOWN:
        position.y += FX32(2);
        collider.initEx(this, -LENGTH, HALF_WIDTH, 0, -HALF_WIDTH, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        collider.optionFlag = Collider::NOT_GROUND;
        rotation.z = ANGLE_LEFT;
        mirrored = direction & 1;
        break;
    }
    if (direction == RIGHT_TO_UP) {
        activeCollider.init(this, rightConfig, LAYER_FRONT);
        activeCollider.link();
    } else if (direction == LEFT_TO_UP) {
        activeCollider.init(this, leftConfig, LAYER_FRONT);
        activeCollider.link();
    }
    collider.link();
    restRotation = rotation;
    pushed = false;
    switchState(&Flipper::closedState, NULL);
    return 1;
}

s32 Flipper::onRender()
{
    Vec3 place(position);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    models[mirrored].drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Flipper::updateMain()
{
    (this->*updateFunction)(NULL);
    destroyInactive(0);
    pushed = false;
    collider.updatePosition();
    return true;
}

bool Flipper::closeState(void*)
{
    if (updateStep == 0) {
        switch (direction) {
        case UP_TO_RIGHT:
        case UP_TO_LEFT:
            collider.initRectEx(-HALF_WIDTH, LENGTH, HALF_WIDTH, 0, NULL);
            break;
        case DOWN_TO_RIGHT:
        case DOWN_TO_LEFT:
            collider.initRectEx(-HALF_WIDTH, 0, HALF_WIDTH, -SHORT_LENGTH, NULL);
            break;
        case RIGHT_TO_UP:
            collider.initRectEx(0, HALF_WIDTH, LENGTH, FLOOR_BOTTOM, NULL);
            break;
        case RIGHT_TO_DOWN:
            collider.initRectEx(0, HALF_WIDTH, LENGTH, -HALF_WIDTH, NULL);
            break;
        case LEFT_TO_UP:
            collider.initRectEx(-LENGTH, HALF_WIDTH, 0, FLOOR_BOTTOM, NULL);
            break;
        case LEFT_TO_DOWN:
            collider.initRectEx(-LENGTH, HALF_WIDTH, 0, -HALF_WIDTH, NULL);
            break;
        }
        updateStep++;
    } else if (updateStep == -1) {
        restRotation.z = rotation.z;
        SND::playSFX(SFX_FLIPPER, &position);
    } else {
        switch (direction) {
        case UP_TO_RIGHT:
            rotation.z += FAST_STEP;
            if (rotation.z >= 0) {
                rotation.z = 0;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case UP_TO_LEFT:
            rotation.z -= FAST_STEP;
            if (rotation.z <= 0) {
                rotation.z = 0;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case DOWN_TO_RIGHT:
            rotation.z -= FAST_STEP;
            if ((u16)rotation.z <= (u16)ANGLE_DOWN) {
                rotation.z = ANGLE_DOWN;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case DOWN_TO_LEFT:
            rotation.z += FAST_STEP;
            if ((u16)rotation.z >= (u16)ANGLE_DOWN) {
                rotation.z = ANGLE_DOWN;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case RIGHT_TO_UP:
            rotation.z -= FAST_STEP;
            if (rotation.z <= ANGLE_RIGHT) {
                rotation.z = ANGLE_RIGHT;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case RIGHT_TO_DOWN:
            rotation.z += FAST_STEP;
            if (rotation.z >= ANGLE_RIGHT) {
                rotation.z = ANGLE_RIGHT;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case LEFT_TO_UP:
            rotation.z += FAST_STEP;
            if (rotation.z >= ANGLE_LEFT) {
                rotation.z = ANGLE_LEFT;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        case LEFT_TO_DOWN:
            rotation.z -= FAST_STEP;
            if (rotation.z <= ANGLE_LEFT) {
                rotation.z = ANGLE_LEFT;
                switchState(&Flipper::closedState, NULL);
            }
            break;
        }
    }
    return true;
}

bool Flipper::shakeState(void*)
{
    if (updateStep == 0) {
        shakesLeft = SHAKE_TIME;
        updateStep++;
    } else if (updateStep == -1) {
        rotation.z = restRotation.z;
    } else {
        if (shakesLeft & 1)
            rotation.z = restRotation.z + SHAKE_ANGLE;
        else
            rotation.z = restRotation.z - SHAKE_ANGLE;
        shakesLeft--;
        if (shakesLeft == 0)
            switchState(&Flipper::closeState, NULL);
    }
    return true;
}

static inline bool isAway(const Vec2& distance, fx32 left, fx32 right, fx32 height)
{
    return distance.x < -left || distance.x > right || MATH_ABS(distance.y) > height;
}

bool Flipper::openState(void*)
{
    if (updateStep == 0) {
        SND::playSFX(SFX_FLIPPER, &position);
        restRotation.z = rotation.z;
        updateStep++;
    } else if (updateStep != -1) {
        Vec2 distance;
        getClosestPlayer(&distance.x, &distance.y);
        s32 height = NEAR_HEIGHT;
        if (Game::getPlayer(0)->isMega())
            height = NEAR_HEIGHT_MEGA;
        bool away = false;
        switch (direction) {
        case UP_TO_RIGHT:
            away = isAway(distance, NEAR_BEHIND, NEAR_AHEAD, height);
            break;
        case UP_TO_LEFT:
            away = isAway(distance, NEAR_LEFT, NEAR_RIGHT, height);
            break;
        case DOWN_TO_RIGHT:
        case RIGHT_TO_UP:
        case RIGHT_TO_DOWN:
            away = isAway(distance, NEAR_BEHIND, NEAR_AHEAD, NEAR_HEIGHT);
            break;
        case DOWN_TO_LEFT:
        case LEFT_TO_UP:
        case LEFT_TO_DOWN:
            away = isAway(distance, NEAR_LEFT, NEAR_RIGHT, NEAR_HEIGHT);
            break;
        }
        if (away == true)
            switchState(&Flipper::shakeState, NULL);
    }
    return true;
}

bool Flipper::pushedState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        switch (direction) {
        case UP_TO_RIGHT:
        case DOWN_TO_RIGHT:
            collider.initRectEx(0, HALF_WIDTH, LENGTH, -HALF_WIDTH, NULL);
            break;
        case UP_TO_LEFT:
        case DOWN_TO_LEFT:
            collider.initRectEx(-LENGTH, HALF_WIDTH, 0, -HALF_WIDTH, NULL);
            break;
        }
    } else {
        switch (direction) {
        case UP_TO_RIGHT:
            rotation.z -= PUSHED_STEP;
            if (rotation.z <= ANGLE_RIGHT) {
                rotation.z = ANGLE_RIGHT;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case UP_TO_LEFT:
            rotation.z += PUSHED_STEP;
            if (rotation.z >= ANGLE_LEFT) {
                rotation.z = ANGLE_LEFT;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case DOWN_TO_RIGHT:
            rotation.z += PUSHED_STEP;
            if (rotation.z >= ANGLE_RIGHT) {
                rotation.z = ANGLE_RIGHT;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case DOWN_TO_LEFT:
            rotation.z -= PUSHED_STEP;
            if (rotation.z <= ANGLE_LEFT) {
                rotation.z = ANGLE_LEFT;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case RIGHT_TO_UP:
            rotation.z += FAST_STEP;
            if (rotation.z >= 0) {
                rotation.z = 0;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case RIGHT_TO_DOWN:
            rotation.z -= FAST_STEP;
            if ((u16)rotation.z <= (u16)ANGLE_DOWN) {
                rotation.z = ANGLE_DOWN;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case LEFT_TO_UP:
            rotation.z -= FAST_STEP;
            if (rotation.z <= 0) {
                rotation.z = 0;
                switchState(&Flipper::openState, NULL);
            }
            break;
        case LEFT_TO_DOWN:
            rotation.z += FAST_STEP;
            if ((u16)rotation.z >= (u16)ANGLE_DOWN) {
                rotation.z = ANGLE_DOWN;
                switchState(&Flipper::openState, NULL);
            }
            break;
        }
    }
    return true;
}

bool Flipper::closedState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1 && pushed) {
        Vec2 distance;
        getClosestPlayer(&distance.x, &distance.y);
        bool opens = false;
        switch (direction) {
        case UP_TO_RIGHT:
        case DOWN_TO_RIGHT:
            if (distance.x < 0)
                opens = true;
            break;
        case UP_TO_LEFT:
        case DOWN_TO_LEFT:
            if (distance.x > 0)
                opens = true;
            break;
        case RIGHT_TO_UP:
        case LEFT_TO_UP:
            opens = true;
            collider.initRectEx(-HALF_WIDTH, LENGTH, HALF_WIDTH, 0, NULL);
            break;
        case RIGHT_TO_DOWN:
            if (distance.x > 10 && distance.x <= 45 && distance.y > 0) {
                opens = true;
                collider.initRectEx(-HALF_WIDTH, 0, HALF_WIDTH, -SHORT_LENGTH, NULL);
            }
            break;
        case LEFT_TO_DOWN:
            if (distance.x < -8 && distance.x > -56 && distance.y > 0) {
                opens = true;
                collider.initRectEx(-HALF_WIDTH, 0, HALF_WIDTH, -SHORT_LENGTH, NULL);
            }
            break;
        }
        if (opens == true)
            switchState(&Flipper::pushedState, NULL);
        pushed = false;
    }
    return true;
}

bool Flipper::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

void Flipper::activeCallback(ActiveCollider& self, ActiveCollider&)
{
    Flipper& flipper = *(Flipper*)self.owner;
    if (flipper.isInState(&Flipper::closedState)
        && (flipper.direction == RIGHT_TO_UP || flipper.direction == LEFT_TO_UP))
        flipper.pushed = true;
}

void Flipper::sideCallback(StageActor& self, StageActor& other)
{
    if (other.actorType == ACTOR_STAGE_ENTITY)
        return;
    Flipper& flipper = (Flipper&)self;
    if (flipper.isInState(&Flipper::closedState) && flipper.direction <= DOWN_TO_LEFT)
        flipper.pushed = true;
}

void Flipper::bottomCallback(StageActor&, StageActor&)
{
}

void Flipper::topCallback(StageActor& self, StageActor& other)
{
    if (other.actorType == ACTOR_STAGE_ENTITY)
        return;
    Flipper& flipper = (Flipper&)self;
    if (flipper.direction == RIGHT_TO_DOWN || flipper.direction == LEFT_TO_DOWN)
        flipper.pushed = true;
}

bool Flipper::onPrepareResources()
{
    if (!models[0].create(FS::Cache::getFile(FILE_MODEL_0), 0, 0))
        return false;
    return models[1].create(FS::Cache::getFile(FILE_MODEL_1), 0, 0);
}

bool Flipper::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL_0, false);
    FS::Cache::loadFile(FILE_MODEL_1, false);
    return true;
}

Object* Flipper::construct()
{
    return new Flipper;
}
