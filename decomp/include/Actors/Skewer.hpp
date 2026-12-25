#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/ActiveCollider.hpp"

// A large spiked pillar that shoots out of a wall, a floor or a ceiling, waits and goes back in. Objects 0xD8 to 0xDF:
// the four directions, and the same four for shorter ways ("distanced").
class Skewer : public StageEntity {
public:
    enum Step {
        STEP_INVALID = -1,
        STEP_RETRACTED,
        STEP_EXPANDING,
        STEP_EXPANDED,
        STEP_RETRACTING
    };
    enum { STEP_COUNT = STEP_RETRACTING + 1 };

    enum Direction {                        // the way it shoots out
        DOWN,
        UP,
        LEFT,
        RIGHT,
        DIRECTION_COUNT
    };

    enum Speed {
        SPEED_REGULAR,
        SPEED_FAST,
        SPEED_SLOW,
        SPEED_COUNT
    };

    enum Setting {
        SETTING_RETRACT_DELAY = 0xFFF,      // frames; for a distanced one these two have only 8 bits
        SETTING_EXPAND_DELAY = 0xFFF000,
        SETTING_DISTANCE = 0xF00000,        // Distance; distanced ones only
        SETTING_TIMING = 0x3000000,         // Timing
        SETTING_WAITS = 0x8000000,          // it starts with the whole expandDelay, not at its end
        SETTING_SPEED = 0x30000000,
        SETTING_BEHIND = 0x80000000         // behind the ground, for actors in that layer
    };

    enum Timing {
        TIMING_SYNCHRONIZED,                // with all of the same speed, from when the first one was seen
        TIMING_OWN,
        TIMING_STARTS_EXPANDED
    };

    enum Distance {                         // of 16 tiles
        DISTANCE_7_TILES = 1,
        DISTANCE_14_TILES,
        DISTANCE_10_TILES
    };

    enum {                                  // frames
        EXPAND_TIME_FAST = 27,
        EXPAND_TIME_REGULAR = 48,
        EXPAND_TIME_SLOW = 112
    };

    typedef fx32 (Skewer::*FormulaFunction)(u32 time);     // how far it is out

    struct MovementProgram {
        u32 duration;
        FormulaFunction formula;
    };
    CHECK_SIZEOF(MovementProgram, 0xC);

    u8 pillarDirection;                     // Direction
    s8 distanced;                           // bool
    Model model;
    ActiveCollider pillarCollider;
    ActiveCollider tipCollider;
    u8 unk5E8[10];
    s8 submerged;                           // bool
    u8 speed;                               // Speed
    fx32 originPos;                         // x or y, when it is in
    FormulaFunction expandFormula;
    FormulaFunction retractFormula;
    u32 syncTimerOffset;
    u32 independentTimer;
    u32 retractDuration;
    u32 expandDelay;
    u32 expandDuration;
    u32 retractDelay;

    Skewer() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Skewer();
    virtual bool updateMain();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);

    void programStart();
    void prepareCollision();
    void installStates();
    Step getStepInfo(u32& stepTime, bool& reachedPeak, u32 timer) const;
    void onReachedPeak();
    fx32 retractingSlow(u32 time);
    fx32 retractingFast(u32 time);
    fx32 retractingRegular(u32 time);
    fx32 expandingSlow(u32 time);
    fx32 expandingFast(u32 time);
    fx32 expandingRegular(u32 time);
    void update();                          // SkewerMgr calls it
    bool isInCamera() const;

    static u32 getSkewerCount();
    static bool loadResources();

    static const AcConfig downTipAcConfig;
    static const AcConfig upPillarAcConfig;
    static const AcConfig upTipAcConfig;
    static const AcConfig leftPillarAcConfig;
    static const AcConfig leftTipAcConfig;
    static const AcConfig downPillarAcConfig;
    static const AcConfig rightPillarAcConfig;
    static const AcConfig rightTipAcConfig;
    static const s16 distanceTableFast[EXPAND_TIME_FAST];       // these three in pixels
    static const s16 distanceTableRegular[EXPAND_TIME_REGULAR];
    static const s16 distanceTableSlow[EXPAND_TIME_SLOW];
    static const FxRect boundingRectangles[DIRECTION_COUNT];
    static u32 syncTimer;                   // Game::actorTimer when all were moved last
};
CHECK_SIZEOF(Skewer, 0x620);

// All skewers of one speed. They move together, and it takes one in the picture to start them.
class SkewerMgr {
public:
    enum { SKEWERS_MAX = 12 };

    bool active;
    u8 count;
    u32 startTimer;                         // Game::actorTimer when they started
    Skewer* list[SKEWERS_MAX];

    SkewerMgr();
    ~SkewerMgr();

    bool link(Skewer* skewer);
    bool unlink(Skewer* skewer);
    void tryActivate();
    void updateList();

    static bool synchronize(u32 unused);    // moves all, once per frame

    // Of those that hit something in the same frame only one makes the sound: that locks the frame.
    static bool isFrameUnlocked();
    static void lockFrame();
    static void unlockFrame();

    static bool frameLocked;
    static SkewerMgr managers[Skewer::SPEED_COUNT];
};
CHECK_SIZEOF(SkewerMgr, 0x38);

// The eight objects are all the same class.
namespace SkewerDown { Object* construct(); extern const ActorProfile profile; }
namespace SkewerUp { Object* construct(); extern const ActorProfile profile; }
namespace SkewerLeft { Object* construct(); extern const ActorProfile profile; }
namespace SkewerRight { Object* construct(); extern const ActorProfile profile; }
namespace DistancedSkewerDown { Object* construct(); extern const ActorProfile profile; }
namespace DistancedSkewerUp { Object* construct(); extern const ActorProfile profile; }
namespace DistancedSkewerLeft { Object* construct(); extern const ActorProfile profile; }
namespace DistancedSkewerRight { Object* construct(); extern const ActorProfile profile; }
