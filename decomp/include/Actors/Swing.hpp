#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A swing that never stops. Object 0xE4.
class Swing : public StageEntity {
public:
    enum Setting {                          // 4 bits each
        SETTING_START_SHIFT = 16,           // where in its movement it begins, in sixteenths
        SETTING_SPEED_SHIFT = 20,
        SETTING_REACH_SHIFT = 24,           // how far it swings, in units of 0x400
        SETTING_SCALE_SHIFT = 28            // in halves
    };

    Model model;
    RotatingPlatform platform;
    fx32 reach;                             // an angle
    u16 swingAngle;
    u16 swingSpeed;

    Swing() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Swing() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(Swing, 0x4FC);
