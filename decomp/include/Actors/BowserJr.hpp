#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/OAM.hpp"

// Bowser Jr., object 0x71: the boss of the towers, who also helps his father in the first castle. He throws Koopa shells,
// or he only runs and jumps, and when it gets dangerous he goes into his own shell.
class BowserJr : public StageEntity3DAnm {
public:
    typedef bool (BowserJr::*StateFunction)();

    enum { BOWSER_JR = 0x71 };              // the object

    enum Setting {                          // four bits each, from here on
        SETTING_NO_ZOOM_SHIFT = 0,          // the camera doesn't care where he is
        SETTING_TYPE_SHIFT = 4,             // Type
        SETTING_SPEED_SHIFT = 8,            // of a runner: speedLevel
        SETTING_WITH_BOWSER_SHIFT = 24,     // no scene before and after the fight
        SETTING_WAITS_SHIFT = 28            // the fight starts with its event, not with the player
    };

    enum Type {
        TYPE_THROWER,                       // throws shells, and slides in his own when he has run fast enough
        TYPE_RUNNER_JUMPS,                  // only runs, and jumps when he is nearly beaten
        TYPE_RUNNER,
        TYPE_THROWER_JUMPS,
        TYPE_COUNT
    };

    enum Action {                           // what he does next
        ACTION_RUN = 1,
        ACTION_THROW,
        ACTION_JUMP
    };

    enum Animation {
        ANIMATION_STAND,
        ANIMATION_THROW_RIGHT,
        ANIMATION_TAKE_SHELL_RIGHT,
        ANIMATION_HOLD_RIGHT,
        ANIMATION_THROW_LEFT,
        ANIMATION_TAKE_SHELL_LEFT,
        ANIMATION_HOLD_LEFT,
        ANIMATION_RUN,
        ANIMATION_DAMAGE,
        ANIMATION_DOWN,
        ANIMATION_KNOCKED_OVER,
        ANIMATION_FUME,
        ANIMATION_LOSE_1,
        ANIMATION_LOSE_2,
        ANIMATION_READY,
        ANIMATION_CROUCH,
        ANIMATION_JUMP,
        ANIMATION_FALL,
        ANIMATION_LAND,
        ANIMATION_GUARD                     // into his shell; backwards: out of it
    };

    enum Node {                             // of the model
        NODE_LEFT_HAND = 3,
        NODE_RIGHT_HAND = 6,
        NODE_HEAD = 7
    };

    enum Damage {
        DAMAGE_FIREBALL = 0x10,
        DAMAGE_STOMP = 0x30,
        DAMAGE_GROUND_POUND = 0x48,
        DAMAGE_MAX = 0x90,                  // that is his end
        DAMAGE_PHASE = 0x30                 // he gets faster each time he has taken that much
    };

    enum { PHASE_COUNT = 3 };

    enum MegaHit {                          // what a mega player did to him
        MEGA_NONE,
        MEGA_STOMPED,
        MEGA_BUMPED
    };

    enum ThrownShell {
        SHELL_NOT_THROWN,
        SHELL_THROWN,
        SHELL_JUST_THROWN                   // it is drawn in his hand once more
    };

    OAM::Anim shellAnimation;               // the shell in his hand
    FxRect hitbox;
    ::Animation bibAnimation;               // where his bib is: a BIB_ frame
    const StateFunction* updateFunction;
    u32 unk508;
    u32 unk50C;
    u32 shellGUID;                          // the one he threw last
    u32 liftGUID;                           // these two: what he fights on, 0 for neither
    u32 dishGUID;
    Vec3 handPosition;                      // when he was drawn last
    Vec3 headPosition;
    fx32 animationSpeed;                    // where it changes slowly
    fx32 playerVelocityH;                   // from before he was stomped
    fx32 lastStepFrame;                     // the last one with a footstep
    fx32 normalBib;                         // the frame of bibAnimation while he isn't in his shell
    fx32 shellFrame;                        // how far he is in it: the next frame of ANIMATION_GUARD
    s32 lastHideFrame;
    u32 guardEmitterIDs[2];
    u32 dizzyEmitterID;
    u32 waitsForEvent;                      // bool, as the next three that are u32
    u32 fallAngle;                          // up to one full turn
    u32 unk568;                             // bits; only cleared
    u32 noZoom;
    s32 type;                               // Type
    u32 withBowser;
    u16 noTurnTimer;                        // he doesn't turn to the player until then
    u16 unk57A;
    u16 decisions;                          // how often chooseAction() was called; nothing reads it
    u16 unk57E;                             // counts down; nothing sets it
    u16 thrownShellTimer;                   // until the shell he threw can hit others, and he can throw the next one
    u16 turning;                            // bool
    u16 holdsShell;                         // bool
    u16 holdTimer;
    u16 damage;
    u16 downTimer;
    u16 unk58C;                             // by type; nothing reads it
    u16 guardTimer;                         // he stays in his shell until then
    u16 waitTimer;
    u16 timer;                              // of the state
    u16 damageTimer;
    u16 squashTimer;                        // the player stands on him until then
    u16 runTimer;
    u16 blinkOff;                           // bool: his own colors in this part of the blinking
    u16 blinkPause;
    u16 blinkTimer;
    u16 shakeCount;
    u16 actionIndex;                        // in the list for his type and phase
    u16 lastAction;                         // Action; nothing reads it
    u16 phase;                              // when he decided last
    u16 skidsToTurn;                        // bool: with dust
    u16 onDish;                             // bool
    u16 introStep;
    u16 turnsHead;                          // bool
    u16 bumpCooldown;
    s16 headAngle;
    u8 speedLevel;                          // from which phase on a runner is fast
    bool beaten;
    bool hopsFirst;                         // a runner, before he runs; the others always do
    u8 megaHit;                             // MegaHit
    u8 unk5B8;
    u8 groundPounds;
    u8 stomps;
    bool falling;                           // the animation of a jump
    u8 bounces;
    u8 step;                                // within the state
    u8 thrownShell;                         // ThrownShell
    u8 stompingPlayerID;
    bool laughed;
    s8 updateStep;                          // -1: the state ends

    BowserJr() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BowserJr() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void onMegaWalkShockwave();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void postRender3D();

    static Actor* spawn(const Vec3& position);      // with Bowser; nothing calls it
    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    bool updateState();
    bool switchState(const StateFunction& function);
    bool bridgeGoneState();                 // with Bowser: when the event comes he drops, a little late
    bool endState();                        // back to the world map
    bool fleeState();                       // after the fight, with one long jump
    bool fleeCrouchState();
    bool fleeTurnState();
    bool loseGetUpState();
    bool loseLieState();                    // while the player poses
    bool loseState();
    bool fumeState();                       // unused
    bool damagedState();
    bool downState();                       // on his back
    bool knockedOverState();
    bool unguardState();                    // out of his shell
    bool guardState();                      // into it
    bool throwState();
    bool holdShellState();
    bool takeShellState();
    bool landState();
    bool jumpState();
    bool crouchState();
    bool skidState();
    bool runState();
    bool walkState();                       // unused
    bool hopState();                        // before he runs
    bool standState();
    bool introState();

    void throwShell();
    bool chooseAction();                    // true when he does something else now
    s32 getNextAction();                    // Action
    void turnHeadToPlayer();
    void updateFootsteps();
    bool isAtWallOrEdge(const CollisionMgr::PointSensor* sensor) const;
    bool slowDownAnimation(fx32 step);
    bool speedUpAnimation(fx32 step, fx32 limit);
    void keepInArena();
    void keepOnLift();
    bool updateTurn(bool fast);             // true when it is over
    bool hit();                             // these two: true when he is beaten
    bool takeHit(bool byFireball);
    void touchRunner(ActiveCollider& self, Player& player);
    void touchThrower(ActiveCollider& self, Player& player);
    void spawnHitParticles();
    void hurtPlayer(Player& player);        // one in the blue shell only bounces off
    void updateBlink();
    s32 getPhase() const;

    static bool loadResources();
    static Object* construct();

    static const StateFunction endFunction;
    static const StateFunction introFunction;
    static const StateFunction bridgeGoneFunction;
    static const StateFunction fleeFunction;
    static const StateFunction fleeCrouchFunction;
    static const StateFunction fleeTurnFunction;
    static const StateFunction skidFunction;
    static const StateFunction holdShellFunction;
    static const StateFunction guardFunction;
    static const StateFunction landFunction;
    static const StateFunction crouchFunction;
    static const StateFunction runFunction;
    static const StateFunction walkFunction;
    static const StateFunction hopFunction;
    static const StateFunction knockedOverFunction;
    static const StateFunction downFunction;
    static const StateFunction standFunction;
    static const StateFunction fumeFunction;
    static const StateFunction loseFunction;
    static const StateFunction damagedFunction;
    static const StateFunction loseGetUpFunction;
    static const StateFunction unguardFunction;
    static const StateFunction loseLieFunction;
    static const StateFunction throwFunction;
    static const StateFunction takeShellFunction;
    static const StateFunction jumpFunction;

    // What he does, one after the other and over again: by type and phase.
    static const u16 runnerActions3[1];
    static const u16 runnerActions1[1];
    static const u16 runnerJumpsActions2[1];
    static const u16 runnerJumpsActions1[1];
    static const u16 runnerActions2[1];
    static const u16 throwerActions1[2];
    static const u16 throwerActions2[2];
    static const u16 throwerJumpsActions2[2];
    static const u16 throwerJumpsActions1[2];
    static const u16 runnerJumpsActions3[2];
    static const u16 throwerJumpsActions3[3];
    static const u16 throwerActionCounts[PHASE_COUNT];
    static const u16 runnerActionCounts[PHASE_COUNT];
    static const u16 throwerJumpsActionCounts[PHASE_COUNT];
    static const u16 throwerActions3[3];
    static const u16 runnerJumpsActionCounts[PHASE_COUNT];

    static const s16 shakeSteps[2];
    static const s16 fastTurnSteps[2];              // by direction
    static const u16 guardTimes[PHASE_COUNT];
    // By direction.
    static const fx32 walkVelocities[2];
    static const fx32 runnerSlowVelocities[2];
    static const fx32 runnerFastestVelocities[2];
    static const fx32 throwerVelocities2[2];
    static const fx32 throwerJumpVelocitiesX[2];
    static const fx32 runnerJumpVelocitiesX[2];
    static const fx32 throwerVelocities3[2];
    static const fx32 throwerVelocities1[2];
    static const fx32 runnerFastVelocities[2];
    static const fx32 bumpVelocities[2];            // of the player
    static const fx32 megaBumpOffsetsX[2];          // where the particles are
    static const fx32 bumpOffsetsX[2];
    static const fx32 jumpDistances[2];             // there has to be that much room for a jump
    // By type.
    static const u16 unk58CByType[TYPE_COUNT];
    static const u16 guardsAgainstJumps[TYPE_COUNT];
    static const fx32 normalBibs[TYPE_COUNT];
    static const fx32 jumpVelocitiesY[TYPE_COUNT];
    static const fx32 unguardSpeeds[TYPE_COUNT];
    // By phase.
    static const fx32 throwerAccels[PHASE_COUNT];
    static const fx32 runnerAccels[PHASE_COUNT];
    static const fx32 throwerSkidAccels[PHASE_COUNT];
    static const fx32 runnerSkidAccels[PHASE_COUNT];
    static const fx32 guardSpeeds[PHASE_COUNT];
    static const fx32 guardAccels[PHASE_COUNT];
    static const s32 stompPoints[PHASE_COUNT];
    static const fx32 hopSpeeds[PHASE_COUNT];
    static const fx32 throwSpeeds[PHASE_COUNT];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    bool isThrower() const { return type == TYPE_THROWER || type == TYPE_THROWER_JUMPS; }
    bool isRunner() const { return type == TYPE_RUNNER_JUMPS || type == TYPE_RUNNER; }
    bool isBeaten() const { return damage >= DAMAGE_MAX; }

    void play(u32 id, FrameCtrl::Type frameType, fx32 speed) { model.init(id, frameType, speed, 0); }
    fx32 getNextFrame() const { return (model.frameController.currentFrame + FX32(1)) & -FX32(1); }
    void setBib(fx32 frame) { bibAnimation.setFrame(frame); }
    void addPoints(u32 points) const { getScorePointsRegular(points, 0, FX32(24), linkedPlayerID); }

    void setStandingBox(fx32 size);         // of hitbox only
    void setShellBox();
    void applyHitbox() { activeCollider.config.rect = hitbox; }
    void enableEntityHits() { activeCollider.config.detectAttacks |= AC_BIT(ATTACK_ENTITY); }

    void move()
    {
        updateVerticalVelocity();
        applyMovement();
    }

    void stepBack()                         // from an edge
    {
        position.x = lastPosition.x;
        collisionMgr.updateGroundCollision();
    }

    void turnBack()
    {
        if (!turning) {
            direction ^= 1;
            turning = true;
        }
    }

    void facePlayer()
    {
        u8 lastDirection = direction;
        direction = getHorizontalDirectionToPlayer(position);
        if (lastDirection != direction)
            turning = true;
    }

    // Each in the unit that uses it.
    void hide();
    void makePlayerLook() const;
    bool isOutOfPicture() const;
    void dropShell();
    fx32 getRunVelocity() const;
    s32 takeAction(s32 currentPhase, const u16* actions1, const u16* actions2, const u16* actions3, const u16* counts);
    bool isDown() const;
};
CHECK_SIZEOF(BowserJr, 0x5C4);

inline void BowserJr::setStandingBox(fx32 size)
{
    hitbox.x = FX_Mul(FX_Mul(rotation.y, FX32(0.5)), size);
    hitbox.y = FX_Mul(scale.y, FX32(13));
    hitbox.halfWidth = FX_Mul(scale.x, FX32(11.375));
    hitbox.halfHeight = FX_Mul(scale.y, FX32(13));
}

inline void BowserJr::setShellBox()
{
    hitbox.x = 0;
    hitbox.y = FX_Mul(scale.y, FX32(7.3125));
    hitbox.halfWidth = FX_Mul(scale.y, FX32(11.375));
    hitbox.halfHeight = FX_Mul(scale.y, FX32(7.3125));
}

// Where the bib is: the frames of bibAnimation.
#define BIB_DOWN 0
#define BIB_OVER_MOUTH FX32(1)
#define BIB_HIDDEN FX32(2)                  // with his head

enum BowserJrSound {
    SFX_JR_DAMAGE_VOICE = 0x34,
    SFX_JR_CRY = 0x35,
    SFX_JR_GETS_UP = 0x36,
    SFX_JR_LAND = 0x37,
    SFX_JR_STRUGGLE = 0x38,
    SFX_JR_GUARD_ON = 0x39,
    SFX_JR_GUARDING = 0x3A,
    SFX_JR_GUARD_OFF = 0x3B,
    SFX_JR_DAMAGE = 0x3C,
    SFX_JR_SHIVER = 0x3D,
    SFX_JR_TAKE_AIM = 0x190,
    SFX_JR_THROW = 0x191,
    SFX_JR_LAUGH = 0x193,
    SFX_JR_FOOTSTEP = 0x194,
    SFX_JR_JUMP = 0x195,
    SFX_JR_FIREBALL_DAMAGE = 0x1AE,
    SFX_JR_MEGA_STOMPED = 0x1AF
};
