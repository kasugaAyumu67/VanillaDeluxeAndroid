#pragma once

#include "Actors/Lift.hpp"
#include "Physics/LineController.hpp"

// A lift that follows dotted lines. Object 0xB6.
class LineLift : public Lift {
public:
    typedef bool (LineLift::*StateFunction)(void* arg);

    enum Setting {
        SETTING_LEFTWARDS_SHIFT = 16,
        SETTING_LEFTWARDS = 1 << SETTING_LEFTWARDS_SHIFT,
        SETTING_WAITS_SHIFT = 20,
        SETTING_WAITS = 1 << SETTING_WAITS_SHIFT,       // until a player stands on it
        SETTING_SPEED_SHIFT = 24,
        SETTING_SPEED = 3 << SETTING_SPEED_SHIFT,       // index of speeds
        SETTING_EVENT = 0x10000000                      // it is only there while its event is on
    };

    RotatingPlatform platform;
    LineController line;
    StateFunction updateFunction;
    Vec3 startPosition;
    u32 needsEvent;
    s8 updateStep;

    LineLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~LineLift() {}
    virtual bool updateMain();

    bool moveState(void* arg);
    bool waitState(void* arg);
    bool hiddenState(void* arg);
    void startLine();
    bool isPlayerOn() const;
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();

    static const s16 speeds[2][4];          // by SETTING_LEFTWARDS
    static const ActorProfile profile;
};
CHECK_SIZEOF(LineLift, 0x534);

inline bool isSet(const LineLift::StateFunction& function) { return *(const u32*)&function != 0; }
