#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Kab-omb, a firework that walks: object 0x95. A fireball lights it: it runs around, takes off and explodes.
class KabOmb : public StageEntity {
public:
    typedef bool (KabOmb::*StateFunction)();

    enum ObjectID { KAB_OMB = 0x95 };

    enum { SETTING_CHASES = 1 };            // when it burns it runs after the closest player, not to and fro

    ModelAnm model;
    Animation facePattern;
    StateFunction updateFunction;
    StateFunction lastFunction;
    Vec3 firePosition;                      // of its fuse
    u32 ignitionEmitterID;
    u32 fireEmitterID;
    u32 smokeEmitterID;
    fx32 distanceLeft;                      // until it turns around
    u16 burnTimer;
    s16 hurtRotationY;                      // it looks this way for a moment when it hurt a player
    bool burning;
    u8 stateCounter;                        // frames, or in walkState() whether it has stood on the ground
    s8 playerID;                            // who gets the points for what the explosion hits
    s8 updateStep;
    bool isOutOfScreen;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~KabOmb() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual bool updateDefeated();
    virtual void onFireballHit();
    virtual void onStomped();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    bool explodeState();
    bool flyState();
    bool waitState();
    bool runState();
    bool ignitedState();
    bool turnState();
    bool walkState();
    void updateState();
    void switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    bool ignite();
    bool hurtPlayer(Player& player);
    inline void updateFire();
    inline void updateFall();

    static void explosionCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const fx16 runVelocitiesX[2];            // by direction
    static const fx16 walkVelocitiesX[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(KabOmb, 0x4F8);

inline bool isSet(const KabOmb::StateFunction& function) { return *(const u32*)&function != 0; }
