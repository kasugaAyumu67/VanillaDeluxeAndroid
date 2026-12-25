#pragma once

#include "Actors/Lift.hpp"

// Goes off in one direction as soon as a player stands on it. Object 0xAE.
class OneWayLift : public Lift {
public:
    typedef bool (OneWayLift::*StateFunction)(void* arg);
    typedef void (OneWayLift::*RenderFunction)();

    enum Setting {
        SETTING_WIDTH = 0xF,                // tiles, less one
        SETTING_EVENT = 0x100,              // it is only there while its event is on
        SETTING_DIRECTION = 0x30000,        // up, down, right or left
        SETTING_STAYS_BELOW = 0x100000,     // it doesn't go higher than some place near the top of the area
        SETTING_SPEED = 0x3000000           // fast to slow
    };

    enum { SPEED_COUNT = 3, DIRECTION_COUNT = 4 };

    RotatingPlatform platform;
    Vec3 pictureOffset;
    StateFunction updateFunction;
    RenderFunction renderFunction;
    Vec3 spawnPosition;
    fx32 width;
    u32 needsEvent;
    s8 updateStep;
    bool staysBelow;

    OneWayLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~OneWayLift() {}
    virtual bool updateMain();

    void renderLift();
    void renderNothing();
    bool moveState(void* arg);
    bool waitState(void* arg);
    bool hiddenState(void* arg);
    bool pushPlayer();                      // true when one is on it
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();

    static const VecFx32Pair velocities[SPEED_COUNT][DIRECTION_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(OneWayLift, 0x4DC);

inline bool isSet(const OneWayLift::StateFunction& function) { return *(const u32*)&function != 0; }
