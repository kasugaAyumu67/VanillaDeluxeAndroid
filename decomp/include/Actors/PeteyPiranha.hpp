#pragma once

#include "Actors/BossFlash.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/Platform.hpp"

// The boss of world 5's castle, object 0x77. He sleeps until Bowser Jr. wakes him, then flies around and dives at the
// player. When he misses he slips and falls on his back, and then the player can jump on him.
class PeteyPiranha : public StageEntity {
public:
    typedef bool (PeteyPiranha::*StateFunction)(s32 arg);

    enum Animation {
        ANIMATION_ATTACK_START,
        ANIMATION_ATTACK_END,
        ANIMATION_DAMAGE,
        ANIMATION_DOWN,
        ANIMATION_FLY,
        ANIMATION_HIT_START,                // he hit the player
        ANIMATION_HIT_END,
        ANIMATION_SLEEP,
        ANIMATION_SLEEP_DAMAGE,
        ANIMATION_SLEEP_MAME,
        ANIMATION_SLIP,
        ANIMATION_STAND,
        ANIMATION_TRANCE,
        ANIMATION_DEAD
    };

    enum Node {                             // of the model
        NODE_LEFT_LEG = 1,
        NODE_RIGHT_LEG,
        NODE_NAVEL,
        NODE_NECK_1,
        NODE_NECK_2,
        NODE_UPPER_JAW = 7
    };

    enum { HIT_COOLDOWN = 8 };

    enum Pose {
        POSE_UPRIGHT,                       // he hurts who touches him
        POSE_ON_BACK,
        POSE_FALLING
    };

    enum NodeRotation {                     // what modelCallback() turns
        ROTATES_NOTHING,
        ROTATES_LEGS,
        ROTATES_NECK
    };

    enum Turning {
        TURNS_NOT,
        TURNS_AROUND,                       // at an even speed, then his direction changes
        TURNS_FASTER                        // faster and faster, to the direction he has already
    };

    enum StateArg {
        ARG_NONE,
        ARG_UNK1,
        ARG_TURN,                           // Turning is one less
        ARG_TURN_FASTER
    };

    enum FlyStep {
        FLY_BRAKES,                         // until he doesn't rise any more
        FLY_ACROSS = 2,
        FLY_DIVES,
        FLY_FALLS,
        FLY_HIT_START,
        FLY_HIT_END,
        FLY_RISES = 9,
        FLY_AIMS = 20
    };

    enum HopStep {
        HOP_CROUCHES,
        HOP_STRETCHES,                      // and jumps up
        HOP_ON_SPOT,
        HOP_ALONG,
        HOP_LANDED,
        HOP_TURNS,
        HOP_WAITS,
        HOP_CROUCHED = 10
    };

    enum FallStep {
        FALL_STARTS,
        FALL_DOWN = 5
    };

    enum DizzyStep {
        DIZZY_WAKES,                        // the animation before is still there
        DIZZY_LIES,
        DIZZY_GETS_UP
    };

    enum DefeatStep {
        DEFEAT_HURT,
        DEFEAT_WITHERS,
        DEFEAT_FLASHES,
        DEFEAT_TURNS_WHITE,
        DEFEAT_BURNS
    };

    enum Damage {
        DAMAGE_NONE = 0,                    // he only wakes up
        DAMAGE_FIREBALL = 10,
        DAMAGE_STOMP = 30,
        DAMAGE_GROUND_POUND = 60,
        DAMAGE_MAX = 90,                    // that is his end
        DAMAGE_STAGE = 30,                  // he gets faster each time he has taken that much
        DAMAGE_HOPS = 60                    // from then on he hops before he flies
    };

    BlendModelAnm model;
    RotatingPlatform outerPlatform;         // over his head while he lies on his back: these two go down to both sides,
    RotatingPlatform innerPlatform;         // this one towards his body
    RotatingPlatform topPlatform;
    FxRect hitbox;
    Vec3 spawnPosition;
    Vec3 headPosition;                      // of nodes, when he was drawn last
    Vec3 navelPosition;
    Vec3 jawPosition;
    Vec2 playerDistance;                    // in pixels
    u32 dizzyEmitterID;
    u32 burnEmitterIDs[2];
    fx32 zoneLeft;
    fx32 zoneRight;
    fx32 maxFlapSpeed;                      // of the animation; these are set by startFlying()
    fx32 flapSpeedStep;
    fx32 riseVelocity;
    fx32 flyAcceleration;
    fx32 flapSpeed;
    s32 turnSpeed;
    s32 turnAcceleration;
    s32 attackDistance;                     // how near the player has to be, in pixels
    s32 animationID;                        // Animation
    s32 timer;                              // of the state; while he sleeps or wakes up: what was heard or done already
    s32 outOfView;                          // bool; nothing reads it
    s32 passesLeft;                         // over the player until he dives
    s32 hitCooldown;
    Vec3s leftLegRotation;
    Vec3s rightLegRotation;
    Vec3s neckRotation;
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    s16 actionStep;
    s16 blinkTimer;                         // nothing hurts him until then
    u16 damage;
    u16 bobTimer;                           // up and down while he flies across
    u8 passed;                              // the player, since he turned
    u8 turning;                             // Turning
    u8 unk6E4;
    u8 hitPlayer;
    u8 diveStep;                            // nothing reads it
    u8 unk6E7;
    u8 nodeRotation;                        // NodeRotation
    u8 whiteFlag;
    u8 pose;                                // Pose
    u8 unk6EB;
    u8 unk6EC;
    u8 slipped;                             // the particles are there
    u8 hurt;                                // since he lies there
    u8 flashStep;                           // BossFlash::Step
    u8 endTimer;
    u8 flashTimer;
    u8 burning;
    u8 flashCount;
    u8 fogDensity;
    u32 fogTable[BossFlash::TABLE_WORDS];
    u8 squashed;
    u8 squashTimer;
    Vec3 squash;                            // times his scale

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~PeteyPiranha() {}
    virtual bool updateMain();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateNodePositions();
    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    void linkTopPlatform(fx32 x, fx32 y);   // y is from his head
    void linkInnerPlatform(fx32 x, fx32 y, s16 angle);
    void linkOuterPlatform(fx32 x, fx32 y, s16 angle);
    void updateBlinking();

    void updateState(s32 arg);
    bool switchState(StateFunction function, s32 arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool defeatedState(s32 arg);
    bool squashedState(s32 arg);            // by a mega player
    bool fallState(s32 arg);                // out of the air
    bool hopState(s32 arg);                 // before he flies, once he is hurt
    bool standUpState(s32 arg);
    bool damagedState(s32 arg);
    bool dizzyState(s32 arg);
    bool slipState(s32 arg);                // and lands on his back
    bool flyState(s32 arg);
    bool wakeUpState(s32 arg);              // when the scene was seen before
    bool hitAwakeState(s32 arg);
    bool sleepState(s32 arg);              // until Bowser Jr. is done

    void startFlying();
    s32 updatePlatformHits();               // who jumped on him, a PlatformHit
    void takeDamage(s32 amount);

    static bool loadResources();
    static Object* construct();

    // By direction.
    static const s16 hopTurnAngles[2];      // where he is turned around
    static const s16 flyTurnAngles[2];
    static const s16 hopTurnSpeeds[2];
    static const s16 flyTurnSpeeds[2];
    static const fx32 bumpVelocities[2];    // of the player
    static const VecFx32 headOffset;        // from its node
    // By damage and direction.
    static const fx16 flyVelocities[3][2];
    static const fx16 diveVelocities[3][2];
    static const s32 hitPoints[4];
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    enum PlatformHit {
        HIT_DEFEATED = -1,
        HIT_NONE,
        HIT_OUTER,
        HIT_TOP,
        HIT_BY_OTHER                        // no player
    };

    void playAnimation(u32 id, u32 blendFrames, FrameCtrl::Type type, fx32 speed)
    {
        animationID = id;
        model.pushAnimation(id, blendFrames, type, speed, 0);
    }
    u16 getFrame() const { return model.frameController.getFrame(); }
    s32 getStage() const { return damage / DAMAGE_STAGE; }
    bool isBeaten() const { return damage >= DAMAGE_MAX; }
    inline void unlinkPlatforms();
    void followPlatforms();
    void applyHitbox();
    bool turnAround(const s16* speeds, const s16* angles);  // these three: true when it is done
    bool turnFaster(s32 acceleration);
    bool land();
    void setFog();
    Vec3 getEndPosition() const;            // where he burns and the key comes out
    void beginScene();
    void updateScene(u32 lookFrame, u32 musicFrame);
    void endScene();
    void updateHopAnimation();
    void hopBack();                         // from the end of the room
    void breathe();
    bool isWakingUp() const;
    void makePlayerJump(Player& player, fx32 velocity);
    fx32 getPushVelocity(bool rightwards, fx32 x, fx32 wallDistance) const;
    void defeatWithJump(Player& player, fx32 velocity);
};
CHECK_SIZEOF(PeteyPiranha, 0x72C);

inline void PeteyPiranha::unlinkPlatforms()
{
    outerPlatform.unlink();
    innerPlatform.unlink();
    topPlatform.unlink();
}

inline bool isSet(const PeteyPiranha::StateFunction& function) { return *(const u32*)&function != 0; }
