#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A big Cheep Cheep: object 0x1D.
class BigCheepCheep : public StageEntity3DAnm {
public:
    typedef bool (BigCheepCheep::*StateFunction)();

    enum Type {                             // the lowest four bits of its settings
        TYPE_LEFTWARDS,                     // waits until the player is to its left
        TYPE_CHASING
    };

    enum { SETTING_TYPE = 0xF, SETTING_SLOW_SHIFT = 12 };

    enum ChaseStep {
        CHASE_LOOKING,                      // it only swims ahead
        CHASE_RUSHING,                      // at the player
        CHASE_TURNING_BACK                  // until it is level again
    };

    const StateFunction* updateFunction;
    u32 type;                               // Type; the others go to where the player is
    u32 slow;
    s32 row;                                // of tiles, for setRowInUse()
    u16 palette;                            // index of paletteOffsets
    u8 chaseStep;                           // ChaseStep
    u8 swingCount;                          // odd: it goes up
    u8 chaseCooldown;                       // until it looks for the player again
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BigCheepCheep() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();

    bool chaseState();
    bool swimState();
    bool stayBelowSurface();                // true when it was above
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const StateFunction swimFunction;
    static const StateFunction chaseFunction;

    static const u16 paletteOffsets[2];
    // By direction.
    static const s16 rotationsY[2];
    static const fx32 chaseRanges[2];               // how far it sees
    static const fx32 velocitiesX[2];
    static const fx32 slowVelocitiesX[2];
    // Swimming up and down: [0] is for down, [1] for up. The speed changes in steps until it is at its limit.
    static const fx32 swingSteps[2];
    static const fx32 swingLimits[2];
    static const fx32 slowSwingSteps[2];
    static const fx32 slowSwingLimits[2];
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static u16 paletteBase;                         // where the model's palette is in video memory

private:
    void swimAhead(const fx32* velocities);         // by direction
    void swing(const fx32* steps, const fx32* limits);
    s16 getTilt(const Vec3& way) const;             // rotation.x for looking there
    bool tiltToVelocity(s16 step);                  // true when it looks where it goes
    void knockOut(u8 side);                         // defeated, it goes on to this side
};
CHECK_SIZEOF(BigCheepCheep, 0x4D4);
