#pragma once

#include "Actors/Lift.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Model.hpp"

// A turning wheel with three lifts that stay level. Object 0xAF.
class TripleWheelLift : public LiftBase {
public:
    enum { LIFT_COUNT = 3 };

    enum Setting {
        SETTING_LARGE = 1,
        SETTING_CLOCKWISE = 0x10000,
        SETTING_SLOW = 0x1000000
    };

    Model wheel;
    LiftPicture picture;
    RotatingPlatform platforms[LIFT_COUNT];
    Vec3 pictureOffset;
    fx32 width;                             // of a lift
    s16 wheelAngle;
    s16 turnSpeed;
    u8 radius;                              // pixels
    u8 large;

    TripleWheelLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TripleWheelLift() {}
    virtual bool updateMain();

    void throwOffSunkPlayers();
    void linkPlatforms();
    void placePlatforms();
    void renderLifts();
    void updatePlatforms();
    void removePlatforms();
    void initPlatforms(s32 large);

    static bool loadResources();
    static Object* construct();

    static const u8 radii[2];               // these by SETTING_LARGE
    static const u32 modelFiles[2];
    static const fx32 platformHalfWidths[2];
    static const fx32 pictureOffsetsX[2];
    static const fx32 widths[2];
    static const s16 turnSpeeds[2][2];      // by SETTING_SLOW and SETTING_CLOCKWISE
    static const ActorProfile profile;
};
CHECK_SIZEOF(TripleWheelLift, 0x624);
