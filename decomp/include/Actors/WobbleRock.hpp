#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A rock that tips to the side where the players stand, and falls when it has tipped too far: object 0xAA.
class WobbleRock : public StageEntity {
public:
    typedef bool (WobbleRock::*StateFunction)(void* arg);

    StateFunction updateFunction;
    Model model;
    RotatingPlatform platform;
    fx32 unused4FC;
    s16 tiltAngle;
    s16 lastAngle;
    s8 updateStep;                          // -1: the state ends
    s8 tiltVelocity;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~WobbleRock() {}
    virtual bool updateMain();

    bool fallState(void* arg);
    bool mainState(void* arg);
    void updateBalance();
    void updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(WobbleRock, 0x508);

inline bool isSet(const WobbleRock::StateFunction& function) { return *(const u32*)&function != 0; }
