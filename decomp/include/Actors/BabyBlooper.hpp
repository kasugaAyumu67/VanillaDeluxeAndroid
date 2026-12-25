#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A baby that a Blooper let go: it swims away in curves and vanishes after a while. Object 0x92.
class BabyBlooper : public StageEntity {
public:
    typedef bool (BabyBlooper::*StateFunction)();

    enum { BABY_BLOOPER = 0x92 };           // the object

    enum Setting {
        SETTING_WAY = 3,                    // one of four, to each corner
        SETTING_TIME = 0xFF0,
        SETTING_TIME_SHIFT = 4
    };

    ModelAnm model;
    StateFunction updateFunction;
    s16 swingCountX;                        // odd: slower and then the other way
    s16 swingCountY;
    s8 updateStep;                          // -1: the state ends
    u8 lifeTimer;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BabyBlooper() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    bool updateState();
    bool switchState(StateFunction function);
    bool swimState();

    static Object* construct();

    static const s8 swingSteps[2];          // by whether the count is odd, as swingLimits; upside down for y
    static const u8 startSwingCountsY[4];   // by way, as the next three
    static const u8 startSwingCountsX[4];
    static const s8 startVelocitiesY[4];
    static const s8 startVelocitiesX[4];
    static const fx32 swingLimits[2];
    static const u8 bobOffsetsY[16];        // pixels down, in the picture only
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(BabyBlooper, 0x4AC);

inline bool isSet(const BabyBlooper::StateFunction& function) { return *(const u32*)&function != 0; }
