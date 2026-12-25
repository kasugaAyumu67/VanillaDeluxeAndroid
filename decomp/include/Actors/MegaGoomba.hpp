#pragma once

#include "Actors/BossFlash.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Platform.hpp"

// A boss, object 0xEF: a Goomba walks in and grows. Then it walks from wall to wall, faster the more it is hurt. Ground
// pounds on its head hurt it most.
class MegaGoomba : public StageEntity3DAnm {
public:
    typedef bool (MegaGoomba::*StateFunction)(void* arg);

    enum Animation {
        ANIMATION_WALK,
        ANIMATION_DAMAGE,                       // stomped flat
        ANIMATION_DAMAGE_END,
        ANIMATION_WAIT,
        ANIMATION_SCALE_UP,
        ANIMATION_DEAD,
        ANIMATION_DEAD_2,
        ANIMATION_DAMAGE_2                      // knocked back
    };

    enum Face {
        FACE_BLINK,
        FACE_DAMAGE,
        FACE_DAMAGE_2,
        FACE_DEAD,
        FACE_DAMAGE_END,
        FACE_DEAD_2
    };

    enum Node {                                 // of the model
        NODE_LEFT_LEG = 2,
        NODE_RIGHT_LEG = 3,
        NODE_HEAD = 5,
        NODE_HEAD_END = 6
    };

    enum Damage {
        DAMAGE_FIREBALL = 10,
        DAMAGE_MINI_GROUND_POUND = 30,
        DAMAGE_GROUND_POUND = 90,               // also a blue shell's
        DAMAGE_STAGE = 90,                      // it gets faster each time it has taken that much
        DAMAGE_MAX = 270                        // that is its end
    };

    enum { STAGE_COUNT = 3 };

    enum Flag {                                 // nothing reads them
        FLAG_IN_SCENE = 1,
        FLAG_4 = 4,
        FLAG_DEFEATED = 8,
        FLAG_AWAKE = 0x80000000
    };

    enum EndStep {
        END_STARTS,
        END_FLASHES_SOON,
        END_FLASHES,
        END_TURNS_WHITE,
        END_WAITS,
        END_DONE
    };

    AnimationCtrl faceAnimation;
    ActiveCollider headCollider;
    FxRect hitbox;
    StateFunction updateFunction;
    StateFunction nextFunction;                 // after it was knocked back
    SegmentPlatform topPlatform;                // of its head
    SegmentPlatform leftPlatform;
    SegmentPlatform rightPlatform;
    Vec3 headPosition;                          // of nodes, when it was drawn last
    Vec3 headEndPosition;
    Vec3 leftLegPosition;
    Vec3 rightLegPosition;
    fx32 growPositionX;                         // where it stops and grows
    fx32 squashScale;                           // instead of scale.y while it is squashed
    fx32 squashStep;
    fx32 growOffsetY;                           // of the model
    fx32 playerY;                               // when the player landed on it
    fx32 playerVelocityY;                       // of the local player, in the frame before
    u32 flags;                                  // Flag
    u32 unk764;
    s32 spunAngle;                              // altogether
    u32 burnEmitterIDs[2];
    u16 blinking;
    u16 blinkTimer;                             // until it may blink
    u16 unk778;                                 // counts down
    u16 squashTimer;
    u16 walkTimer;                              // until it may turn around
    u16 hitCooldown;
    u16 stepTimer;                              // for one sound a step
    u16 damageStage;                            // 0 to 2
    u16 turnTimer;
    u16 damageTaken;
    u16 squashRises;
    u16 squashCount;                            // frames in one direction
    u16 turnsSlowly;                            // not at a wall
    u16 turnStands;                             // the step before the turn is done
    s16 spinSpeed;
    s16 spinBraking;
    u16 spinDirection;
    u16 unk796;
    u16 squashedByMega;                         // it was a mega player
    u16 bumpCooldown;                           // of the player
    u16 collidersLinked;
    u16 flickerDark;
    u16 flickerDelay;
    u16 flickerTimer;                           // white and back after a hit
    u16 playerIsFree;                           // not held on its head while it falls
    u16 growTimer;
    u16 arrived;
    u16 playerIsMega;
    u16 smokeTimer;                             // for one puff a step
    u16 zooms;                                  // the camera shows it and the player
    bool playerInView;
    u8 thrownPlayerID;
    u8 attackerID;                              // the player on its head
    bool playerLooksAtIt;
    s8 updateStep;
    u32 fogTable[BossFlash::TABLE_WORDS];
    u8 flashStep;                               // BossFlash::Step
    u8 endTimer;
    u8 flashTimer;
    u8 burning;
    u8 flashCount;
    u8 fogDensity;
    u8 endStep;                                 // EndStep

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~MegaGoomba() {}
    virtual bool updateMain();
    virtual void updateFireballWiggle();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();                   // every hit that pushes it
    virtual void onMegaKicked();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void postRender3D();

    bool spawnKeyState(void* arg);
    bool defeatedState(void* arg);              // it flashes and shrinks
    bool fallState(void* arg);                  // on its back, after the last ground pound
    bool lastSquashState(void* arg);
    bool lastHitState(void* arg);               // the end by anything else
    bool spinState(void* arg);                  // hit by an invincible player
    bool throwOffState(void* arg);              // it stretches again and the player flies off
    bool squashState(void* arg);
    bool knockedBackState(void* arg);
    bool turnState(void* arg);
    bool walkState(void* arg);
    bool growState(void* arg);
    bool walkInState(void* arg);
    bool waitActivationState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    void updateBlinking();
    bool isPlayerInView();
    void updateSteps();                         // their sound, the shaking and the smoke
    void updateSmallSteps();
    void updateSquash();
    void updateEndFlash();
    void startFlicker();
    void updateFlicker();

    void updateActiveCollider();
    void unlinkColliders();
    void linkColliders();
    void updateHeadCollision();
    bool damage(bool playerFree);               // true when it was its end
    void giveHeadKnockback(Player* player, bool small);
    void initRightPlatform();
    void initLeftPlatform();
    void initTopPlatform();

    static bool loadResources();
    static Object* construct();

    static const s16 slowTurnSpeeds[2];         // all of two: by direction
    static const s16 turnSpeeds[2];
    static const fx32 walkVelocities[2];        // these three: by damageStage
    static const fx32 walkVelocitiesFast[2];
    static const fx32 walkVelocitiesMiddle[2];
    static const fx32 bumpOffsetsX[2];
    static const fx32 hitOffsetsX[2];
    static const fx32 knockVelocities[2];
    static const fx32 bumpVelocities[2];        // of the player
    static const s32 hitPoints[STAGE_COUNT];    // by damageStage
    static const CollisionMgr::LineSensorV sideSensor;
    static const CollisionMgr::LineSensorH bottomSensor;
    static const AcConfig acConfig;
    static const AcConfig headAcConfig;
    static const ActorProfile profile;

private:
    u32 getNextFrame() const { return (model.frameController.currentFrame + FX32(1)) >> 12; }
    inline void stop();
    inline void playAnimation(u32 animation, u32 face);
    inline void createSquashParticles();
};
CHECK_SIZEOF(MegaGoomba, 0x7E0);

inline bool isSet(const MegaGoomba::StateFunction& function) { return *(const u32*)&function != 0; }

inline void MegaGoomba::stop()
{
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
}
