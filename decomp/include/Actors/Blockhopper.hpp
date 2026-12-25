#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Collider.hpp"
#include "Physics/Platform.hpp"

// Looks like a pile of blocks until a player comes near: then legs grow out of it, and it walks. Object 0x103. The model
// is what is below the blocks; its neck carries them.
class Blockhopper : public StageEntity3DAnm {
public:
    typedef bool (Blockhopper::*StateFunction)();

    enum Setting {                          // 4 bits each
        SETTING_BLOCKS = 0xF,               // how many it has, 0 as well as 1 for one
        SETTING_LOOK_SHIFT = 4,             // 0 or 1: which picture its body has
        SETTING_ITEM_SHIFT = 8              // Drop
    };

    enum Drop {                             // what comes out of it
        DROP_NOTHING,
        DROP_COIN,
        DROP_MUSHROOM_FLOWER,
        DROP_ONE_UP,
        DROP_COIN_2,
        DROP_COUNT
    };

    enum Animation {
        ANIMATION_BLOCK,
        ANIMATION_JUMP_END,
        ANIMATION_JUMP_READY,
        ANIMATION_JUMP_START,
        ANIMATION_WAIT,
        ANIMATION_WALK
    };

    enum { NODE_NECK = 5 };

    enum SideHit {                          // the blocks break
        HIT_BY_MEGA = 1,
        HIT_BY_SHELL
    };

    enum { BLOCKS_MAX = 4 };

    Model blockModel;
    AnimationCtrl bodyPattern;
    AnimationCtrl blockPattern;
    RotatingPlatform platform;              // to stand on when no block is left
    u32 unk614[2];
    Collider collider;                      // of the blocks
    ColliderInfo colliderInfo;
    FxRect hitbox;                          // of the body
    CollisionMgr::LineSensorV sideSensor;
    Vec3 neckPosition;                      // when it was drawn last
    const StateFunction* updateFunction;
    fx32 blockOffset;                       // from the neck to the lowest block
    fx32 stepFrame;                         // of the animation: that step was heard already
    u32 drop;                               // Drop
    u32 unk6E4;
    u16 touched;                            // these three: in this frame
    u16 sideHit;                            // SideHit
    u16 blockHit;                           // from above: the cooldown it causes
    u16 hitCooldown;
    u16 lookTimer;                          // until it stops to look
    u16 waitTimer;
    u16 sleepTimer;                         // until it can wake up again
    u16 animationDelay;
    u16 blockCount;
    u16 turning;                            // bool
    u16 unk6FC;
    u16 stoodOn;                            // for some frames after a player was on it
    u16 hopped;                             // bool: to the music; there is a puff when it comes down
    u16 jumpsAtOnce;                        // bool: with nobody on it
    s8 updateStep;                          // -1: the state ends

    Blockhopper() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~Blockhopper() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onFireballHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void postRender3D();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    bool hitState();
    bool hideState();                       // its legs go in
    bool turnToFrontState();
    bool turnState();
    bool walkState();
    bool lookState();
    bool landState();
    bool jumpState();
    bool wakeUpState();
    bool shiverState();                     // a player is near
    bool sleepState();

    void updatePush();                      // a player at its side
    void wakeUpWhenStoodOn();
    void landFromHop();
    bool isMusicBeat(bool hops);            // on the ground; hops: and then it jumps
    bool isStoodOn() const;
    bool isPlayerNear(fx32 x, fx32 y) const;
    bool updateTurning();
    void updateColliders();                 // to where the neck is
    void updateSleepingColliders();
    void updateStomps();                    // on the body alone
    void updateHits();                      // on the blocks

    void leaveItem();
    void breakBlocks();

    static void sideCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);

    static bool loadResources();
    static Object* construct();

    static const fx32 jumpVelocities[2];    // these two by direction
    static const fx32 walkVelocities[2];
    static const fx32 pushDistances[2];     // for the smallest players, and all others
    static const CollisionMgr::PointSensor bottomSensor;
    static const s32 drops[DROP_COUNT];     // for StageEntity::dropItem()
    static const fx32 platformHeights[BLOCKS_MAX + 1];   // above the neck, by the number of blocks
    static const fx32 sleepingPlatformHeights[BLOCKS_MAX + 1];
    static const AcConfig acConfig;
    static const RotatingPlatformInfo platformInfo;
    static const StateFunction sJump;
    static const StateFunction sWakeUp;
    static const StateFunction sShiver;
    static const StateFunction sSleep;
    static const StateFunction sHit;
    static const StateFunction sHide;
    static const StateFunction sTurnToFront;
    static const StateFunction sTurn;
    static const StateFunction sWalk;
    static const StateFunction sLook;
    static const StateFunction sLand;
    static const ActorProfile profile;

private:
    bool isOnGround() const { return (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) != 0; }
    static fx32 getHeight(u16 blocks) { return FX_Mul(FX32(blocks), FX32(16)); }
    fx32 getBottom() const { return blockOffset + (neckPosition.y - position.y); }     // of the blocks
    void setHitbox(fx32 height);
    void unlinkSolid();
    void linkPlatform();
    void setCatchDeep(bool deep);
    void burst();
    void playAnimation(u32 id, FrameCtrl::Type type) { model.init(id, type, FX32(0.5), 0); }
};
CHECK_SIZEOF(Blockhopper, 0x708);
