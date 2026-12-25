#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Hammer Bro (object 0x44), and with other weapons the Fire Bro and the Boomerang Bro. The Hammer Bro that comes from the world
// map is a class of its own (HammerBro).
class Bro : public StageEntity3DAnm {
public:
    typedef bool (Bro::*StateFunction)();

    enum Kind {
        HAMMER_BRO,
        FIRE_BRO,
        BOOMERANG_BRO,
        KIND_COUNT
    };

    enum JumpType {
        JUMP_DOWN,                          // to the lower level, through the blocks
        JUMP_UP,
        JUMP_COUNT
    };

    enum ThrowStep { THROW_PAUSE, THROW_GRAB, THROW_AIM, THROW_DONE };
    enum ArmStep { ARM_STILL, ARM_FORWARD, ARM_BACK };
    enum WalkStep { WALK_STAND, WALK_RIGHT, WALK_STAND_AGAIN, WALK_LEFT };      // of the Boomerang Bro

    enum { WEAPON_COUNT = 3, NO_WEAPON = -1 };

    Model weapon;                           // the hammer or the boomerang
    const StateFunction* updateFunction;
    Vec3 handPosition;
    Vec3 weaponPosition;
    Vec3s weaponRotation;
    s32 armSwing;                           // an angle: armAngle without its limits
    s16 armAngle;
    u16 walkTimer;                          // counts up
    u16 passTimer;                          // until then it jumps or falls through the blocks
    u16 jumpTimer;                          // until the next jump
    u16 actionTimer;                        // counts up, while a Boomerang Bro walks and a Fire Bro is ready to hop
    u16 throwTimer;
    u16 palette;                            // the same as its kind
    u16 kind;                               // Kind
    u16 walkStep;                           // WalkStep
    u16 hopping;                            // the Fire Bro
    u16 weaponTimers[WEAPON_COUNT];         // of each one in its hand: until it is thrown; 0 without one
    u16 weaponKinds[WEAPON_COUNT];
    u16 turning;
    u16 armMoves;                           // from the first weapon on armAngle counts, not the animation
    u16 armStep;                            // ArmStep
    u16 throwStep;                          // ThrowStep
    u16 hammersLeft;                        // to throw before the next pause
    u8 frame;                               // counts up
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Bro() {}
    virtual bool updateMain();
    virtual void onStomped();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();
    virtual void postRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    static void modelCallback(NNSG3dRS* rs);

    void facePlayer();                      // inline
    void walkBackAndForth();                // inline
    void walk(fx32 velocityX);              // the Boomerang Bro's steps
    void stand();
    void updateRotation();
    void updateArm();
    s32 getHeldWeapon() const;              // the first one, or NO_WEAPON
    s32 throwWeapon();                      // which one leaves its hand now, or NO_WEAPON
    void updateWeaponTimers();
    void grabWeapon(u16 time);

    bool updateState();
    bool switchState(const StateFunction& function);
    bool boomerangState();
    bool fireState();
    bool hammerState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction hammerFunction;
    static const StateFunction boomerangFunction;
    static const StateFunction fireFunction;
    static const s16 boomerangRotationsZ[2];        // by direction, as the next one
    static const s16 hammerRotationsY[2];
    static const u16 passTimes[JUMP_COUNT];
    static const u16 paletteOffsets[KIND_COUNT];
    static const fx32 hammerOffsetsX[2];            // by direction, as the next one
    static const fx32 hammerOffsetsZ[2];
    static const fx32 jumpVelocities[JUMP_COUNT];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static u16 paletteBase;                         // where the model's palette is in video memory
};
CHECK_SIZEOF(Bro, 0x5AC);

// Object 0x58.
class FireBro : public Bro {
public:
    virtual ~FireBro() {}

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(FireBro, 0x5AC);

// Object 0x59.
class BoomerangBro : public Bro {
public:
    virtual ~BoomerangBro() {}

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BoomerangBro, 0x5AC);
