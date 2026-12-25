#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// The snowball that a Snow Spike throws; it grows while it rolls: object 0x9C.
class Snowball : public StageEntity {
public:
    typedef bool (Snowball::*StateFunction)(void* arg);

    enum ObjectID { SNOWBALL_ID = 0x9C };

    Model model;
    StateFunction updateFunction;
    CollisionMgr::LineSensorH top;          // these grow with it
    CollisionMgr::LineSensorH bottom;
    CollisionMgr::LineSensorV side;
    FxRect hitbox;                          // at first
    fx32 size;                              // 1: as it was thrown
    fx32 rolledWay;                         // since it grew last
    u32 snowEmitter;
    u8 unk4D8;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Snowball() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    bool mainState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::LineSensorH topSensor;
    static const CollisionMgr::LineSensorH bottomSensor;
    static const CollisionMgr::LineSensorV sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void grow();
};
CHECK_SIZEOF(Snowball, 0x4DC);

inline bool isSet(const Snowball::StateFunction& function) { return *(const u32*)&function != 0; }
