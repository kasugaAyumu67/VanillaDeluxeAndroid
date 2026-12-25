#pragma once

#include "Actors/Lift.hpp"
#include "Graphics/Model.hpp"
#include "Physics/LineController.hpp"

// Four lifts around an axle that turns under the weight of the player on one of them: it rolls away, along a dotted line
// or without one straight to the side. Object 0xB7.
class RollingWheelLift : public LiftBase {
public:
    typedef bool (RollingWheelLift::*StateFunction)(void* arg);
    typedef void (RollingWheelLift::*RenderFunction)();

    struct Seat {
        RotatingPlatform platform;
        Vec2 position;                      // in the stage
        Vec2 lastPosition;
        u16 angle;                          // around the axle: 0 on the right
    };
    CHECK_SIZEOF(Seat, 0x8C);

    enum { SEAT_COUNT = 4 };

    enum Setting {
        SETTING_ON_LINE = 0x100000,
        SETTING_EVENT = 0x10000000          // it is only there while its event is on
    };

    Model axle;
    LiftPicture picture;
    Seat seats[SEAT_COUNT];
    RenderFunction renderFunction;
    StateFunction updateFunction;
    LineController line;
    Vec3 startPosition;
    u32 needsEvent;
    s16 wheelAngle;
    s16 turnSpeed;
    s8 updateStep;
    u8 onLine;

    RollingWheelLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~RollingWheelLift() {}
    virtual bool updateMain();

    bool rollState(void* arg);
    bool hiddenState(void* arg);
    void updateTurnSpeed();
    void slowDown();
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    void renderAll();
    void renderNothing();
    void linkSeats();
    void unlinkSeats();
    void updateSplashes();
    bool isBlocked();
    bool getPlayerAngle(s16* angle);        // that of the seat the player is on; false: on none
    void rememberPositions();
    void placeSeats();
    void renderSeats();
    void updateSeats();
    void removeSeats();
    void initSeats();
    bool isSolid(const Vec2& place);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(RollingWheelLift, 0x788);

inline bool isSet(const RollingWheelLift::StateFunction& function) { return *(const u32*)&function != 0; }
