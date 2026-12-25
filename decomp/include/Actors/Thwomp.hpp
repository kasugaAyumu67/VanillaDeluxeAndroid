#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Thwomp, object 0x25: drops on players that come near and rises again.
class Thwomp : public StageEntity3D {
public:
    typedef bool (Thwomp::*StateFunction)();

    enum ObjectID {
        THWOMP = 0x25,
        GIANT_THWOMP = 0x26
    };

    enum { SFX_LAND = 0x8A };

    AnimationCtrl faceAnimation;
    const StateFunction* updateFunction;
    CollisionMgr::LineSensorH giantBottomSensor;        // breaks blocks until it has fallen on some
    u32 unused4E0;
    u32 isGiant;
    u32 unusedFlag;                         // from the settings; what it changes makes no difference
    u16 shakeTimer;
    u16 shakePhase;                         // in shakeOffsets
    s8 updateStep;                          // -1: the state ends
    u8 waitTimer;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~Thwomp() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void onBlockHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onBlueShellHit();
#ifdef NSMB_PC
    virtual void preRender3D();
#endif

    void spawnLandingParticles() const;

    void updateState();
    bool switchState(const StateFunction& function);
    bool idleState();
    bool alertState();                      // its face changes
    bool attackState();                     // it shakes, about to fall
    bool fallState();
    bool landState();
    bool riseState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction sFall;
    static const StateFunction sAttack;
    static const StateFunction sIdle;
    static const StateFunction sAlert;
    static const StateFunction sRise;
    static const StateFunction sLand;
    static const fx32 attackRanges[2];      // to the sides, by isGiant
    static const fx32 shakeOffsets[2];
    static const CollisionMgr::LineSensorH bottomSensor;
    static const CollisionMgr::LineSensorH topSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Thwomp, 0x4F4);

class GiantThwomp : public Thwomp {
public:
    virtual ~GiantThwomp() {}

    static Object* construct();

    static const CollisionMgr::LineSensorH topSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(GiantThwomp, 0x4F4);
