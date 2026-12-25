#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Bowser: object 0x83 in the first castle, 0x84 as Dry Bowser, 0x85 as the giant one that Bowser Jr. brings back at last.
class Bowser : public StageEntity {
public:
    enum ObjectID {
        BOWSER_ID = 0x83,
        DRY_BOWSER_ID = 0x84,
        GIANT_BOWSER_ID = 0x85
    };

    enum Kind { BOWSER, DRY_BOWSER, GIANT_BOWSER, KIND_COUNT };
    enum Size { SIZE_NORMAL, SIZE_GIANT, SIZE_COUNT };

    enum Setting {
        SETTING_NO_ENTRANCE = 0xF       // it is there from the start
    };

    // What the fight has come to, for the others that take part in it.
    enum FightStatus {
        FIGHT_ON,
        FIGHT_WON,
        FIGHT_BOWSER_GONE               // off the screen
    };

    enum JuniorStatus { JUNIOR_FIGHTS, JUNIOR_BEATEN };

    enum FallStatus {
        NOT_BEATEN,
        FALLS,
        FALLEN                          // the player doesn't look at it any more
    };

    enum StateArg {                     // what a state is told, bits
        ARG_FAST = 1,                   // it is pushed a little faster
        ARG_SHELL = 2,                  // these two: nobody asks for them
        ARG_WALK = 8,
        ARG_RIGHT = 0x10000             // it goes to the right, else to the left
    };

    enum WantedNode {                   // bits
        WANTS_HAND = 1,
        WANTS_LEFT_FOOT = 2,
        WANTS_RIGHT_FOOT = 4
    };

    enum FlameKind {                    // what it breathes
        FLAMES_NORMAL,                  // by kind
        FLAMES_GIANT,
        FLAMES_TRIPLE,
        FLAMES_BURST
    };

    enum ArenaEnd {
        NOT_AT_END,
        AT_END,
        AT_END_THROWS                   // Dry Bowser: a round of bones is next
    };

    enum { BONE_MODEL_COUNT = 6, PIECE_COUNT = 8, NO_BONE = -1 };

    // One of the bones Dry Bowser and the skeleton in the lava fall into.
    class Piece {
    public:
        s8 modelID;                     // or NO_BONE
        Vec3s rotation;
        s16 spin;                       // a frame
        Vec3 position;

        Piece();
        ~Piece();
        void render(Model* models);
        void moveTo(const Vec3& place);
        void init(const Vec3& place, s8 modelID);
    };
    CHECK_SIZEOF(Piece, 0x24);

    typedef bool (Bowser::*StateFunction)(bool switching);      // true from switchState(); no state asks
    typedef void (Bowser::*ActionFunction)();
    typedef bool (Bowser::*ChoiceFunction)(bool walking);
    typedef void (Bowser::*FlameFunction)(Vec3& place);
    typedef bool (Bowser::*InterruptFunction)();
    typedef s32 (Bowser::*ArenaEndFunction)();
    typedef void (Bowser::*PlayerFunction)(Player& player);

    BlendModelAnm model;
    ModelAnm skeleton;                  // what is left of Bowser in the lava
    Model boneModels[BONE_MODEL_COUNT];
    Piece pieces[PIECE_COUNT];
    StateFunction state;

    // What is different for each kind.
    ActionFunction renderFunction;      // NULL: not drawn
    ActionFunction countActionTimers;
    ChoiceFunction chooseAction;        // true when it did something else than it was doing
    FlameFunction spawnFlames;
    InterruptFunction checkJuniorBeaten;
    ArenaEndFunction checkArenaEnd;     // ArenaEnd
    PlayerFunction hurtPlayer;
    ActionFunction setBody;             // the box of its body
    ActionFunction setHead;             // of its head, every frame
    ActionFunction setTurningBody;
    ActionFunction setDashingBody;
    ActionFunction setHopBody;
    ActionFunction makeSteps;
    ActionFunction makeDashSteps;
    ActionFunction land;

    s8 updateStep;                      // -1: the state ends
    s16 walkSide;                       // the way it walks: 1 to the right
    s32 stateArg;                       // StateArg
    s8 kind;                            // Kind
    s8 size;                            // Size
    s8 wantedNodes;                     // WantedNode: what onRender() finds the places of
    s8 bonesLeft;                       // to throw
    Vec3 mouth;                         // places of the model's nodes
    Vec3 hand;
    Vec3 leftFoot;
    Vec3 rightFoot;
    fx32 slowdown;                      // of velocity.x, down to 0
    fx32 playerVelocityH;               // from before it was squashed
    s8 bridgeGone;
    s8 fallStatus;                      // FallStatus
    fx32 arenaLeft;
    fx32 arenaRight;
    s8 lavaJumpsLeft;
    s8 lavaJumpStep;
    s8 unkAC2;
    s8 landed;
    s8 keepsInView;                     // the camera shows it and the player
    u16 touchTimer;                     // until it can hurt the player again
    fx32 squash;                        // how flat it is; 1 is normal
    Player* squashingPlayer;
    s8 pushedRight;
    s8 turnsHead;
    s16 headAngle;
    s8 nextWalkSide;                    // instead of its own choice; -1: none
    s8 hitPoints;                       // a fireball takes one
    s8 shellHitsLeft;
    s8 flashing;
    u16 stateTimer;
    u16 flashTimer;
    s16 turnTimer;                      // until it turns to the player
    s16 shudderTimer;                   // after a fireball
    s8 fireTimeIndex;
    s16 fireTimer;                      // these three count the times that it could do so
    s16 jumpTimer;
    s16 throwTimer;
    s8 flameKind;                       // FlameKind
    s16 burstCount;
    ActiveCollider bodyCollider;
    ActiveCollider headCollider;
    CollisionMgr sensors;
    u32 emitterIDs[2];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Bowser() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void updateAnimation();
    virtual void onFireballHit();
    virtual void onBlueShellHit();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    // Setup.
    static bool loadBowser();
    static bool loadDryBowser();
    static bool loadGiantBowser();
    static Object* constructBowser();
    static Object* constructDryBowser();
    static Object* constructGiantBowser();
    void setKind();
    void setArena();
    void beginFight();
    void initSensors();
    void facePlayer();

    // The fight.
    static s32 getFightStatus();
    static void setFightStatus(s32 status);
    static bool isJuniorBeaten();
    static s32 getJuniorStatus();
    static void setJuniorStatus(s32 status);
    void endFight();                    // the music stops; not while Bowser Jr. is still there

    // Animations.
    void startDamage();
    void startLeap();
    void startKnockBack();
    void startRoar();
    void startUnusedDamage();
    void startLavaFlailing();
    void startFalling();
    void startFlailing();
    void startLanding();
    void startJump();
    void startDashEnd();
    void startDash();
    void startDashStart();
    void startHopFire();
    void startThrow();
    void startFire();
    void startWalkBackwards();
    void startWalk();
    void startTurn();
    void startIdle();

    // Drawing.
    static void modelCallback(NNSG3dRS* rs);
    void renderBowser();
    void renderDryBowser();
    void renderGiantBowser();
    void renderSkeleton();
    void renderPieces();
    void initPieces(const Vec3& place, const s8* modelIDs, s32 count);
    void getParticlePlaces(Vec3* places, u32 emitterID, u32 count);
    void findRightFoot();
    void findLeftFoot();
    void findHand();
    void findMouth();
    void updateShudder();

    // The head's angle.
    void raiseHeadAfterDash();
    void raiseHeadToHighPlayer();
    void levelHeadTurning();
    void levelHeadThrowing();
    void levelHeadBreathing();
    void lookAtPlayer();

    // Boxes.
    void setGiantHopBody();
    void setNormalHopBody();
    void setGiantDashingBody();
    void setNormalDashingBody();
    void setGiantTurningBody();
    void setNormalTurningBody();
    void setGiantHead();
    void setNormalHead();
    void setGiantBody();
    void setNormalBody();

    // Where its sides are.
    fx32 getBackX();
    fx32 getFrontX();

    // Particles, sounds and shaking.
    void spawnHitParticles(const Vec3& place);
    void spawnBreathParticles();
    void spawnCrumbs(const Vec3& place);
    void landGiant();
    void landDry();
    void landBowser();
    void makeDryDashSteps();
    void makeHeavyDashSteps();
    void makeDrySteps();
    void makeHeavySteps();
    void runLavaBubbles();
    void spawnLavaSplash();
    void shakeForRoarBurst();
    void shakeForRoar();
    void shakeForSquash();
    void shake(u8 viewShake, s32 sfxID);

    // States: beaten.
    bool giantFallState(bool switching);
    bool lavaBonesState(bool switching);
    bool dryFallState(bool switching);
    bool skeletonState(bool switching);
    bool updateLavaJump();              // true when one is over
    bool lavaState(bool switching);
    bool fallState(bool switching);
    bool bridgeGoneState(bool switching);

    // States: hit.
    bool pushedState(bool switching);           // by Mega Mario
    bool shellHitState(bool switching);
    bool shatterState(bool switching);
    bool unusedDamageState(bool switching);
    bool bonesState(bool switching);
    bool drySquashedState(bool switching);
    bool unsquashState(bool switching);
    bool squashedState(bool switching);

    // States: running past the player, to the right.
    bool dashEndState(bool switching);
    bool dashState(bool switching);
    bool turnRightState(bool switching);
    bool turnLeftState(bool switching);

    // States: walking and attacks.
    s32 chooseWalkSide();
    bool mustTurn();                    // the player has been behind it long enough
    void spawnBurstFlame(Vec3& place);
    void spawnTripleFlames(Vec3& place);
    void spawnGiantFlame(Vec3& place);
    void spawnFlame(Vec3& place);
    void breatheFlames();
    void throwBone();
    bool throwState(bool switching);
    bool hopFireState(bool switching);
    bool fireState(bool switching);
    void beginJump();
    bool landState(bool switching);
    bool jumpState(bool switching);
    s32 checkGiantArenaEnd();
    s32 checkDryArenaEnd();
    s32 checkNormalArenaEnd();
    s32 checkEnd();
    void beginWalk();
    bool walkState(bool switching);
    bool burstState(bool switching);
    bool idleState(bool switching);

    // States: before the fight.
    bool giantRoarState(bool switching);
    bool firstStepState(bool switching);
    bool dryRoarState(bool switching);
    bool roarState(bool switching);
    static void endOpening();
    bool leapInState(bool switching);
    bool waitState(bool switching);

    // What to do next.
    void countGiantTimers();
    void countDryTimers();
    void countNormalTimers();
    bool interruptGiant();
    bool interruptNever();
    bool chooseJump();
    bool chooseGiantAction(bool walking);
    bool chooseDryAction(bool walking);
    bool chooseNormalAction(bool walking);
    void resetThrowTimer();
    void resetJumpTimer();
    void resetFireTimer();
    bool updateState(bool switching);
    void switchToSquashed();
    void switchToFall();
    void switchToFire();
    bool switchToWalk();
    bool switchToOtherSide();
    bool switchState(StateFunction next, bool switching = true);
    bool isInState(StateFunction function) const { return state == function; }

    // Meeting the player.
    void bumpPlayer(Player& player);
    void repelShell(Player& player);
    void hurtPlayerGiant(Player& player);
    void hurtPlayerNormal(Player& player);
    void meetShellPlayer(Player& player);
    void meetMegaPlayer(Player& player);
    void squashByMegaPlayer(Player& player);
    bool isMegaPlayerStomping(ActiveCollider& self, bool allowClippedJump);

    static const s16 turnSpeeds[2];                 // these two by direction
    static const s16 facingAngles[2];
    static const fx32 normalScales[SIZE_COUNT];
    static const s8 lavaPieceModels[PIECE_COUNT];   // by piece
    static const s8 pieceModels[PIECE_COUNT];
    static const fx32 dryActionFrames[2];           // these by whether it walks: the frames of the animations
    static const fx32 giantFireFrames[2];
    static const fx32 giantJumpFrames[2];
    static const fx32 jumpFrames[2];
    static const fx32 fireFrames[2];
    static const s16 giantJumpTimes[4];
    static const s16 dryJumpTimes[4];
    static const s16 bowserJumpTimes[4];
    static const s16 burstAngles[5];
    static const u32 jumpHoldFrames[KIND_COUNT];    // the animation of a jump stops there
    static const u32 jumpLeaveFrames[KIND_COUNT];   // here it leaves the ground
    static const fx32 jumpVelocities[KIND_COUNT];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const u32 shellHitPoints[3];             // by shellHitsLeft
    static const u32 stepParticles[KIND_COUNT];
    static const fx32 stepSpeeds[KIND_COUNT];
    static const u32 hitParticles1[KIND_COUNT];
    static const u32 hitParticles2[KIND_COUNT];
    static const u32 hitParticles3[KIND_COUNT];
    static const s16 bowserFireTimes[8];
    static const s16 dryFireTimes[8];
    static const s16 giantFireTimes[8];
    static const u32 breathParticles[KIND_COUNT][2];
    static const AcConfig bodyConfig;
    static const AcConfig headConfig;
    static const AcConfig giantBodyConfig;
    static const AcConfig giantHeadConfig;
    static const u32 crumbParticles[KIND_COUNT][5];
    static const ActorProfile bowserProfile;
    static const ActorProfile dryBowserProfile;
    static const ActorProfile giantBowserProfile;
    static const s16* const fireTimes[KIND_COUNT];
    static const s16* const jumpTimes[KIND_COUNT];

    static s8 juniorStatus;                         // JuniorStatus
    static s8 fightStatus;                          // FightStatus

private:
    // Whether an animation has just gone past a frame, from last. Before its first frame last is a huge number.
    static bool wentPast(u32 frame, u32 last, u32 target) { return frame >= target && last < target; }
    static bool wentBackPast(u32 frame, u32 last, u32 target) { return frame <= target && last > target; }

    // The side of its body that is to the right.
    fx32 getRightX() { return rotation.y > 0 ? getFrontX() : getBackX(); }

    void stop()
    {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    }

    void slowDown()
    {
        velocity.x += slowdown;
        if (slowdown < 0) {
            if (velocity.x <= 0)
                velocity.x = 0;
        } else if (slowdown > 0) {
            if (velocity.x >= 0)
                velocity.x = 0;
        }
    }

    void stopAtTiles()
    {
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (sensors.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            velocity.x = 0;
    }

    bool isStateTimeOver()              // counts it down
    {
        if (stateTimer != 0)
            stateTimer--;
        return stateTimer == 0;
    }

    // In the states where it stands: turns, a little after the player got to its other side. True when it does.
    bool turnToPlayer()
    {
        if (turnTimer > 0) {
            if (mustTurn()) {
                switchState(&Bowser::turnRightState);
                return true;
            }
        } else if (direction != getHorizontalDirectionToPlayer(position)) {
            turnTimer = 10;
        }
        return false;
    }

    // Each in the unit that uses it.
    void beginModelMatrix();
    void renderModel();
    void findNode(u32 node, Vec3& place);
    void stopAtRightEnd();
    void flyOffPlayer();
    void beginFall(u16 time);
    void updateFall();
    void turnOnRight();
    void beginPush(fx32 speed);
    void updatePush();
    void beginSquash();
    void movePlayerAlong(fx32 height);
    void speedUp();
    void setStandingBoxes();
};
CHECK_SIZEOF(Bowser, 0xD0C);

inline bool isSet(const Bowser::StateFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const Bowser::ActionFunction& function) { return *(const u32*)&function != 0; }
