#pragma once

#include "Actors/Lift.hpp"

// A bridge of two halves that open upward, with an event or from time to time. Object 0xE6.
class DrawBridge : public StageEntity {
public:
    typedef void (DrawBridge::*StateFunction)();

    enum { HALF_COUNT = 2 };                // the left one first

    enum State {
        STATE_DOWN,
        STATE_RISING,
        STATE_BOUNCING_UP,                  // it has just stopped
        STATE_UP,
        STATE_FALLING,
        STATE_BOUNCING_DOWN,
        STATE_COUNT
    };

    enum Setting {
        SETTING_EVENT_OPENS = 0xF,          // not 0: it is up while the event is on, else down
        SETTING_SPEED_SHIFT = 12,           // 4 bits each
        SETTING_ANGLE_SHIFT = 16,           // of the open bridge, in units of 0x800
        SETTING_TIME_UP_SHIFT = 20,         // without an event, in half seconds
        SETTING_TIME_DOWN_SHIFT = 24,
        SETTING_WIDTH_SHIFT = 28            // of each half, in tiles
    };

    RotatingPlatform platforms[HALF_COUNT];
    LiftPicture pictures[HALF_COUNT];
    StateFunction updateFunction;
    s32 state;                              // State
    BOOL stateBegins;
    s32 timer;
    fx32 pictureX[HALF_COUNT];
    fx32 halfWidth;                         // of the whole bridge
    s16 turnSpeed;
    s16 bounceSpeed;
    s16 bounceStart;                        // the speed each bounce begins with: half of the last one's
    s16 bounceAccel;
    s16 openAngle;
    u16 bouncesLeft;
    u8 eventOpens;

    DrawBridge() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~DrawBridge() {}
    virtual bool updateMain();

    bool isMeantDown(bool isDown);          // counts the time
    void updatePlatforms();
    void updateState();
    void switchState(State state);

    void updateBounceDown();
    void beginBounceDown();
    void updateFalling();
    void beginFalling();
    void updateUp();
    void beginUp();
    void updateBounceUp();
    void beginBounceUp();
    void updateRising();
    void beginRising();
    void updateDown();
    void beginDown();

    static bool loadResources();
    static Object* construct();

    static RotatingPlatformInfo platformInfos[HALF_COUNT];
    static const StateFunction beginFunctions[STATE_COUNT];
    static const StateFunction updateFunctions[STATE_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(DrawBridge, 0x56C);
