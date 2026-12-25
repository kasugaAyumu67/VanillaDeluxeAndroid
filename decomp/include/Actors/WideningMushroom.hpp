#pragma once

#include "Actors/SwayingMushroom.hpp"

// A mushroom whose cap gets wide and narrow in turns; all with the same setting do it together. Object 0xC1.
class WideningMushroom : public LiftBase {
public:
    typedef bool (WideningMushroom::*StateFunction)(void* arg);

    enum Setting {
        SETTING_HEIGHT = 7,                 // in 16 pixels, less 2
        SETTING_OTHER_TURN = 0x10,          // it is narrow while others are wide
        SETTING_NARROW = 0x100              // not as wide as others
    };

    MushroomPlatforms platforms;
    WideningMushroomPicture picture;
    Vec3 spawnPosition;
    StateFunction updateFunction;
    fx32 halfRange;                         // of the width
    fx32 width;                             // of the cap's middle, from 0
    fx32 pictureWidth;                      // the same, but it shakes before it changes
    fx32 lastWidth;
    fx32 capSwing;                          // how much thicker and thinner the cap gets
    fx32 height;
    s16 widthAngle;                         // 0 narrow, -0x8000 wide
    u16 shakeAngle;
    s8 updateStep;
    u8 timer;

    WideningMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~WideningMushroom() {}
    virtual bool updateMain();

    void startCycle();                      // where Game::actorTimer says it is by now
    bool narrowState(void* arg);            // the states follow each other in this order
    bool narrowShakeState(void* arg);
    bool narrowPauseState(void* arg);
    bool widenState(void* arg);
    bool wideState(void* arg);
    bool wideShakeState(void* arg);
    bool widePauseState(void* arg);
    bool shrinkState(void* arg);
    void updatePlatforms();
    void moveRiders();                      // along with the width
    bool isRollingShell(const PlatformMgr& manager);
    void placePlatforms();
    fx32 getWidth(u16 angle);               // also sets the picture's thickness
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const fx32 halfRanges[2];
    static const ActorProfile profile;
};
CHECK_SIZEOF(WideningMushroom, 0x710);

inline bool isSet(const WideningMushroom::StateFunction& function) { return *(const u32*)&function != 0; }
