#pragma once

#include "Actors/Lift.hpp"
#include "Actors/MushroomPictures.hpp"
#include "Physics/LineController.hpp"

// What there is to stand on a mushroom: the top and a slope at each side.
class MushroomPlatforms {
public:
    enum { TOP, RIGHT, LEFT, COUNT };

    RotatingPlatform platforms[COUNT];

    // height: of the top above the middle. The slopes are placed later.
    void init(StageActor* owner, fx32 y, fx32 height, fx32 halfWidth, fx32 slopeWidth, s16 slopeAngle);
    void setModifier(u8 modifier);
    void link();
    void unlink();
    void follow();
};
CHECK_SIZEOF(MushroomPlatforms, 0x150);

// A tall mushroom that sways, and that can get longer and shorter with it. Object 0xBD.
class SwayingMushroom : public LiftBase {
public:
    typedef bool (SwayingMushroom::*StateFunction)(void* arg);

    enum Setting {
        SETTING_SPEED = 0x3F,               // signed
        SETTING_REACH = 0x700,              // how far it sways, in units of 0x800
        SETTING_WIDTH = 0x7000,             // of the cap: its middle pieces
        SETTING_STRETCH = 0x30000,          // how much longer it gets, in 16 pixels
        SETTING_LONG = 0x40000,
        SETTING_WAITS = 0x80000,            // until a player stands on it
        SETTING_STRETCHES = 0x200000,
        SETTING_TYPE = 0x800000             // MushroomCap::Type
    };

    MushroomPlatforms platforms;
    SwayingMushroomPicture picture;
    Vec3 pictureOrigin;                     // its middle. The position is its foot
    StateFunction updateFunction;
    fx32 capHeight;                         // from the picture's top to the cap's surface
    fx32 stretch;                           // half of what it gets longer
    fx32 shortLength;
    fx32 halfWidth;                         // of the top platform
    fx32 surfaceHeight;                     // of that above the middle
    s16 swaySpeed;
    u16 swayAngle;                          // where it is in the movement
    u16 reach;
    u16 angle;
    s8 updateStep;
    u8 type;                                // MushroomCap::Type

    SwayingMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SwayingMushroom() {}
    virtual bool updateMain();

    void updateSwaying();                   // both that and the length
    bool swayState(void* arg);
    bool waitState(void* arg);
    bool isPlayerOn();
    void placePlatforms(const Vec2& center, u16 angle);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const fx32 lengths[2];
    static const ActorProfile profile;

private:
    fx32 getLength() const;                 // the longest where it leans the most, twice in a movement
    void setLength(fx32 length);            // but for the picture's
    void updateAngle();
};
CHECK_SIZEOF(SwayingMushroom, 0x700);

inline bool isSet(const SwayingMushroom::StateFunction& function) { return *(const u32*)&function != 0; }

// One that goes off as soon as a player stands on it, at random lengths. Object 0xC3.
class WanderingMushroom : public SwayingMushroom {
public:
    typedef bool (WanderingMushroom::*WanderFunction)();

    enum Setting {
        SETTING_WANDER_SPEED = 0xF000000,
        SETTING_ON_LINE = 0x10000000,       // it follows the dotted line
        SETTING_ONCE = 0x80000000           // it doesn't come back
    };

    enum Phase {
        PHASE_GROWING,                      // it sways and stretches more and more
        PHASE_SHORT,
        PHASE_RANDOM
    };

    const WanderFunction* updateWander;
    LineController line;
    fx32 speeds[2];                         // by direction
    s32 speed;
    u32 onLine;
    u16 normalReach;
    u16 wideReach;
    u16 narrowReach;
    u16 growingReach;
    u8 phase;                               // Phase
    u8 growingStretch;                      // pixels, like the next one
    u8 fullStretch;
    bool swaysLeft;                         // the half it is in
    s8 wanderStep;

    WanderingMushroom() {}
    virtual s32 onCreate();
    virtual ~WanderingMushroom() {}
    virtual bool updateMain();

    bool wanderState();
    bool waitState();
    bool updateWandering();
    bool switchWandering(const WanderFunction& function);

    static Object* construct();

    static const CollisionMgr::PointSensor sideSensor;
    static const WanderFunction waitFunction;
    static const WanderFunction wanderFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(WanderingMushroom, 0x798);

inline void MushroomPlatforms::init(StageActor* owner, fx32 y, fx32 height, fx32 halfWidth, fx32 slopeWidth,
                                    s16 slopeAngle)
{
    platforms[TOP].init(owner, 0, y, height, halfWidth, -halfWidth, 0, 0, NULL);
    platforms[TOP].flags = Platform::LEDGE_RIGHT | Platform::LEDGE_LEFT;
    platforms[TOP].flags |= Platform::EXACT_RIGHT | Platform::EXACT_LEFT;

    platforms[RIGHT].init(owner, 0, 0, 0, slopeWidth, 0, -slopeAngle, 0, NULL);
    platforms[RIGHT].flags = Platform::LEDGE_LEFT;
    platforms[RIGHT].flags |= Platform::EXACT_LEFT;

    platforms[LEFT].init(owner, 0, 0, 0, 0, -slopeWidth, slopeAngle, 0, NULL);
    platforms[LEFT].flags = Platform::LEDGE_RIGHT;
    platforms[LEFT].flags |= Platform::EXACT_RIGHT;
}

inline void MushroomPlatforms::setModifier(u8 modifier)
{
    platforms[TOP].modifier = modifier;
    platforms[RIGHT].modifier = modifier;
    platforms[LEFT].modifier = modifier;
}

inline void MushroomPlatforms::link()
{
    platforms[TOP].link();
    platforms[RIGHT].link();
    platforms[LEFT].link();
}

inline void MushroomPlatforms::unlink()
{
    platforms[TOP].unlink();
    platforms[RIGHT].unlink();
    platforms[LEFT].unlink();
}

inline void MushroomPlatforms::follow()
{
    platforms[TOP].follow();
    platforms[RIGHT].follow();
    platforms[LEFT].follow();
}
