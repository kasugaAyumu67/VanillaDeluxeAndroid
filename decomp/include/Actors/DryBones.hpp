#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Dry Bones, object 0x37: falls apart when it is stomped, loses its head and puts itself together again.
class DryBones : public StageEntity3DAnm {
public:
    typedef bool (DryBones::*StateFunction)();

    enum ObjectID {
        DRY_BONES = 0x37,
        BIG_DRY_BONES = 0x38
    };

    enum { NODE_NECK = 3 };

    enum AnimationID {
        ANIMATION_TOPPLE,
        ANIMATION_REVIVE,
        ANIMATION_WALK
    };

    enum {
        SFX_TOPPLE = 0x88,
        SFX_REVIVE = 0x8E
    };

    ModelAnm headModel;
    CollisionMgr headCollisionMgr;          // of the head that came off, as the next ones
    PlatformMgr headPlatformMgr;
    Vec3 headPosition;
    Vec3 headVelocity;
    Vec3 neckNodePosition;                  // where the head belongs
    Vec3 detachedHeadExternalForce;
    Vec3s detachedHeadRotation;
    const StateFunction* updateFunction;
    const StateFunction* prevUpdateFunction;    // before it was hit: where it goes on afterwards
    fx32 detachedHeadOffsetY;               // from its lower end to the point it turns around
    fx32 conveyorSpeed;
    s16 headRotationZ;                      // while it is on the neck
    u16 longerDeath;                        // bool
    u16 reviveTimer;
    fx16 detachedHeadRotVelX;
    u16 onConveyor;                         // bool, as the next ones
    u16 onGround;
    u16 reviving;
    u16 big;
    u16 stunnedStep;                        // in stunnedHeadRotationTargetsZ
    bool toppled;
    u8 unk6BF;
    bool detachedHeadStopped;               // the head's animation
    bool renderDetachedHead;
    u8 detachedHeadBounces;
    bool headAttached;                      // it is back at the neck
    u8 reviveStep;
    bool stunned;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual bool onPrepareResources();
    virtual ~DryBones() {}
    virtual bool updateMain();
    virtual void onStarmanHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void postRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    static void modelCallback(NNSG3dRS* rs);        // turns a big one's head

    bool updateVisibility();                // true when its head isn't seen either
    void updateDetachedHead();
    void updateDetachedHeadPhysics();
    u32 updateSensors();                    // CollisionResponse

    void updateState();
    bool switchState(const StateFunction& function);
    bool walkState();
    bool turnState();
    bool stunnedState();                    // a big one that was stomped only shakes its head
    bool toppleState();
    bool deadState();
    bool reviveState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction sDead;
    static const StateFunction sRevive;
    static const StateFunction sStunned;
    static const StateFunction sTopple;
    static const StateFunction sTurn;
    static const StateFunction sWalk;
    // By direction.
    static const s16 rotationSpeeds[2];
    static const s16 rotationsY[2];
    static const fx32 headOffsetsX[2];
    static const fx32 velocitiesX[2];
    static const fx32 headVelocitiesX[2];
    static const s16 headRotationsX[2];     // to and fro
    // Of the swings of its head, each smaller than the one before.
    static const s16 stunnedHeadRotationTargetsZ[12];
    static const s16 stunnedHeadRotationSpeedsZ[18];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor headBottomSensor;
    static const CollisionMgr::PointSensor headTopSensor;
    static const CollisionMgr::PointSensor headSideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    bool isStanding() const { return isInState(sWalk) || isInState(sStunned) || isInState(sTurn); }
};
CHECK_SIZEOF(DryBones, 0x6C8);

class BigDryBones : public DryBones {
public:
    virtual ~BigDryBones() {}

    static Object* construct();

    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(BigDryBones, 0x6C8);
