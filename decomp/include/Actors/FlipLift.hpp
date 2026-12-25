#pragma once

#include "Actors/Lift.hpp"
#include "Graphics/Model.hpp"

// A lift that turns over again and again: both of its sides can be stood on. Object 0xA4.
class FlipLift : public LiftBase {
public:
    typedef bool (FlipLift::*StateFunction)(s32 arg);

    enum Setting { SETTING_LONG = 1 };      // eight tiles, not four

    Model model;
    RotatingPlatform platforms[2];
    StateFunction updateFunction;
    s8 updateStep;                          // -1: the state ends
    u8 waitTimer;
    u8 turnTimer;
    u8 isLong;

    FlipLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~FlipLift() {}
    virtual bool updateMain();

    bool turnState(s32 arg);
    bool waitState(s32 arg);
    bool updateState(s32 arg);
    bool switchState(StateFunction function, s32 arg);

    static bool loadResources();
    static Object* construct();

    static const u32 modelFiles[2];         // by isLong
    static const ActorProfile profile;
};
CHECK_SIZEOF(FlipLift, 0x570);

inline bool isSet(const FlipLift::StateFunction& function) { return *(const u32*)&function != 0; }
