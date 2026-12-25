#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/Collider.hpp"

// A donut block somebody stands on: it shakes, then it falls. When nobody stands on it any more before that, it is a tile
// again. Object 0x47; Block::dropDonut makes it.
class DonutLift : public StageEntity {
public:
    typedef bool (DonutLift::*StateFunction)();

    const StateFunction* updateFunction;
    Collider collider;
    Vec3 colliderScale;
    fx32 offsetX;                           // of the picture, while it shakes
    u16 fallCountdown;
    u16 destroyCountdown;                   // since nobody stands on it
    s8 topTouchPlayerID[2];                 // or -1
    u16 unk47E;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~DonutLift() {}
    virtual bool updateMain();
    virtual void updateAnimation();

    bool mainState();
    void tryTileSwap();
    void updateState();
    bool switchState(const StateFunction& function);

    static void topColliderCallback(StageActor& self, StageActor& other);
    static Object* construct();

    static const StateFunction sMain;
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
    static GXOamAttr* picture;
    static GXOamAttr sprite[];
};
CHECK_SIZEOF(DonutLift, 0x484);

// One of two tiles, which always falls: object 0x48.
class WideDonutLift : public StageEntity {
public:
    typedef bool (WideDonutLift::*StateFunction)();

    const StateFunction* updateFunction;
    Collider collider;
    Vec3 colliderScale;
    fx32 offsetX;
    u16 fallCountdown;
    u16 unk47A;
    s8 topTouchPlayerID[2];                 // always -1
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~WideDonutLift() {}
    virtual bool updateMain();

    bool mainState();
    void updateState();
    bool switchState(const StateFunction& function);

    static Object* construct();

    static const StateFunction sMain;
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
    static GXOamAttr* picture;
};
CHECK_SIZEOF(WideDonutLift, 0x480);
