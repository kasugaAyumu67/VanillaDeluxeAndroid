#pragma once

#include "Actors/Lift.hpp"

// Makes lifts that go by, one after another. Object 0xB1.
class LiftSpawner : public StageEntity {
public:
    enum Setting {
        SETTING_KIND = 0x30000,             // 0: up, 1: down, 2: to the right, 3: to the left
        SETTING_KEEP_ACTIVE = 0x10000000    // it and its lifts also go on far from the players
    };

    enum { KIND_COUNT = 4 };

    struct Kind {
        u32 settings;                       // of the lifts
        u8 direction;                       // PassingLift::Direction
    };

    const Kind* kind;
    u16 timer;
    bool keepsActive;

    LiftSpawner() {}
    virtual s32 onCreate();
    virtual ~LiftSpawner();
    virtual bool updateMain();

    static Object* construct();

    static const Kind kinds[KIND_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(LiftSpawner, 0x3FC);

// One of them: goes on until it is out of its view. Object 0xB2.
class PassingLift : public Lift {
public:
    enum Setting {
        SETTING_DIRECTION = 3,
        SETTING_KEEP_ACTIVE = 0x10000000
    };

    enum Direction {
        DIRECTION_UP,
        DIRECTION_DOWN,
        DIRECTION_LEFT,
        DIRECTION_RIGHT,
        DIRECTION_COUNT
    };

    struct Movement {
        fx32 offsetX;                       // of the first place, from the spawner
        fx32 offsetY;
        fx32 velocityX;
        fx32 velocityY;
    };

    RotatingPlatform platform;
    bool keepsActive;

    PassingLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~PassingLift();
    virtual bool updateMain();

    static Object* construct();

    static const Movement movements[DIRECTION_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(PassingLift, 0x4A4);
