// ov010
#include "Actors/BalanceLift.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Heap.hpp"

enum { FILE_LIFT_TEXTURES = 0xC70B0596 };

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_MARGIN FX32(4)

const ActorProfile BalanceLift::profile = { BalanceLift::construct, 0xB0, 0xD7, BalanceLift::loadResources };

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

WeighedLift::~WeighedLift()
{
}

bool WeighedLift::isAnyPlayerOn() const
{
    bool any = false;
    for (u32 i = 0; i < 2; i++)
        any |= playersOn[i];
    return any;
}

s32 WeighedLift::onDestroy()
{
    if (!hasPlatform)
        return 1;
    platform.unlink();
    hasPlatform = false;
    return 0;
}

s32 WeighedLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool WeighedLift::updateMain()
{
    updateState(NULL);
    return true;
}

s32 WeighedLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    rotation.z = 0;
    torque = 0;
    hasPlatform = true;
    playersOn[0] = false;
    playersOn[1] = false;
    u32 tiles = settings & SETTING_WIDTH;
    width = tiles * TILE_SIZE;
    pictureOffset.x = -tiles * (TILE_SIZE / 2);
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    picture.setup(0);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    halfWidth = tiles * (TILE_SIZE / 2) + PLATFORM_MARGIN;
    platform.init(this, 0, 0, PLATFORM_HEIGHT, halfWidth, -halfWidth, rotation.z, 0, NULL);
    viewOffset.x = 0;
    viewOffset.y = 0;
    fx32 size = tiles * 16 + 16;
    activeSize.x = size;
    activeSize.y = size;
    renderSize.x = size;
    renderSize.y = size;
    updateFunction = NULL;
    switchState(&WeighedLift::weighState, NULL);
    return 1;
}

bool WeighedLift::weighState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &WeighedLift::render;
        platform.link();
        playersOn[0] = false;
        playersOn[1] = false;
    } else if (updateStep != -1) {
        updateWeight();
        platform.angle = rotation.z;
        platform.follow();
    }
    return true;
}

void WeighedLift::updateWeight()
{
    torque = 0;
    playersOn[0] = false;
    playersOn[1] = false;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor& rider = *manager->owner;
        if (rider.actorType != ACTOR_PLAYER)
            continue;
        s8 playerID = rider.linkedPlayerID;
        if ((u32)playerID < 2) {
            playersOn[playerID] = true;
            torque += manager->distance - halfWidth;
        }
    }
}

bool WeighedLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool WeighedLift::switchState(StateFunction function, void* arg)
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

void WeighedLift::render()
{
    Vec3 place = position;
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, pictureOffset, width, rotation.z);
}

bool WeighedLift::onPrepareResources()
{
    return picture.load(FILE_LIFT_TEXTURES);
}

bool BalanceLift::loadResources()
{
    LiftPicture::loadFile(FILE_LIFT_TEXTURES);
    return true;
}

BalanceLift::~BalanceLift()
{
}

void BalanceLift::startSwing()
{
    if (swing != 0)
        return;
    swingAngle = torque < 0 ? 0 : -0x8000;
    swing = 0x500;
}

bool BalanceLift::updateMain()
{
    updateSwing();
    updateHang(NULL);
    WeighedLift::updateMain();
    return true;
}

s32 BalanceLift::onCreate()
{
    if (!WeighedLift::onCreate())
        return 0;
    swingAngle = 0;
    swing = 0;
    updateSwing();
    hangFunction = NULL;
    switchHang(&BalanceLift::hangState, NULL);
    return 1;
}

bool BalanceLift::fallState(void*)
{
    if (hangStep == 0) {
        hangStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(-2.5);
        targetVelocity.z = 0;
        accelV = FX32(-0.125);
    } else if (hangStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        destroyInactive(0);
    }
    return true;
}

bool BalanceLift::hangState(void*)
{
    if (hangStep == 0)
        hangStep++;
    return true;
}

void BalanceLift::updateSwing()
{
    s16 newSwing = swing - (s16)((swing >> 2) + 4);
    if (newSwing < 0)
        newSwing = 0;
    rotation.z = FX_Sin(swingAngle) * swing >> 12;
    swingAngle += 0x1200;
    swing = newSwing;
}

bool BalanceLift::updateHang(void* arg)
{
    return (this->*hangFunction)(arg);
}

bool BalanceLift::switchHang(StateFunction function, void* arg)
{
    if (hangFunction == function)
        return true;
    if (isSet(hangFunction)) {
        hangStep = -1;
        (this->*hangFunction)(arg);
    }
    hangFunction = function;
    hangStep = 0;
    (this->*hangFunction)(arg);
    return true;
}

Object* BalanceLift::construct()
{
    return new BalanceLift;
}

const Vec3* BalanceLiftHandle::getPosition() const
{
    return lift != NULL ? &lift->position : NULL;
}

bool BalanceLiftHandle::isPlayerOn(s32 playerID) const
{
    return lift != NULL && lift->isPlayerOn(playerID);
}

bool BalanceLiftHandle::isAnyPlayerOn() const
{
    return lift != NULL && lift->isAnyPlayerOn();
}

void BalanceLiftHandle::drop()
{
    if (lift == NULL)
        return;
    lift->switchHang(&BalanceLift::fallState, NULL);
    lift = NULL;
}

void BalanceLiftHandle::startSwing()
{
    if (lift != NULL)
        lift->startSwing();
}

void BalanceLiftHandle::setY(fx32 y)
{
    if (lift != NULL)
        lift->position.y = y;
}

void BalanceLiftHandle::destroy()
{
    if (lift == NULL)
        return;
    lift->Base::destroy();
    lift = NULL;
}

void BalanceLiftHandle::set(Actor* actor)
{
    lift = (BalanceLift*)actor;
}
