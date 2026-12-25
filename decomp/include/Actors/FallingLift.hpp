#pragma once

#include "Actors/Lift.hpp"

// Falls for good once a player stands on it: object 0xAD.
class FallingLift : public Lift {
public:
    typedef bool (FallingLift::*StateFunction)(void* arg);

    enum Setting { SETTING_WIDTH = 3 };     // pairs of tiles, less one

    RotatingPlatform platform;
    Vec3 pictureOffset;
    StateFunction updateFunction;
    fx32 width;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~FallingLift() {}
    virtual bool updateMain();

    bool fallState(void* arg);
    bool waitState(void* arg);
    bool isPlayerOnIt() const;
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(FallingLift, 0x4C0);

inline bool isSet(const FallingLift::StateFunction& function) { return *(const u32*)&function != 0; }
