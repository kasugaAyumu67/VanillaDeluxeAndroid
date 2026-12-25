#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// The boss of world 2's castle, object 0x80: a worm in the sand. He comes up somewhere, spits stones at the player and
// goes down again. The player can jump on his head.
class Mummipokey : public StageEntity3DAnm {
public:
    typedef bool (Mummipokey::*StateFunction)();

    enum AnimationID {
        ANIMATION_WAIT,
        ANIMATION_ATTACK,
        ANIMATION_APPEAR,
        ANIMATION_DAMAGE,
        ANIMATION_HIDE,
        ANIMATION_HIP_DAMAGE,               // a ground pound
        ANIMATION_DEAD
    };

    enum Node {                             // of the model
        NODE_ROOT = 1,
        NODE_BODY_1,
        NODE_BODY_2,
        NODE_BODY_3,
        NODE_HEAD = 6,
        NODE_UPPER_JAW = 8
    };

    enum Damage {
        DAMAGE_FIREBALL = 10,
        DAMAGE_STOMP = 50,
        DAMAGE_GROUND_POUND = 75,
        DAMAGE_STAGE = 50,                  // he gets faster each time he has taken that much
        DAMAGE_MAX = 150                    // that is his end; also a ground pound after a stomp, or the other way round
    };

    enum Trick {                            // what he does when he has come up a part of the way and looked around
        TRICK_NONE,                         // comes up to spit when the player is in front of him, or goes down again
        TRICK_FEINT,                        // goes down again; he also comes up less
        TRICK_SPIT_LOW                      // spits from there
    };

    enum PatternStep {                      // from his second stage on: which one is next
        PATTERN_APPEAR,                     // he comes up at once
        PATTERN_SPIT_LOW,
        PATTERN_FEINT
    };

    enum MegaContact {
        MEGA_NONE,
        MEGA_STOMPS,
        MEGA_BUMPS
    };

    enum HeadAxis { HEAD_TURNS_Y, HEAD_TURNS_X };

    enum SquashStep {                       // under a mega player
        SQUASH_FLATTENS,
        SQUASH_WAITS,
        SQUASH_RISES
    };

    enum {
        PART_COUNT = 5,
        PLACE_COUNT = 10,                   // where he can come up, 16 pixels apart
        PATTERN_LENGTH = 6
    };

    Model groundModel;                      // the sand in front of him
    Animation visibility;                   // of his parts: each frame has one less
    ActiveCollider rootCollider;            // the one of the head is activeCollider
    ActiveCollider body1Collider;
    ActiveCollider body2Collider;
    ActiveCollider body3Collider;
    FxRect headHitbox;
    FxRect rootHitbox;
    FxRect body1Hitbox;
    FxRect body2Hitbox;
    FxRect body3Hitbox;
    u32 unk87C[4];
    Vec3 spawnPosition;
    Vec3 groundPosition;
    Vec3 rootPosition;                      // of nodes, when he was drawn last
    Vec3 body1Position;
    Vec3 body2Position;
    Vec3 body3Position;
    Vec3 headPosition;
    Vec3 mouthPosition;
    const StateFunction* updateFunction;
    fx32 spitFrame;                         // of the animation: he has spit already
    fx32 topY;                              // how high he comes up
    fx32 calmTopY;                          // from there on the ground doesn't shake any more
    fx32 hiddenY;
    fx32 lookTopY;                          // the same two when he comes up only a part of the way
    fx32 calmLookY;
    fx32 poundVelocity;                     // of the player that ground pounded him; nothing reads it
    fx32 poundedPlayerY;
    fx32 poundedY;                          // where he was then
    fx32 visibilityFrame;
    fx32 soundFrame;                        // of the animation: its sound was played already
    s16 headAngleY;
    s16 headAngleX;
    u32 appearEmitterIDs[2];
    u32 sandEmitterID;
    u16 shaking;                            // the screen
    u16 squashTimer;
    u16 explodedParts;
    u16 damage;
    u16 partTimer;                          // until the next one explodes
    u16 unk956;
    u16 stateTimer;
    u16 blinkPhase;                         // 0: white
    u16 blinkInterval;
    u16 blinkTimer;                         // nothing hurts him until then
    u16 riseTimer;                          // he comes up fast: who is on him is thrown off
    u16 collidersLinked;
    u16 looksAround;
    u16 lookTurns;
    u16 lastPlaces;                         // a bit for each place
    u16 headTurned;                         // modelCallback() turns it
    u16 aimed;
    u16 trick;                              // Trick
    u16 bumpCooldown;
    u16 swayTimer;                          // he goes to and fro
    s16 spitAngle;
    u8 squashStep;                          // SquashStep
    u8 megaContact;                         // MegaContact
    u8 groundPounds;
    u8 stomps;
    u8 appearsAtOnce;
    u8 patternIndex;
    u8 headAxis;                            // HeadAxis
    u8 stompingPlayerID;
    bool inIntro;                           // nothing reads it
    u8 place;
    u8 halfPlace;                           // 0 or 1: 8 pixels further
    u8 hitPlayerID;
    bool playersLook;                       // at him
    u8 thrownPlayerID;
    u8 lookDirection;                       // 0: his head turns back
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Mummipokey() {}
    virtual bool updateMain();
    virtual void updateFireballWiggle();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void postRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    bool explodeState();                    // part by part, then the key comes out
    void updateExplosions();
    bool defeatedState();
    void updateDefeatedSound();
    bool squashedState();                   // by a mega player
    bool bumpedState();
    bool throwOffState();                   // the player that ground pounded him
    bool groundPoundedState();
    bool stompedState();
    bool hideState();
    bool restState();
    bool spitState();
    bool appearState();
    bool lookState();
    bool appearPartlyState();
    bool hiddenState();                     // until he comes up at another place
    bool introEndState();
    bool introState();
    bool waitState();                       // until the player is there

    bool turnHead();                        // true when it is as far as it goes
    void sway();
    void updateAppearParticles();
    void createSandBurst();
    bool aim();                             // false when the player isn't in front of him
    void linkColliders();
    void unlinkColliders();
    void updateColliders();
    s32 getStage() const;
    void hurtPlayer(Player& player);
    bool reactToDamage(bool fireball);      // true when that was his end
    void updateBlinking();
    bool updateState();
    bool switchState(const StateFunction* function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    static bool loadResources();
    static Object* construct();

    static const u8 defeatedVolumes[3];
    static const s16 lookLimitsLeft[2];     // of headAngleX, by lookDirection
    static const s16 lookSpeedsLeft[2];
    static const s16 lookLimitsRight[2];
    static const s16 lookSpeedsRight[2];
    // By stage.
    static const u16 lookTimes[3];
    static const u16 shortLookTimes[3];     // with a trick
    static const u16 restTimes[3];
    static const s32 hitPoints[3];
    static const u8 pattern[8];             // of the second stage: PatternStep
    static const u8 lastPattern[8];
    // By direction.
    static const fx32 bumpVelocities[2];
    static const fx32 playerBumpVelocities[2];
    static const fx32 bumpParticleOffsets[2];
    static const fx32 shellParticleOffsets[2];
    static const AcConfig acConfig;

    static const StateFunction squashedFunction;
    static const StateFunction defeatedFunction;
    static const StateFunction waitFunction;
    static const StateFunction bumpedFunction;
    static const StateFunction hiddenFunction;
    static const StateFunction introFunction;
    static const StateFunction restFunction;
    static const StateFunction explodeFunction;
    static const StateFunction introEndFunction;
    static const StateFunction stompedFunction;
    static const StateFunction groundPoundedFunction;
    static const StateFunction hideFunction;
    static const StateFunction throwOffFunction;
    static const StateFunction spitFunction;
    static const StateFunction appearFunction;
    static const StateFunction lookFunction;
    static const StateFunction appearPartlyFunction;
    static const ActorProfile profile;

private:
    void playAnimation(u32 id, FrameCtrl::Type type) { model.init(id, type, FX32(0.5), 0); }
    fx32 getFrameNumber() const { return (model.frameController.currentFrame + FX32(1)) & ~0xFFF; }     // from FX32(1) on
    bool isBeaten() const { return damage >= DAMAGE_MAX; }
    void startShaking();
    void stopShaking();
    void startBlinking(u16 frames);
    void scoreAtHead(u32 points);
    void createSquashParticles();
    void bumpPlayer(u8 direction);          // and he goes the other way
    void keepPlayerOnHead();
    void keepAbovePound();                  // he doesn't go down far
    bool rise(fx32 end);                    // true when he is there
    bool sink();                            // true when he is hidden
    void initHitbox(ActiveCollider& collider, FxRect& hitbox, fx32 halfHeight);
    static void moveHitbox(ActiveCollider& collider, const FxRect& hitbox);
    Vec3 getSandPosition() const;           // where he comes out of it
    void updateSandParticles();
    void switchAfterLook();
    fx32 getPlaceX() const { return spawnPosition.x + FX32(32) + (place << 16); }
};
CHECK_SIZEOF(Mummipokey, 0x988);
