#pragma once

#include "Actors/Lift.hpp"
#include "Graphics/Model.hpp"

// Four lifts that go around an axle and stay level. Object 0xBA.
class WheelLift : public LiftBase {
public:
    typedef bool (WheelLift::*StateFunction)(void* arg);
    typedef void (WheelLift::*RenderFunction)();

    enum { LIFT_COUNT = 4 };

    enum Setting {
        SETTING_CLOCKWISE = 0x10000,
        SETTING_EVENT = 0x10000000          // it is only there while its event is on
    };

    Model axle;
    LiftPicture picture;
    RenderFunction renderFunction;
    StateFunction updateFunction;
    RotatingPlatform platforms[LIFT_COUNT];
    u32 needsEvent;
    s16 turnSpeed;
    s8 updateStep;

    WheelLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~WheelLift() {}
    virtual bool updateMain();

    bool turnState(void* arg);
    bool hiddenState(void* arg);
    void linkPlatforms();
    void unlinkPlatforms();
    void placePlatforms();
    void renderLifts();
    void updatePlatforms();
    void removePlatforms();
    void initPlatforms();
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    void renderAll();
    void renderNothing();

    static bool loadResources();
    static Object* construct();

    static const s16 turnSpeeds[2];
    static const ActorProfile profile;
};
CHECK_SIZEOF(WheelLift, 0x690);

inline bool isSet(const WheelLift::StateFunction& function) { return *(const u32*)&function != 0; }
