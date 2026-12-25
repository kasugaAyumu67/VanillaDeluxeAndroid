#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/LineController.hpp"
#include "Physics/Platform.hpp"

class Player;

struct LiftSide {
    fx32 height;                            // from the lift's middle
    fx32 right;                             // the ends, along the side
    fx32 left;
    s16 angle;
};
CHECK_SIZEOF(LiftSide, 0x10);

struct LiftShape {
    const LiftSide* sides;                  // counterclockwise, from the top
    u8 sideCount;
};

// A lift with several sides, each a platform while it looks up enough to stand on.
class PolygonLift : public StageEntity {
public:
    LineController line;
    const LiftShape* shape;
    RotatingPlatform* sidePlatforms;        // one for each side: whoever derives from this has them
    Player* riders[2];                      // by player
    u8 created;
    u8 isSolid;

    PolygonLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual ~PolygonLift();
    virtual bool updateMain();

    Player** findRiders();
    void clearPlatforms();
    void setupPlatforms(const LiftShape& shape, RotatingPlatform* platforms);

    static const LiftShape noShape;
};
CHECK_SIZEOF(PolygonLift, 0x47C);

// It turns and can follow dotted lines, faster the faster it turns.
class TurningLift : public PolygonLift {
public:
    typedef bool (TurningLift::*StateFunction)(void* arg);

    enum Setting {
        SETTING_KIND = 0x300,               // Kind
        SETTING_CLOCKWISE = 0x10000,
        SETTING_FOLLOWS_LINE = 0x100000,
        SETTING_FAST = 0x1000000,
        SETTING_LOWER = 0x10000000          // by half a tile
    };

    enum Kind {
        KIND_EVEN,
        KIND_STOPS,                         // at each side
        KIND_TURNED_BY_RIDERS               // to the side they stand on
    };

    enum SizeState {
        SIZE_HIDDEN,
        SIZE_GROWING,                       // it swings around its full size
        SIZE_FULL,
        SIZE_SHRINKING
    };

    Vec3 spawnPosition;
    StateFunction updateFunction;
    s16 turnSpeed;
    s16 size;
    s16 swing;
    u16 swingAngle;
    s8 updateStep;                          // -1: the state ends
    u8 needsEvent;
    u8 followsLine;
    u8 stopTime;
    u8 stopTimer;
    u8 side;                                // the one it stops at
    u8 sizeState;                           // SizeState

    TurningLift() {}
    virtual s32 onCreate();
    virtual ~TurningLift() {}
    virtual bool updateMain();

    // Each kind has a state for while its event is off.
    bool riddenState(void* arg);
    bool riddenHiddenState(void* arg);
    bool clockwiseTurnState(void* arg);
    bool clockwiseStopState(void* arg);
    bool clockwiseHiddenState(void* arg);
    bool counterclockwiseTurnState(void* arg);
    bool counterclockwiseStopState(void* arg);
    bool counterclockwiseHiddenState(void* arg);
    bool evenTurnState(void* arg);
    bool evenHiddenState(void* arg);

    s32 getRiderPush();                     // how much faster they make it turn
    void disappear();
    void appear();                          // where it was at the start
    void updateLineSpeed();
    void show();                            // these five are as in Lift
    void shrink();
    void grow();
    void updateSize();
    void hide();
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static const u8 stopTimes[2];           // by SETTING_FAST
    static const s16 stopSpeeds[2][2];      // and by SETTING_CLOCKWISE
    static const s16 evenSpeeds[2][2];

private:
    void begin(StateFunction shownState, StateFunction hiddenState);
    bool isEventOff() const;
    void setScale(fx32 factor);
};
CHECK_SIZEOF(TurningLift, 0x4A4);

inline bool isSet(const TurningLift::StateFunction& function) { return *(const u32*)&function != 0; }

// 64 x 32 pixels. Object 0xB3.
class RectangleLift : public TurningLift {
public:
    enum { SIDE_COUNT = 4 };

    Model model;
    RotatingPlatform platforms[SIDE_COUNT];

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~RectangleLift() {}

    static bool loadResources();
    static Object* construct();

    static const LiftSide sides[SIDE_COUNT];
    static const LiftShape rectangle;
    static const ActorProfile profile;
};
CHECK_SIZEOF(RectangleLift, 0x6F4);

// Object 0xB4.
class TriangleLift : public TurningLift {
public:
    enum { SIDE_COUNT = 3 };

    Model model;
    RotatingPlatform platforms[SIDE_COUNT];

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TriangleLift() {}

    static bool loadResources();
    static Object* construct();

    static const LiftSide sides[SIDE_COUNT];
    static const LiftShape triangle;
    static const ActorProfile profile;
};
CHECK_SIZEOF(TriangleLift, 0x684);

// 48 x 48 pixels. Object 0xB5.
class SquareLift : public TurningLift {
public:
    enum { SIDE_COUNT = 4 };

    Model model;
    RotatingPlatform platforms[SIDE_COUNT];

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SquareLift() {}

    static bool loadResources();
    static Object* construct();

    static const LiftSide sides[SIDE_COUNT];
    static const LiftShape square;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SquareLift, 0x6F4);
