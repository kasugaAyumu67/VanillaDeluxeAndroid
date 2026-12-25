#pragma once

#include "Actors/ScuttlebugThread.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A spider that comes down on a thread when a player is near: object 0x75. It goes up and down there, or lets go of the
// thread and runs after the player.
class Scuttlebug : public StageEntity3DAnm {
public:
    typedef bool (Scuttlebug::*StateFunction)();

    enum Setting {
        SETTING_WALKS = 0xF,                // not 0: it lets go of the thread
        SETTING_LENGTH_SHIFT = 4,           // of the thread, in tiles, 5 more
        SETTING_RANGE_SHIFT = 28            // index of ranges; of one that walks, 0: it stays in hiding at first
    };

    enum AnimationID { ANIMATION_WALK, ANIMATION_HANG };
    enum { NODE_HEAD = 1 };

    enum ThreadState {
        THREAD_HOLDS,
        THREAD_WITHDRAWS,                   // it was let go
        THREAD_GONE
    };

    enum TurnBit {                          // what is upright already
        TURNED_X = 1,
        TURNED_Y = 2,
        TURNED_UP = 4,                      // the model's place
        TURNED_HEAD = 8,
        TURNED_ALL = 0xF
    };

    ScuttlebugThread thread;
    FxRect hitbox;
    Vec3 threadTop;
    const StateFunction* updateFunction;
    u32 range;                              // index of ranges
    fx32 speed;                             // of the animation when it walks
    fx32 threadLength;
    fx32 endLength;                         // when it is down
    fx32 startLength;                       // nothing reads it
    fx32 threadSpeed;                       // how fast it goes up or down
    fx32 footstepFrame;                     // of the last one that was heard
    s16 headAngle;
    u16 turnCooldown;
    u16 touchedWall;
    u16 wallCooldown;                       // it doesn't care about the player after it ran into a wall
    u16 withdrawSpeed;                      // index of withdrawSpeeds
    u16 squashTimer;
    u16 walks;                              // SETTING_WALKS
    u16 threadState;                        // ThreadState
    u16 cameDown;
    u16 pause;
    s16 endAngleX;                          // of rotation, when it turns upright
    s16 endAngleY;
    u16 spinTimer;                          // it spins faster after it hit a player
    s16 spinSpeed;
    u16 unk5FC;
    u16 hides;                              // only a player right below makes it come
    u16 walking;                            // off the thread
    u16 colliderLinked;
    bool wasSeen;                           // it has come down before
    bool movesDown;
    u8 turnBits;                            // TurnBit
    s8 updateStep;

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Scuttlebug() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    bool squashedState();
    bool turnState();                       // around, at a wall
    bool slowDownState();
    bool chaseState();
    bool jumpState();                       // it has seen the player
    bool turnToPlayerState();
    bool walkState();
    void updateFootsteps();
    bool letGoState();
    bool climbState();                      // back up to where it was at first
    bool hangState();                       // up and down
    bool moveOnThread(s32 slowly);          // true when it is at the end
    bool dropState();
    bool noticeState();
    bool waitState();
    bool hideState();

    bool isPlayerNear();
    void withdrawThread();
    bool turnUpright();                     // true when it is
    bool letThreadGo();
    void updateColliderLink();              // only below the top of the screen
    bool updateState();
    bool switchState(const StateFunction* function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    static bool loadResources();
    static Object* construct();

    static const s32 ranges[2];             // in pixels
    static const fx32 threadSpeeds[2];      // the highest one down, when it comes and later
    static const fx32 threadAccelerations[2];
    static const fx32 withdrawSpeeds[2];
    static const fx32 chaseSpeeds[2];       // by direction
    static const fx32 walkSpeeds[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;

    static const StateFunction hideFunction;
    static const StateFunction squashedFunction;
    static const StateFunction turnFunction;
    static const StateFunction slowDownFunction;
    static const StateFunction chaseFunction;
    static const StateFunction jumpFunction;
    static const StateFunction turnToPlayerFunction;
    static const StateFunction walkFunction;
    static const StateFunction letGoFunction;
    static const StateFunction climbFunction;
    static const StateFunction hangFunction;
    static const StateFunction dropFunction;
    static const StateFunction noticeFunction;
    static const StateFunction waitFunction;
    static const ActorProfile profile;

private:
    void initHitbox(fx32 y, fx32 halfWidth, fx32 halfHeight);
    void updateHitbox();
    void updateThread();
    void destroyWithThread();
    bool updateGround();                    // true when it stands on it
    void updateSpeed(fx32 step, fx32 max);
    void playAnimation(u32 id) { model.init(id, FrameCtrl::LOOPING, FX32(0.5), 0); }
};
CHECK_SIZEOF(Scuttlebug, 0x608);
