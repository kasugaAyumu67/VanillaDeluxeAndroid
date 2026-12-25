#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Sledge Bro (object 0x46): throws a hammer now and then, or jumps and pounds the ground, which paralyzes who stands on it.
class SledgeBro : public StageEntity3DAnm {
public:
    typedef bool (SledgeBro::*StateFunction)();

    enum Animation {
        ANIMATION_WALK,
        ANIMATION_UNK1,
        ANIMATION_CROUCH,
        ANIMATION_LAND,
        ANIMATION_THROW_LEFT,
        ANIMATION_THROW_RIGHT
    };

    enum JumpKind { NO_JUMP, JUMP_THROWS, JUMP_POUNDS };
    enum ThrowStep { THROW_NOTHING, THROW_BEGIN, THROW_READY, THROW_SWING, THROW_RELEASE, THROW_END };
    enum WalkStep { WALK_LEFT, WALK_STAND, WALK_RIGHT, WALK_STAND_AGAIN };

    enum { NO_PLAYER = -1 };

    ActiveCollider bodyCollider;            // activeCollider goes with its head
    FxRect headHitbox;
    Model hammer;
    const StateFunction* updateFunction;
    CollisionMgr::LineSensorH bottomSensor;
    Vec3 handPosition;
    Vec3 hammerPosition;
    Vec3 headPosition;
    Vec3 hammerScale;
    Vec3s hammerRotation;
    Vec3s unk66C;
    fx32 hammerSize;                        // it grows in its hand
    u8 unk67C[6];
    u16 hammerTimer;                        // it is there until then; from THROW_RELEASE on it counts down to the throw
    u16 walkStep;                           // WalkStep
    u16 walkTimer;
    u16 unk688;
    u16 throwing;
    u16 turning;
    u16 shockTimer;                         // after a pound: until the players can move again
    u16 throwStep;                          // ThrowStep
    u16 jumpKind;                           // JumpKind
    u16 jumpDue;                            // it jumps as soon as it can
    s8 paralyzedPlayers[Game::PLAYER_MAX];  // or NO_PLAYER
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~SledgeBro() {}
    virtual bool updateMain();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onMegaHit();
    virtual void onSpinDrillHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void postRender3D();

    void updateHeadHitbox();                // inline
    void walkAnimation();                   // inline; back to it from another one
    void setHammerSize(fx32 size);          // inline
    void updateThrow();                     // with the start of a throw when it is time
    void updateThrowStep();
    void releasePlayers();
    void paralyzePlayer(s32 playerID);      // if it stands on the ground
    void updateRotation();
    void throwHammer();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool landState();                       // after a pound
    bool jumpState();
    bool crouchState();                     // before a jump that pounds
    bool throwState();                      // before a jump that throws
    bool walkState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction walkFunction;
    static const StateFunction throwFunction;
    static const StateFunction landFunction;
    static const StateFunction jumpFunction;
    static const StateFunction crouchFunction;
    static const AcConfig acConfig;
    static const AcConfig bodyAcConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SledgeBro, 0x69C);
