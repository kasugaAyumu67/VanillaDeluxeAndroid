#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Hammer Bro: object 0x45. The one on the world map's levels leaves an item and is gone from the map.
class HammerBro : public StageEntity3DAnm {
public:
    typedef bool (HammerBro::*StateFunction)();

    enum Setting {
        SETTING_MEGA_MUSHROOM = 0xF,        // it can leave one, else a 1-Up
        SETTING_STAYS_SHIFT = 8             // it doesn't jump from one level of blocks to the other
    };

    enum JumpType {
        JUMP_DOWN,                          // to the lower level, through the blocks
        JUMP_UP,
        JUMP_ON_SPOT,
        JUMP_COUNT
    };

    enum ThrowStep { THROW_PAUSE, THROW_GRAB, THROW_AIM, THROW_DONE };
    enum ArmStep { ARM_STILL, ARM_FORWARD, ARM_BACK };

    enum { HAMMER_COUNT = 3, NO_HAMMER = -1 };

    Model hammer;
    const StateFunction* updateFunction;
    Vec3 handPosition;
    Vec3 hammerPosition;
    Vec3s hammerRotation;
    s32 armSwing;                           // an angle: armAngle without its limits
    u32 unk580;
    fx32 upperY;                            // it is on the upper level above this
    fx32 lowerY;
    u32 staysOnLevel;
    s16 armAngle;
    u16 walkTimer;                          // counts up
    u16 jumpTimer;                          // until the next jump
    u16 unk596;
    u16 throwTimer;
    u16 palette;                            // always 0
    u16 unk59C[3];
    u16 hammerTimers[HAMMER_COUNT];         // of each hammer in its hand: until it is thrown; 0 without one
    u16 unk5A8[3];
    u16 turning;
    u16 armMoves;                           // from the first hammer on armAngle counts, not the animation
    u16 armStep;                            // ArmStep
    u16 leavesMegaMushroom;
    u16 throwStep;                          // ThrowStep
    u16 hammersLeft;                        // to throw before the next pause
    u16 passTimer;                          // until then it jumps or falls through the blocks
    u8 unk5BC;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~HammerBro() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void onMegaGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();
    virtual void postRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    static void modelCallback(NNSG3dRS* rs);

    void updateRotation();
    void facePlayer();
    void updateArm();
    s32 getHeldHammer() const;              // the first one, or NO_HAMMER
    s32 throwHammer();                      // which one leaves its hand now, or NO_HAMMER
    void updateHammerTimers();
    void grabHammer(u16 time);
    void leaveItem();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction mainFunction;
    static const u16 paletteOffsets[2];
    static const s16 hammerRotationsY[2];           // by direction, as the next two
    static const u16 passTimes[JUMP_COUNT];
    static const fx32 hammerOffsetsX[2];
    static const fx32 hammerOffsetsZ[2];
    static const fx32 jumpVelocities[JUMP_COUNT];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static u16 paletteBase;                         // where the model's palette is in video memory
};
CHECK_SIZEOF(HammerBro, 0x5C0);
