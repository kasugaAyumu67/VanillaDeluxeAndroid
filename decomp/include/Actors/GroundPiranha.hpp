#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/ActiveCollider.hpp"

// A Piranha Plant that stands on the ground and bites: objects 0x63 and, larger, 0x64.
class GroundPiranha : public StageEntity {
public:
    typedef bool (GroundPiranha::*StateFunction)(void* arg);

    enum ObjectID {                         // of FirePiranha too
        GROUND_PIRANHA = 0x63,
        BIG_GROUND_PIRANHA = 0x64,
        FIRE_PIRANHA = 0x65,
        BIG_FIRE_PIRANHA = 0x66
    };

    enum AnimationID {
        ANIMATION_BITES,
        ANIMATION_DEFEATED,
        ANIMATION_SPITS,
        ANIMATION_RESTS
    };

    enum { BIG_HEALTH = 3 };                // fireballs
    enum { BIG_COINS = 8 };                 // for the last fireball; a small one has one coin

    ModelAnm model;
    Model bubbleModel;                      // not used
    StateFunction updateFunction;
    ActiveCollider stemCollider;            // activeCollider is the head's
    Vec3 headPosition;
    u32 unk5F4;
    u16 fireballHits;
    u8 coins;                               // left to drop
    bool dropsCoins;
    bool modelHidden;                       // out of the screen
    s8 updateStep;                          // -1: the state ends

    GroundPiranha() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~GroundPiranha() {}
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
    bool defeatedState(void* arg);
    bool biteState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void dropCoin(const StageEntity& piranha);       // FirePiranha's too
    static bool loadResources();
    static Object* constructBig();
    static Object* construct();

    static const CollisionMgr::PointSensor bottomSensor;
    static const VecFx32 headOffset;                        // from the end of the neck
    static const AcConfig acConfig;
    static const ActorProfile bigProfile;
    static const ActorProfile profile;
};
CHECK_SIZEOF(GroundPiranha, 0x600);

inline bool isSet(const GroundPiranha::StateFunction& function) { return *(const u32*)&function != 0; }
