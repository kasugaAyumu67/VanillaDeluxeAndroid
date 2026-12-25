#pragma once

#include "Actors/GroundPiranha.hpp"

// A Piranha Plant that stands on the ground and spits fire: objects 0x65 and, larger, 0x66. Much is like GroundPiranha.
class FirePiranha : public StageEntity {
public:
    typedef bool (FirePiranha::*StateFunction)(void* arg);

    ModelAnm model;
    StateFunction updateFunction;
    ActiveCollider stemCollider;            // activeCollider is the head's
    AcConfig config;                        // a copy of acConfig
    Vec3 mouthPosition;
    Vec3 headPosition;
    u8 unk590;
    u8 coins;                               // left to drop
    bool dropsCoins;
    bool modelHidden;                       // out of the screen
    u8 fireballHits;
    s8 updateStep;                          // -1: the state ends

    FirePiranha() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~FirePiranha() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onSpinDrillHit();
    virtual void onBlueShellHit();

    void updateHeadPosition();
    void updateMouthPosition();
    bool defeatedState(void* arg);
    bool restState(void* arg);
    bool spitState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* constructBig();
    static Object* construct();

    static const s16 rotationYSteps[2];                     // by direction
    static const s16 rotationsY[2];
    static const VecFx32 mouthOffset;                       // both from the end of the neck
    static const VecFx32 headOffset;
    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static const ActorProfile bigProfile;

private:
    void turnToPlayer();
};
CHECK_SIZEOF(FirePiranha, 0x598);

inline bool isSet(const FirePiranha::StateFunction& function) { return *(const u32*)&function != 0; }
