#pragma once

#include "Actors/Lift.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Platform.hpp"

// A lift that knows who stands on it, and on which side.
class WeighedLift : public StageEntity {
public:
    typedef bool (WeighedLift::*StateFunction)(void* arg);
    typedef void (WeighedLift::*RenderFunction)();

    enum Setting { SETTING_WIDTH = 7 };         // tiles

    LiftPicture picture;
    RotatingPlatform platform;
    Vec3 pictureOffset;
    StateFunction updateFunction;
    RenderFunction renderFunction;
    fx32 width;
    fx32 halfWidth;                             // the platform's
    fx32 torque;                                // how far the players on it are right of the middle, all together
    bool playersOn[2];
    s8 updateStep;
    bool hasPlatform;

    WeighedLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~WeighedLift();
    virtual bool updateMain();

    bool isPlayerOn(s32 playerID) const { return playersOn[playerID]; }
    bool isAnyPlayerOn() const;
    void updateWeight();
    void render();
    bool weighState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
};
CHECK_SIZEOF(WeighedLift, 0x4C8);

// One of the two that hang from a balance, which moves them. Object 0xB0.
class BalanceLift : public WeighedLift {
public:
    typedef bool (BalanceLift::*StateFunction)(void* arg);

    StateFunction hangFunction;
    s16 swingAngle;
    s16 swing;                                  // how far it turns
    s8 hangStep;

    BalanceLift() {}
    virtual s32 onCreate();
    virtual ~BalanceLift();
    virtual bool updateMain();

    void startSwing();                          // away from the heavier side; not while it still swings
    void updateSwing();
    bool hangState(void* arg);
    bool fallState(void* arg);
    bool updateHang(void* arg);
    bool switchHang(StateFunction function, void* arg);

    static Object* construct();
    static bool loadResources();
    static const ActorProfile profile;
};
CHECK_SIZEOF(BalanceLift, 0x4D8);

inline bool isSet(const WeighedLift::StateFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const BalanceLift::StateFunction& function) { return *(const u32*)&function != 0; }

// The balance's hold on one of its lifts, until that falls or is gone.
class BalanceLiftHandle {
public:
    BalanceLift* lift;

    const Vec3* getPosition() const;            // NULL without a lift
    bool isPlayerOn(s32 playerID) const;
    bool isAnyPlayerOn() const;
    void drop();
    void startSwing();
    void setY(fx32 y);
    void destroy();
    void set(Actor* actor);
};
CHECK_SIZEOF(BalanceLiftHandle, 4);
