#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Snow Spike: object 0x9B. Spits out a snowball, catches it over its head and throws it.
class SnowSpike : public StageEntity {
public:
    typedef bool (SnowSpike::*StateFunction)();

    enum AnimationID {
        ANIMATION_STANDS,
        ANIMATION_SPITS,
        ANIMATION_HOLDS,
        ANIMATION_THROWS
    };

    ModelAnm model;
    Model snowballModel;
    StateFunction updateFunction;
    StateFunction lastFunction;             // not used
    Vec3 mouthPosition;                     // when it was drawn last; the hands' too
    Vec3 handsPosition;
    Vec3 snowballPosition;
    Vec3 unk56C;
    Vec3 snowballScale;
    Vec2 snowballVelocity;
    s16 hitRotationY;                       // towards the player that it hit
    bool modelHidden;                       // out of the screen
    bool snowballVisible;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SnowSpike() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void updateAnimation();
    virtual void onStomped();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void destroyInactive();                 // with its snowball
    bool playerCollided(Player& player);    // true when it hurt the player

    bool throwSnowballState();
    bool grabSnowballState();
    bool createSnowballState();
    bool turnState();
    bool idleState();
    bool updateState();
    bool switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static bool loadResources();
    static Object* construct();

    // By direction.
    static const s16 rotationsY[2];
    static const u32 handNodes[2];
    static const fx32 spitVelocitiesX[2];
    static const fx32 throwVelocitiesX[2];
    static const VecFx32 snowballOffset;            // from the hand
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void fall();
};
CHECK_SIZEOF(SnowSpike, 0x5A0);

inline bool isSet(const SnowSpike::StateFunction& function) { return *(const u32*)&function != 0; }
