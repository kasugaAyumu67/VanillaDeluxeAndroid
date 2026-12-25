#pragma once

#include "Actors/BossFlash.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

class Spiny;

// The boss of world 7's castle, object 0x81. He flies around on his cloud and swoops down on the player, throws Spinies
// or makes lightning strike below him.
class Lakithunder : public StageEntity3DAnm {
public:
    typedef bool (Lakithunder::*StateFunction)();

    enum Animation {
        ANIMATION_SWOOP,
        ANIMATION_SWOOP_START,
        ANIMATION_DAMAGE,
        ANIMATION_THROW,
        ANIMATION_LIGHTNING_START,
        ANIMATION_LIGHTNING_END,
        ANIMATION_DEAD,
        ANIMATION_DEAD_LANDED,
        ANIMATION_WAIT
    };

    enum Node {                             // of the model
        NODE_RIGHT_HAND = 5,
        NODE_HEAD
    };

    enum Attack {
        ATTACK_SWOOP,
        ATTACK_SPINIES,
        ATTACK_LIGHTNING
    };

    enum Damage {
        DAMAGE_FIREBALL = 10,
        DAMAGE_STOMP = 50,
        DAMAGE_GROUND_POUND = 75,
        DAMAGE_MAX = 150,                   // that is his end
        DAMAGE_STAGE = 50                   // his attacks change each time he has taken that much
    };

    enum HoverMode {
        HOVER_ACROSS,                       // from one half of the view to the other, with the camera
        HOVER_ON_SPOT,
        HOVER_IN_VIEW                       // as the first, but the camera doesn't take him along
    };

    enum SwoopKind {                        // by where the player is
        SWOOP_MIDDLE,
        SWOOP_NEAR,
        SWOOP_FAR
    };

    enum StompResult {                      // of a mega player
        STOMP_RESULT_NONE,
        STOMP_RESULT_HIT,
        STOMP_RESULT_BUMPED
    };

    enum DefeatStep {
        DEFEAT_FALLS,                       // off his cloud
        DEFEAT_BOUNCES,
        DEFEAT_LIES
    };

    enum SquashStep {
        SQUASH_FALLS,
        SQUASH_FLATTENS,
        SQUASH_STAYS,
        SQUASH_ENDS
    };

    enum WhiteStep {
        WHITE_STARTS,
        WHITE_BURNS,
        WHITE_FLASHES,
        WHITE_INCREASES,
        WHITE_FULL,
        WHITE_OVER
    };

    enum StatusFlag {                       // nothing reads them
        STATUS_INTRO = 1,
        STATUS_UNK4 = 4,
        STATUS_DEFEATED = 8,
        STATUS_APPEARED = 0x80000000
    };

    const StateFunction* updateFunction;
    const StateFunction* interruptedFunction;       // the state he goes back to after a hit
    u32 spinyGUID;                          // the one in his hand
    Vec3 handPosition;                      // of nodes, when he was drawn last
    Vec3 headPosition;
    Vec3 circleCenter;                      // of the loop he flies before he swoops down
    fx32 groundY;                           // where he fell to
    fx32 spawnY;
    fx32 acceleration;
    fx32 defeatY;
    fx32 appearRadius;                      // he swings from side to side as he comes closer
    fx32 appearX;
    s32 spinSpeed;
    u32 cloudEmitterID;
    u32 chargeEmitterIDs[2];                // for the lightning
    u32 dischargeEmitterIDs[2];
    u32 burnEmitterIDs[2];
    u32 lastAnimation;                      // nothing reads it
    u32 statusFlags;                        // StatusFlag
    u32 circleProgress;                     // how far he has got: a full circle is 0x10000
    u32 rolled;                             // the same, as he rolls away
    u16 rollSpeed;
    u16 chargeTimer;
    u16 dischargeTimer;
    u16 bounceTimer;
    u16 damage;
    u16 unk54A;
    u16 bounceCount;
    u16 squashTimer;
    u16 attackIndex;                        // in attackPatterns
    u16 lightningCount;
    u16 throwTimer;
    u16 stunTimer;
    u16 defeatStep;                         // DefeatStep
    u16 blinkOff;
    u16 blinkTimer;
    u16 invincibleTimer;                    // he blinks until then
    u16 spiniesThrown;
    u16 endTimer;
    u16 unk564;
    u16 unk566;
    u16 swooping;                           // the loop is over
    u16 swoopKind;                          // SwoopKind
    u16 lightningTimer;
    u16 isOutOfView;
    u16 linkTimer;                          // until he can be touched again
    u16 hitByFireball;                      // nothing reads it
    u16 boltHitPlayer;
    u16 bumpCooldown;
    s16 goalRotationY;
    s16 circleAngle;
    u8 actionStep;
    u8 stompResult;                         // StompResult
    u8 groundPoundCount;                    // he took
    u8 stompCount;
    u8 keptInView;                          // the camera zooms out for him
    u8 scenePlayerID;
    u8 stompPlayerID;
    u8 isWatched;                           // the players look at him
    s8 updateStep;                          // -1: the state ends
    u32 fogTable[BossFlash::TABLE_WORDS];
    u8 flashStep;                           // BossFlash::Step
    u8 burnTimer;
    u8 flashTimer;
    u8 burning;
    u8 flashCount;
    u8 fogDensity;
    u8 whiteStep;                           // WhiteStep

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Lakithunder() {}
    virtual bool updateMain();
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

    bool defeatedState();
    void removeWalls();                     // so that the player can leave
    bool rollState();                       // after a ground pound, up to where he was
    bool squashedState();                   // by a mega player
    bool hurtState();                       // he spins around
    bool stunnedState();                    // after a stomp
    bool lightningState();
    void checkView();
    void flashScreen();
    bool throwState();
    void throwSpiny(Spiny& spiny);
    bool throwPauseState();                 // before and after each Spiny
    bool hoverState();                      // before he swoops down
    bool swoopState();
    void startSwoop();
    bool introEndState();
    bool introLightningState();
    bool appearState();
    bool waitState();                       // for his event
    void flyCircle();
    void updateSwoop();
    void hover(s32 mode);                   // HoverMode
    fx32 followCamera(fx32 x, s32 playerID);
    s32 isRightOfMiddle(fx32 x, s32 playerID);      // of what the player's screen shows
    void chooseAttack();
    void stopDischarge();
    void runDischarge();
    void stopCharge();
    void runCharge();
    void runCloud();
    bool isOutsideCamera(s32 widthIndex);   // in viewWidths
    void updateWhite();
    s32 getStage();                         // 0 to 2, by his damage
    bool checkDefeat();
    void updateBlinking();
    bool updateState();
    void resumeState(const StateFunction* function);        // without starting it again
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const u8 bounceVolumes[3];
    static const s32 scoreTypes[3];         // for a hit, by getStage()
    static const s32 viewWidths[3];
    static const u8 attackPatterns[3][4];   // Attack, by getStage()
    // By direction or the half of the view he is in.
    static const s16 lookAngles[2];
    static const fx32 farSwoopVelocities[2];
    static const fx32 bumpParticleOffsets[2];
    static const fx32 defeatVelocities[2];
    static const fx32 rollVelocities[2];
    static const fx32 middleSwoopVelocities[2];
    static const fx32 nearSwoopVelocities[2];
    static const fx32 returnVelocities[2];  // into the view
    static const fx32 throwEndVelocities[2];
    static const fx32 hoverVelocities[2];
    static const fx32 knockVelocities[2];
    static const fx32 circleOffsets[2];
    static const fx32 bumpVelocities[2];    // of the player
    static const fx32 swayVelocities[2];
    static const CollisionMgr::LineSensorH bottomSensor;
    static const CollisionMgr::LineSensorV sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static const StateFunction sWaitState;
    static const StateFunction sIntroLightningState;
    static const StateFunction sAppearState;
    static const StateFunction sHurtState;
    static const StateFunction sSwoopState;
    static const StateFunction sIntroEndState;
    static const StateFunction sDefeatedState;
    static const StateFunction sRollState;
    static const StateFunction sSquashedState;
    static const StateFunction sStunnedState;
    static const StateFunction sLightningState;
    static const StateFunction sThrowState;
    static const StateFunction sThrowPauseState;
    static const StateFunction sHoverState;

private:
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    void interrupt(const StateFunction& function)
    {
        interruptedFunction = updateFunction;
        switchState(function);
    }
    void startBlinking(u16 time)
    {
        fogFlag = true;
        blinkOff = false;
        blinkTimer = 0;
        invincibleTimer = time;
    }
    void setScale(fx32 size);
    void playOnce(u32 id);
    void playWait();
    void spin();
    void lookAtPlayer(s32 distanceX, s32 distanceY);
    void startCharge();
    void updateCharge();
    bool strike();                          // true when there is a bolt
    void setFog();
    void score(s32 type);
    void bumpPlayer(u8 side);
};
CHECK_SIZEOF(Lakithunder, 0x5B0);
