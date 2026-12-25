#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/ActiveCollider.hpp"

// A shark, object 0x4A: swims to and fro, or, from a SharkSpawner, stops for a moment and rushes through the picture.
class Shark : public StageEntity3DAnm {
public:
    typedef bool (Shark::*StateFunction)();

    enum { SHARK = 0x4A };

    enum Type {                             // the lowest four bits of its settings
        TYPE_PATROL = 0,
        TYPE_SPAWNED = 2,
        TYPE_FROM_LEFT_EDGE = 3             // comes in there, wherever it was placed
    };

    enum RushKind {                         // the fourth
        RUSH_ROLLING_TO_AND_FRO,
        RUSH_FAST,
        RUSH_ON_ITS_SIDE,
        RUSH_KIND_COUNT
    };

    enum Setting {
        SETTING_DIRECTION_SHIFT = 4,        // TYPE_SPAWNED
        SETTING_SMALL_SHIFT = 8,
        SETTING_RUSH_KIND_SHIFT = 12
    };

    enum RushStep {
        RUSH_SWIMS_IN,                      // slower and slower
        RUSH_WAITS,
        RUSH_RUSHES
    };

    ActiveCollider mouthCollider;           // only the large one has it
    FxRect bodyRect;                        // for activeCollider, only the large one's
    FxRect mouthRect;
    const StateFunction* updateFunction;
    fx32 startX;
    fx32 centerDistance;                    // to the front
    fx32 centerHeight;
    fx32 animationSpeed;
    s32 rollAngle;
    u32 type;                               // Type
    u32 isSmall;                            // bool
    u32 rushKind;                           // RushKind
    u16 rollsBack;                          // bool
    u16 unk5B2;
    u16 rollDelay;
    u16 rushStep;                           // RushStep
    u16 waitTimer;
    u8 rollsOver;                           // bool: on its side, to stay like that
    u8 unk5BB;
    u8 isTurning;                           // bool
    u8 swimDirection;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Shark() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void placeAtLeftEdge();

    bool rushState();
    bool patrolState();

    void slowAnimation(fx32 step);
    bool updateSwimSpeed();                 // true: it stops and turns around
    void updateRolledRects();
    void die();
    void unlinkMouth();
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    // Those of two are by direction.
    static const s16 turnSteps[2];
    static const s16 rotationsY[2];
    static const s16 rollSteps[RUSH_KIND_COUNT];
    static const s16 rollLimits[RUSH_KIND_COUNT];
    static const fx32 swimInDecelerations[RUSH_KIND_COUNT];
    static const fx32 rolledVelocitiesFast[2];
    static const fx32 rushVelocitiesFast[2];
    static const fx32 rushVelocitiesRolling[2];
    static const fx32 rushVelocitiesOnSide[2];
    static const fx32 patrolStartVelocities[2];
    static const fx32 velocitiesFast[2];
    static const fx32 velocitiesOnSide[2];
    static const fx32 velocitiesRolling[2];
    static const fx32 defeatedVelocities[2];
    static const fx32 rushDecelerations[RUSH_KIND_COUNT];
    static const fx32 patrolVelocities[2];
    static const fx32 patrolAccel;
    static const fx32 patrolDistance;       // to both sides, before it slows down
    static const AcConfig acConfig;
    static const AcConfig smallAcConfig;
    static const StateFunction patrolFunction;
    static const StateFunction rushFunction;
    static const ActorProfile profile;

private:
    void updateCenter();                    // when it has turned
    void roll(s16 min, s16 max);
};
CHECK_SIZEOF(Shark, 0x5C0);
