#pragma once

#include "Entity/Process.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageProgress.hpp"
#include "Math/Math.hpp"
#include "Physics/Pendulum.hpp"
#include "Player/PlayerBase.hpp"

class Door;

// The pole at the end of a level: where the player goes from it.
class VictoryState {
public:
    Vec3 target;

    VictoryState();
    virtual ~VictoryState();
};
CHECK_SIZEOF(VictoryState, 0x14);

// A jump, as the argument of its state.
class JumpState {
public:
    fx32 force;                             // 0: as the player jumps on its own
    bool triggerSFX;
    bool noConsecutive;                     // a double jump only if it is fast and has just landed
    bool allowZeroForce;
    s8 variation;

    JumpState();
    JumpState(fx32 force, bool triggerSFX, bool noConsecutive, bool allowZeroForce, s8 variation);
    virtual ~JumpState();
};
CHECK_SIZEOF(JumpState, 0xC);

class SpinJumpState {
public:
    fx32 force;
    s16 spinForce;
    bool triggerSFX;

    SpinJumpState();
    SpinJumpState(fx32 force, s16 spinForce, bool triggerSFX);
    virtual ~SpinJumpState();
};
CHECK_SIZEOF(SpinJumpState, 0xC);

#define PLAYER_SHELL_VELOCITY FX32(2.75)    // sliding in the blue shell

// Mario or Luigi in a level.
class Player : public PlayerBase {
public:
    typedef bool (Player::*StateFunction)(void* arg);
    typedef void (Player::*MoveFunction)();
    typedef void (Player::*MetaFunction)();

    enum FrameMode {                        // where a new animation starts
        FRAME_RESTART,
        FRAME_CONTINUE,
        FRAME_CUSTOM
    };

    enum StateStep {                        // what a state is called for; from 1 on it runs
        STEP_END = -1,
        STEP_BEGIN = 0
    };

    enum PushDirection {                    // bits: where something solid moves it
        PUSHED_UP = 1,
        PUSHED_DOWN = 2,
        PUSHED_LEFT = 4,
        PUSHED_RIGHT = 8
    };

    enum { ENTRANCE_DAMAGE_COOLDOWN = 35 };                 // nothing hurts a player that has just come in

    enum PipeType { PIPE_DOWN, PIPE_RIGHT, PIPE_UP, PIPE_LEFT };
    enum PipeExit {                         // bits, the argument of the states that come out of a pipe
        PIPE_EXIT_CONNECTED = 1,            // it went through all of the pipe
        PIPE_EXIT_MINI = 2
    };
    enum DoorType { DOOR_STANDARD, DOOR_MINI, DOOR_BOSS };
    enum BumpOffender {                     // of two players that touch: who is above, or else how they stand
        OTHER_ON_RIGHT,
        OTHER_ON_LEFT,
        BUMP_MARIO,
        BUMP_LUIGI
    };

    enum PowerupScaleAnimType {
        SCALE_SMALL_TO_SUPER,
        SCALE_SUPER_TO_SMALL,
        SCALE_MINI_TO_SMALL,
        SCALE_SMALL_TO_MINI,
        SCALE_MINI_TO_SUPER,
        SCALE_SUPER_TO_MINI,
        SCALE_SUPER_TO_SUPER
    };

    enum PowerupSwitchStep {
        SWITCH_NONE,
        SWITCH_BEGINS,
        SWITCH_MEGA_SHRINKS,
        SWITCH_ENDS,
        SWITCH_MEGA_GROWS,
        SWITCH_SIZES,                       // it flickers between the old and the new size
        SWITCH_MEGA_REVERTS                 // no room: it shrinks again, and keeps the mushroom
    };

    struct AnimationSet {
        u32 fileID;
        u32 resAnimID;                      // in that file
        u32 flags;                          // FrameCtrl::Type
        u32 blendSteps;
        u32 headAnimID;                     // PlayerHeadAnimation
    };

    struct CharacterAnimation {
        u32 id;
        u32 fileID;
    };

    struct Animation {
        u32 id;
        fx32 speed;
    };

    struct CarryAnimation {
        u32 fileID;
        u32 id;
        u32 flags;                          // FrameCtrl::Type
    };

    struct SensorCollection {
        CollisionMgr::LineSensorH top;
        CollisionMgr::LineSensorH bottom;
        CollisionMgr::LineSensorV side;
        CollisionMgr::LineSensorV climb;
    };

    struct SensorTemplates {                // not in the order of SensorCollection
        CollisionMgr::LineSensorH bottom;
        CollisionMgr::LineSensorH top;
        CollisionMgr::LineSensorV side;
        CollisionMgr::LineSensorV climb;
    };

    struct SensorConfig {
        SensorTemplates tallSensors;
        SensorTemplates shortSensors;
        SensorTemplates ledgeSensors;       // while it hangs from one: its hands are at the position
        SensorTemplates waterSensors;
    };

    enum ShapeChange {                      // how the sensors get to a new size
        SHAPE_FAST,
        SHAPE_SLOW,                         // while the powerup changes
        SHAPE_AT_ONCE
    };

    struct PowerupParam {
        const Constants* constants;
        const SensorConfig* sensors;
        const FxRect* hitbox;
        s8 modelID;                         // PlayerModel::ModelState
        s8 textureID;
    };

    struct JumpCurveAccelTable {
        fx32 jumpGravity;
        fx32 jumpAscend;
        fx32 jumpPeak;
        fx32 fallPeak;
        fx32 swimAscend;
        fx32 swimPeak;
        fx32 swimDescend;
        fx32 spinJumpDescend;
        fx32 spinJumpAscend;
        fx32 unk24;
        fx32 unk28;
        fx32 unk2C;
        fx32 megaJumpGravity;
        fx32 megaJumpAscend;
        fx32 megaJumpPeak;
        fx32 megaFallPeak;
        fx32 unk40;
    };

    struct JumpCurveLimitTable {
        fx32 standard;
        fx32 unk04;
        fx32 wallSlide;
        fx32 groundPound;
        fx32 megaJump;
    };

    enum BumpKind {                         // by the way it is thrown
        BUMPED_BACKWARD,
        BUMPED_FORWARD,
        BUMPED_BACKWARD_ON_GROUND,
        BUMPED_FORWARD_ON_GROUND
    };

    // Arguments of states.
    struct ShootCannonArg {
        fx32 velocity;
        u32 straight;                       // the first straightFrames frames nothing pulls it down
        s16 angle;                          // 0 forward, 0x4000 up
        s16 direction;                      // negative: to the left
        s16 straightFrames;
    };

    struct BumpedArg {
        Vec2 velocity;
        s16 kind;                           // BumpKind
    };

    struct PlayerBumpArg {
        const Vec2* velocity;
        BOOL groundPounded;
    };

    struct FireworkParam {
        fx32 x;                             // from the upper left corner of the screen, upward
        fx32 y;
        s32 radius;                         // it is at most this many pixels away from there
    };

    Door* door;                             // drawn while it goes through; NULL in areas without one
    Door* bossDoor;
    const JumpCurveAccelTable* jumpCurveAccel;
    const JumpCurveLimitTable* jumpCurveLimit;
    SensorCollection sensors;
    ActiveCollider specialCollider;         // for attacks: slides, kicks, punches
    PendulumController pendulum;
    VictoryState victoryState;
    ProgressBarObject progressBarObject;
    Vec3s unk914;
    Vec3s unk920;
    Vec3 entrancePosition;
    Vec3 fenceCenter;                       // of the part of a fence that turns with it
    Vec3 externalForce;
    Vec2 hitboxPosition;
    Vec2 unk968;
    Vec2 connectedPipeStep;
    StateFunction mainState;
    StateFunction prevMainState;
    StateFunction transitionState;
    MoveFunction movementState;
    MetaFunction metaState;
    u32 modelFrameMode;                     // FrameMode
    u32 modelBlendFlag;
    s32 fenceRotation;                      // 0x8000: in front of the fence, and it looks at it; 0: behind it
    u32 headAnimID;
    s32 groundRemovedTimer;
    u32 pipeType;
    u32 prevAnimID;
    u32 sidesPushed;                        // PushDirection
    u32 bottomTileType;                     // TileType
    u32 lastBottomTileType;                 // TileType
    u32 unusedEmitter1;                     // the numbers of its particle effects
    u32 lavaFireEmitter;
    u32 unusedEmitter2;
    u32 unusedEmitter3;
    u32 smallElectricCircularSparksEmitter;
    u32 smallElectricStraightSparksEmitter;
    u32 smallElectricFlashingStarsEmitter;
    u32 smallElectricLightFlashEmitter;
    u32 electricCircularSparksEmitter;
    u32 electricStraightSparksEmitter;
    u32 electricFlashingStarsEmitter;
    u32 electricLightFlashEmitter;
    u32 unusedEmitter4;
    u32 starmanLightStarsEmitter;
    u32 starmanDenseStarsEmitter;
    u32 rightWallSlideSmokeEmitter;
    u32 leftWallSlideSmokeEmitter;
    u32 miniWindForceEmitter;
    u32 miniWindTwirlEmitter;
    u32 windForceEmitter;
    u32 windTwirlEmitter;
    u32 cannonSmokeEmitter;
    u32 rightSnowDustEmitter;
    u32 leftSnowDustEmitter;
    u32 rightSandDustEmitter;
    u32 leftSandDustEmitter;
    u32 miniWaterWalkDotsLeftEmitter;
    u32 miniWaterWalkSplashLeftEmitter;
    u32 miniWaterWalkDotsRightEmitter;
    u32 miniWaterWalkSplashRightEmitter;
    u32 leftSlipWalkDustEmitter;
    u32 leftSlipWalkStarsEmitter;
    u32 rightSlipWalkDustEmitter;
    u32 rightSlipWalkStarsEmitter;
    u32 rightSlipSkidDustEmitter;
    u32 rightSlipSkidStarsEmitter;
    u32 leftSlipSkidForceEmitter;
    u32 leftSlipSkidDustEmitter;
    u32 leftSlipSkidStarsEmitter;
    u32 rightSlipSkidForceEmitter;
    u32 slipSlideDustEmitter;
    u32 slipSlideStarsEmitter;
    u32 rightSmokeLeftEmitter;
    u32 rightSmokeRightEmitter;
    u32 leftSmokeLeftEmitter;
    u32 leftSmokeRightEmitter;
    u32 megaBubblesEmitter;
    u32 megaWindForceEmitter;
    u32 worldCannonSmokeEmitter;
    u32 leftWaterSurfaceSwimMegaSplashEmitter;
    u32 rightWaterSurfaceSwimMegaSplashEmitter;
    u32 leftWaterSurfaceSwimSplashEmitter;
    u32 rightWaterSurfaceSwimSplashEmitter;
    u32 leftMegaSlideSmokeEmitter;
    u32 rightMegaSlideSmokeEmitter;
    u32 megaRightHandLedgeDustEmitter;
    u32 megaLeftHandLedgeDustEmitter;
    u32 megaRightFootLedgeDustEmitter;
    u32 megaLeftFootLedgeDustEmitter;
    u32 ledgeDustEmitter;
    u32 oneUpStarsEmitters[3];
    u32 oneUpStarsSmallEmitters[3];
    fx32 modelAnimSpeed;
    fx32 powerupScaleStep;
    fx32 powerupTargetScale;
    fx32 perspectiveScale;
    fx32 unkAE8;
    fx32 fenceOffsetX;                      // from there
    fx32 fenceOffsetZ;
    fx32 unkAF4;
    fx32 modelWidth;
    fx32 modelHeight;
    fx32 stompScale;
    fx32 cannonDepth;
    fx32 spinBlockPosX;
    fx32 powerupScaleOffset;
    fx32 externalForceH;
    union {
        fx32 rotatedVelocityX;
        fx32 poleX;                         // of the pole it is on
        fx32 ropeVelocity;                  // up a swinging one
        fx32 rotationPivotX;                // the middle, in rotatedState
    };
    fx32 rotationPivotY;
    fx32 rotationOffsetX;                   // from there to its position, before it turned
    fx32 rotationOffsetY;
    fx32 pipeTargetX;
    fx32 pipeTargetY;
    u32 unkB2C;
    u32 unkB30;
    u32 unkB34;
    u32 unkB38;
    fx32 prevAnimSpeed;
    u32 unkB40;
    u32 unkB44;
    u32 ropeClimbResult;                    // PendulumController::ClimbResult
    u32 unkB4C;
    union {
        s16 ropeHeld;                       // bool: the end of the state has to let go of it
        s16 climbedType;                    // CollisionMgr::ClimbableType
        s16 strokePressed;                  // bool: another swimming stroke comes
        s16 buriedTimer;                    // until it is out of the snow; keys make it shorter
        s16 shockTimer;
        s16 slamAgain;                      // bool: the key was pressed again
        s16 initialAngle;
        s16 animDuration;
        s16 straightTimer;                  // out of a cannon
        s16 throwFrame;                     // of its animation: then it lets go
        s16 bumpKind;                       // BumpKind
        s16 pressedDownTimer;
        s16 fireDirection;
        s16 slideJumpTimer;                 // until then what slides doesn't fall off an edge
        s16 poundHangTimer;
        s16 spinSpeed;                      // of a spin jump, a frame
        s16 jumped;                         // it is in the air because of a jump
        s16 turnTimer;
        s16 firstRotationAngle;             // of rotatedState
        s16 standingTimer;
    };
    union {
        s16 ropeFlags;                      // Pendulum::Flag, 0 without one
        s16 surfaceJumpPressed;             // while it swims with something in its hands
        s16 cannonWallTimer;                // until then walls don't stop it
        s16 throwDirection;
        s16 unkB54;                         // states clear it; nothing reads that
        s16 poundGroundFrames;              // since a ground pound came down
        s16 edgeLanding;                    // of a jump: it stops there
        s16 turnedFrom;                     // direction
    };
    union {
        s16 ropeSwings;                     // bool: with the player on it; else it only leans
        s16 cannonLayerTimer;               // until then it is behind the tiles
        s16 unkB56;                         // jumps set it; nothing reads that
    };
    union {
        s16 ropePose;                       // an angle: which frame of the swinging animation
        s16 cannonStraight;
    };
    union {
        s16 unkB58;
        s16 cannonUpward;
    };
    s16 unkB5A;
    s16 unkB5C;
    s16 unkB5E;
    union {
        s16 transitStepTimer;
        s16 transitRotation;                // the angle it turns to
        s16 connectedPipeNodeID;
    };
    union {
        s16 connectedPipeLength;
        s16 shellIsHeard;                   // while it slides to the castle in it: with smoke, too
    };
    s16 unkB64;
    s16 unkB66;
    union {
        s16 transitionTimer;
        s16 transitDoorType;
        s16 comesBack;                      // bool: after it lost a life in Mario vs. Luigi, out of a pipe
        s16 deathArg;                       // bool: standardDeathTransitState got one; nothing reads it
    };
    union {
        s16 fireworksToSpawn;
        s16 cannonSmokeTimer;
        s16 unkB6A;                         // doors and pipes clear it; nothing reads that
    };
    s16 fireworkCount;
    s16 fireworkTimer;
    s16 pushTimer;                          // how long it has pushed against something, up to 60 frames
    u16 unkB72;
    u16 unkB74;
    s16 crouchTimer;                        // it would blink from 60 on, but nothing counts it up
    s16 unkB78;
    s16 rotationAngle;
    s16 stompTimer;
    s16 groundAngle;
    s16 groundPoundRotateTimer;
    s16 jumpDuration;
    s16 spinBlockAngle;
    s16 unkB86;
    s16 unkB88;
    s16 unkB8A;
    s16 ignoreDeformingTimer;               // until then mushrooms that bend don't hold it
    s16 spinJumpSpinForce;
    s16 waterStandTimer;                    // until then Mini Mario stands on water; after it he sinks
    s16 oneUpSparkleTimer[3];
    s16 lookAtRotation;
    u16 prevAnimFrame;
    u8 lastDirection;
    s8 modelID;
    s8 mainStateStep;                       // StateStep, then the state's own
    u8 hitsTiles;                           // bool
    s8 consecutiveJumps;                    // for the double and triple jump
    s8 jumpVariation;
    s8 doubleJumpVariation;                 // always 0
    u8 consecutiveJumpTimer;                // since it landed: until then a jump follows on the last one
    u8 unkBA4;
    u8 turnVerticalVelocityStep;
    s8 powerupSwitchStep;                   // PowerupSwitchStep
    s8 powerupSwitchTimer;
    u8 unkBA8;                              // 7 since it got its first powerup; nothing reads it
    s8 powerupScaleAnimType;                // PowerupScaleAnimType
    u8 unkBAA;
    u8 unkBAB;
    u8 unkBAC;
    s8 transitionStateStep;                 // the same
    bool holdingItemFlag;
    bool renderShell;
    u8 unusedIdleLock;                      // 1: idleState doesn't turn it; nothing sets it
    s8 stompState;
    u8 damageTileFlags;                     // DamageTileFlags
    s8 damageTileType;                      // DamageTileType
    u8 groundSteepness;
    u8 unkBB5;
    u8 textureID;
    u8 runKeyTimer;
    u8 pipeExitTimer;
    u8 unkBB9;
    u8 carryKeyTimer;
    u8 wallSlideLeftTimer;
    u8 wallSlideRightTimer;
    u8 poleGrabTimer;                       // until then it can't hold on to a pole again
    u8 jumpLockHorizontalTimer;
    u8 wallSlideLockTimer;                  // after a wall jump: until then it doesn't slide down another wall
    u8 megaParticlesTimer;
    bool forceShrinkMegaSound;
    u8 fireballImmunityTimer;               // after another player bumped into it
    s8 jumpFromLedge;                       // 1: jumps off a narrow ledge, not far
    s8 slideTimer;                          // until then a slide goes on without a slope
    u8 leftHeldTimer;                       // on the ground; it walks into a pipe when it has pushed for a while
    u8 rightHeldTimer;
    u8 pipeLockTimer;                       // since it can move on its own: until then it doesn't go into a pipe
    u8 groundPoundTimer;
    bool groundPoundFlag;
    u8 waterBrakeTimer;                     // since it got into water: it is braked down to how fast it can swim
    bool lookAtActive;

    Player();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Player();
    virtual void setX(fx32 x);
    virtual void moveX(fx32 offset);
    virtual bool doJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);
    virtual bool doJumpEx(fx32 force, u16 duration, u8 lockHorizontalDuration, bool playSFX, bool noConsecutive, s8 variation);
    virtual bool doSpinJump(fx32 force);
    virtual bool doBounceWhirl();
    virtual bool doTornadoWhirl();
    virtual bool dealDamage(StageActor& actor, fx32 velocityX, fx32 velocityY, PlayerDamageType type);
    virtual bool tryCrouch();
    virtual bool tryBump(const Vec2& velocity);
    virtual bool tryPlayerBump(const Vec2& velocity);
    virtual bool doPlayerBump(const Vec2& velocity, bool groundPounded);
    virtual bool doBump(const Vec2& velocity);
    virtual bool carry(StageActor& actor);
    virtual bool hangMiniToCeiling(StageActor& actor);
    virtual bool dropMiniFromCeiling();
    virtual bool hangToCeiling(StageActor& actor);
    virtual bool dropFromCeiling();
    virtual bool waitInCannon(StageActor& cannon, const Vec3& position, s16 angleX, s16 angleY);
    virtual bool shootFromCannon(StageActor& cannon, fx32 velocity, s16 angle, s16 direction, u32 worldCannon,
                                 u32 straight, s16 straightFrames);
    virtual bool grabPendulum();
    virtual bool isNotClimbing();
    virtual bool trySlide();
    virtual void updateCollision(bool damagePlayer);
    virtual void updatePosition(const Vec3& position, s16 rotationY, u8 direction);
    virtual bool stomp();
    virtual bool tryEnterTransition(bool visible);
    virtual bool leaveTransition();
    virtual void setPerspectiveTransform(fx32 scale, const Vec3s& rotation, const Vec3& position);
    virtual s32 doTurntableTurnTransition(fx32 x);
    virtual s32 doTurntableTransition();
    virtual void doVictoryTransition(u32 playerID);
    virtual void setVictoryTarget(fx32 x, fx32 y, fx32 z);
    virtual Vec3 getHandsPosition();
    virtual void doWarpZoneTransition();
    virtual void doDoorTransition(const Vec3& doorPosition);
    virtual void setSpinBlock(fx32 positionX, s16 angle);
    virtual bool getDoorTrigger();
    virtual bool getCannonTrigger();
    virtual void enterCannon(const Vec3& cannonPosition);
    virtual void leaveCannon(const Vec3& cannonPosition);
    virtual void enterPipeDown(const Vec3& pipePosition);
    virtual bool doLightningShock();
    virtual bool paralyze();
    virtual void setJumpTables(u8 higherJump);
    virtual bool bury();
    virtual bool trySwitchPowerupDirect(PowerupState powerup);
    virtual Vec3 getTopSensorPosition();
    virtual void onOneUpCollected();

    bool isInFrontOfFence() const { return fenceRotation == 0x8000; }
    bool isBehindFence() const { return fenceRotation == 0; }

    // Drawing and sounds.
    void renderModel(bool skip);
    void renderModel();
    void playJumpSFX();
    bool updateCarryPartialAnimation();

    // A frame.
    void resetVisibility() { visibleFlag = !(subActionFlag & SUB_ACTION_INVISIBLE); }
    void updateLookAtHeadRotation();
    void turnHead(s16 angle);                       // up or down, a step towards it
    void updateActionTimers();
    void updateStompAnimation();

    // What flies off.
    void updateMegaParticles();
    void updateStarParticles();
    void spawnHandSmokeParticles();
    void spawnFireworkParticles(const Vec3& position);
    void spawnQuicksandParticles();
    void spawnMegaGrowParticles();
    void spawnDrillSpinWhirlParticles();
    void updateDrillSpinParticles();
    void spawnSpinJumpStarParticles();
    void updateWallSlideParticles(const Vec3& position, u8 direction);
    void spawnWallJumpParticles(const Vec3& position, u8 direction);
    void spawnFenceHitParticles(const Vec3& position);
    void updateWaterWalkingParticlesRight();
    void updateWaterWalkingParticlesLeft();
    void updateWaterWalkingParticles();
    void updateWalkParticles();
    bool isStepping();
    void updateElectrocutionParticles();
    void updateLavaFireParticles();
    void emptyBumpFunc();
    void updateLiquidParticles();
    void emptyTransitFunc();
    void trySpawnMegaWaterLandParticles();
    void spawnMegaWaterLandParticles();
    void trySpawnWaterLandParticles();
    void spawnWaterLandParticles();
    void spawnGroundPoundLandParticles();
    void spawnTripleJumpLandParticles();
    void spawnMegaLandParticles();
    void updateMegaSlideParticles();
    void updateSlipperySlideParticles();
    void updateSlipperySkidParticles();
    void updateSmokeParticles();
    void updateOneUpParticles();

    bool updatePowerupTimers();
    void updateFenceSlamCollider();
    void updateSpecialCollider();
    void updatePhysicsLayer();
    bool updateTimesUpTransitions();
    void updateFirstLiquidCollision();
    void reset();
    void updateLayerPosition();
    void tryUpdateLayerPosition();

    // States: the main one is what the player does; movement and meta run with it.
    void resetUnusedAngles();                       // unk914 and unk920

    void updateMetaState();
    void setMetaState(MetaFunction function);
    void updateMovementState();
    void setMovementState(MoveFunction function);
    bool updateMainState(void* arg);
    bool switchMainState(StateFunction function, void* arg);
    bool applyTileDamage();
    void updateMainLogic();

    // Something solid pushes it and there is no room left at this side: Mega Mario loses his power, others are hurt.
    // True when that happened. The mega ones do nothing to the others.
    bool crushRightWall();
    bool crushMegaRightWall();
    bool crushLeftWall();
    bool crushMegaLeftWall();
    bool crushGround();
    bool crushMegaGround();
    bool crushCeiling();
    bool crushMegaCeiling();
    void disableMegaPower();
    bool tryDisableMegaPower();

    // On the ground; these are true when it went on to another state.
    bool trySlideOnStairs();                        // collapsed ones
    bool tryGroundStates();
    bool tryCrouchState(bool crouched);             // or a slide; crouched: it is down already
    bool tryJumpState();                            // or a swimming one
    bool tryKeyJump();
    bool tryFireState();
    bool trySwimState();
    bool tryClimbStates();                          // or a pole; also true while it climbs already
    bool tryWallStates();                           // slides down a wall or jumps off it
    bool tryPushState();
    bool isPushingWall() const;                     // something solid that pushes back
    bool isAtLeftEnd() const { return velH <= 0 && environmentFlag & ENVIRONMENT_LEFT_END; }

    // What others ask of it.
    bool isSwitchingPowerup() const { return powerupSwitchStep != 0; }
    bool canEnterTransition() const;
    bool isFree() const;                            // nothing holds it: it can be made to jump
    void stopOnTurntable();
    bool canAccessPipe() const;
    bool tryEnterBossTransition(bool visible);
    bool trySwim();
    void updatePhysics();
    void updateSurfaceRotation();
    void tryUpdateCollision(bool canAttach);
    void applyHorizontalExternalForce();
    void updateLiquidCollision();
    void checkPitDeath();                           // below the view

    void setMiniWaterWalk();
    void endDeathTransition();
    void winMatch();                                // Mario vs. Luigi, for ov052; the other one has lost it
    void grabFlagpole(const Vec3& position);
    bool doBossBump(const Vec2& velocity);
    bool damage(StageActor* actor, fx32 velocityX, fx32 velocityY, PlayerDamageType type);      // actor: may be NULL
    void tryReleaseHeldActor();
    void releaseHeldActor();
    void onEntityBump(StageActor* actor, fx32 velocityX, fx32 velocityY);
    void losePowerup();
    void releaseHorizontalKeys();
    bool trySpinBlockJump();
    bool trySpinJump(const SpinJumpState& jump);

    bool tryJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);
    void updateCannonTransform(const Vec3& position, s16 angleX, s16 angleY);

    // Speed.
    s32 smoothRotationY(s16 target, s16 divisor);           // returns what is left
    void updateGravityAcceleration();
    void updateSwimGravity();
    void updateJumpGravity();
    void updateJumpFallGravity();
    void updateShortJumpGravity();
    void updateTallJumpGravity();
    void updateBouncyBricksJumpGravity();
    void updateSpinJumpGravity();
    void updateVerticalVelocityLimit();
    void updateHorizontalMovement();
    void updateHorizontalVelocityLimit();
    void limitHorizontalVelocity(fx32 target);
    void updateQuicksandHorizontalVelocity();

    // Movement states: the speed the player wants to have.
    void groundPoundMovement();
    void crouchMovement();
    void ledgeMovement();
    void normalMovement();

    fx32 getWalkMaxVelocity() const;
    void setWalkTarget(fx32 speed, u32 side);       // slopes make it slower or faster
    void setRunTarget(fx32 speed, u32 side);
    void limitToTarget();                           // no faster than that, if it goes the same way
    void limitBothVelocities(fx32 limit);
    bool isTurning() const { return ((velH ^ targetVelH) & 0x80000000) != 0; }      // they have different signs

    // How fast it gets there.
    void updateHorizontalAcceleration();
    void updateAirAcceleration();
    void updateSlipperyAcceleration();
    void updateGroundAcceleration();
    void updateSkidAcceleration();
    void updateSlopeAcceleration(bool walking);
    void updateFlatAcceleration();

    // The same with ACTION_UNUSED_RUN.
    void unusedRunUpdateMovement();
    void unusedRunUpdateAcceleration();
    void unusedRunUpdateVelocity();
    s16 unusedRunGetAngle() const;

    // Its shape.
    void updateVelocity();                          // and by it the position
    void approachTargetVelocity(fx32 step);         // no change in the way it goes counts more than this
    void setupCollisionMgr(ShapeChange change);
    static Vec3 getCenterOffset(s8 powerup);        // standing
    void setHitbox(const FxRect& hitbox);
    void setCollisionLayer(u8 layer);               // CollisionLayer
    void setupColliderPowerup();
    void fetchPowerupParams();
    void setVerticalVelocity(fx32 velocity);
    void setHorizontalVelocity(fx32 velocity);
    bool adjustPosition();

    // Touching the other player. overlap: how far this one has to go to get out of it. The bool ones are false when the
    // two only push each other.
    static BumpOffender findBumpOffender(const Player& mario, const Player& luigi);
    void stompPlayer(Player& other, s32 side, fx32 height, const Player& luigi);         // side: 1 throws the other right, -1 left
    static void pushPlayers(Player& left, Player& right);
    bool touchPlayer(Player& other, const fx32& overlap);           // by powerup, one of the next three
    bool touchPlayerNormal(Player& other, const fx32& overlap);
    bool touchPlayerMini(Player& other, const fx32& overlap);
    bool touchPlayerMega(Player& other, const fx32& overlap);
    bool touchPlayerStarman(Player& other, const fx32& overlap);    // when one of them is invincible
    void hitWithShell(Player& other);                               // while it slides in it
    void getKicked(Player& other, const fx32& overlap);             // if this one sits in its shell
    void kickPlayer(Player& other, const fx32& overlap);            // if the other one does
    void getShellStomped(Player& other, const fx32& overlap);
    void stompPlayerShell(Player& other, const fx32& overlap);
    void bumpAgainst(const fx32& overlap, u32 groundPounded);       // away from this one; overlap is this one's
    void bumpAlong(const fx32& overlap, u32 groundPounded);         // the way the overlap says
    void bumpApart(Player& other, const fx32& overlap);
    void bumpUp(const fx32& velocityX, u32 groundPounded, u32 particles);
    void bounceOffPlayer(const fx32* height);                       // height: how deep it is in the other; NULL: not
    bool jumpOffPlayer(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);   // or in its shell
    bool kickShell(fx32 velocity, u32 stomped);                     // it slides; stomped: or stops. False without one
    static void spawnBumpParticles(const Vec3& position);
    bool isInShell() const;

    void setSpecialColliderCallback();
    static void specialActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    bool checkGroundpoundBump();

    // Steps of swimState.
    void beginSwimWait(bool doBlend);
    void beginPaddle(bool doBlend);
    void beginSwim(bool doBlend);                   // while the key stays held
    void beginPaddleEnd();
    void beginSwimCarrying();
    void updateSwimSplash();                        // at the surface
    bool scanMegaSwimCeiling() const;               // no room to stand for Mega Mario

    // Steps of slideState.
    bool updateSlide();                             // inline; true when it jumped or fell
    void beginSlideEnd();
    void endSlide(u32 blend);                       // it goes on with idleState, or turns around first
    bool canEndSlide() const;                       // with the keys

    void playDeathMusic(s32 seqID) const;           // only for the player at this console

    // On fences and vines. A part of some fences turns around when the player hits it.
    void playClimbSFX();
    void playClimbStepSFX(CollisionMgr::ClimbableType type);
    void setClimbingFlag();                         // PHYSICS_CLIMBING, but not for Mini Mario
    void setFenceTurnAnimation();
    bool touchTurningFence();                       // true once it turns with it
    bool holdTurningFence(const Vec3& center);
    void rotateWithFence(s16 rotation, fx32 scale, fx32 offsetY);
    void setPerspectivePosition(s16 rotation, fx32 scale, const Vec3& position);
    void endFenceTurn(s16 rotation);                // on the other side now

    // Carrying.
    bool tryThrow();                                // with the keys, or because it can't go on
    void startCarrying(StageActor& actor, bool locked);     // locked: until something else ends it
    void updateCarriedPosition();                   // of the player, by the one that carries it
    void endCarrying();                             // back to what it does without anything
    bool idleState(void* arg);                      // u32: whether to blend into its animation

    // Main states: what holds the player.
    bool poleState(void* arg);                      // on a pole or a rope that hangs still
    bool pendulumState(void* arg);                  // on one that swings
    bool monkeyBarsState(void* arg);                // hand over hand along a rope
    bool leavePipeCannonState(void* arg);           // not used
    bool enterPipeCannonState(void* arg);
    bool shootCannonState(void* arg);               // ShootCannonArg: it flies out of a cannon; NULL for a pipe cannon
    bool waitCannonState(void* arg);
    bool hangState(void* arg);                      // from something above
    bool hangMiniState(void* arg);
    bool pushState(void* arg);
    bool fenceSlamState(void* arg);
    bool fenceTurnState(void* arg);                 // with a part of the fence, to its other side
    bool climbState(void* arg);                     // on fences and vines

    // Steps of poleState.
    bool turnOnPole();                              // around it, to the other side; true when it is there
    void beginPoleGrab();
    void updatePoleGrab();
    void beginPoleWait();
    void updatePoleWait();
    void beginPoleClimb();
    void updatePoleClimb();
    void beginPoleSlide();
    void updatePoleSlide();

    // Steps of pendulumState.
    bool turnOnRope();
    void playRopeClimbSFX();
    void beginRopeGrab();
    void updateRopeGrab();
    void beginRopeWait();
    bool updateRopeWait();                          // true when it got off onto the ground
    void beginRopeClimb();
    void updateRopeClimb();
    void beginRopeDescend();
    bool updateRopeDescend();                       // false

    // Steps of monkeyBarsState. keys: the horizontal ones that are held.
    void moveOnMonkeyBars();
    void beginMonkeyGrab();
    void updateMonkeyGrab(u32 keys);
    void beginMonkeyWaitRight();                    // it hangs by this hand
    void updateMonkeyWaitRight(u32 keys);
    void beginMonkeyWaitLeft();
    void updateMonkeyWaitLeft(u32 keys);
    void beginMonkeyRightToLeft();
    void updateMonkeyRightToLeft(u32 keys);
    void beginMonkeyLeftToRight();
    void updateMonkeyLeftToRight(u32 keys);

    // Main states: moving around.
    bool jumpState(void* arg);                      // JumpState; NULL: it falls
    bool spinJumpState(void* arg);
    bool turnState(void* arg);                      // it skids
    bool crouchState(void* arg);                    // bool: it is down already
    bool groundPoundState(void* arg);
    bool shellState(void* arg);                     // slides in its blue shell
    bool wallSlideState(void* arg);
    bool wallJumpState(void* arg);
    bool fireState(void* arg);                      // throws a fireball
    bool bounceWhirlState(void* arg);               // turns with what spins it: spinState
    bool tornadoWhirlState(void* arg);              // the same, and flies out at the end
    bool rotatedState(void* arg);                   // around its middle, by rotationAngle, until that is 0
    bool pressedDownState(void* arg);               // something made it crouch, for a moment
    bool bumpedState(void* arg);                    // Vec2: the velocity
    bool playerBumpState(void* arg);                // PlayerBumpArg
    bool entityBumpState(void* arg);                // BumpedArg
    bool ledgeState(void* arg);                     // walks along a narrow ledge
    bool ledgeHangState(void* arg);                 // from one; not NULL: jumps to it

    // Main states: water, carrying, sliding.
    bool swimState(void* arg);                      // u32, for the first stroke
    bool throwState(void* arg);
    bool pickUpSwimmingState(void* arg);
    bool pickUpState(void* arg);
    bool slideState(void* arg);

    // Main states: it can't do anything.
    bool buriedDamageState(void* arg);
    bool buriedState(void* arg);                    // in snow
    bool paralyzedState(void* arg);
    bool lightningShockState(void* arg);
    bool electrocutedState(void* arg);

    // Parts of idleState: it stands or walks.
    bool beginIdle(u32 blend);                      // or turns: when it still goes somewhere else
    void startIdling(bool doBlend);
    void beginStanding();
    void updateStanding();
    void beginWalk();
    bool updateWalk();                              // true when it went on to another state
    void updateUnusedIdle();
    void updateIdleAnimation();                     // with the sounds of walking on a rope

    bool turnToDirection(bool ignorePowerup);       // true once it looks there; each powerup has its own angle
    bool updateRotation(bool ignorePowerup);        // the same, but on a spin block it turns with that
    void rotateWithSpinBlock();
    void endTurn();

    // Jumping.
    fx32 beginJump();                               // returns the velocity
    fx32 getJumpVelocity() const;                   // by its speed, its powerup and the ground
    fx32 getStompVelocity() const;                  // upward, from the other player's head
    void startJumpState(const JumpState* jump);     // NULL: as the player jumps on its own
    void restartJump(const JumpState* jump);        // jumps again without having left the state
    void beginFall();
    void setJumpVariation(bool noConsecutive, s8 variation);    // negative: as it is
    void countConsecutiveJump();
    void startJumpAnimation(bool playSFX);
    void updateJumpAnimation();                     // from jumping to falling
    void applyJumpExternalForce();                  // what carried it goes on in the jump
    void faceJumpDirection();
    void turnInAir();
    void jump(const JumpState* jump, s8 variation);         // inline, as the next three; variation is for NULL
    bool canJumpConsecutively() const;
    u32 getFallAnimation() const;
    void landSpinJump();
    bool updateJump();                              // these four: true when it went on to another state
    bool updateJumpLanding();
    bool tryLandingJump();                          // a key was pressed as it touched the ground
    bool tryAirAction();                            // a rope to hold on to, or a ground pound
    void beginSpinJump(const SpinJumpState* jump);
    void shellJump();
    bool tryFireJump();                             // while it throws a fireball

    // Crouching, and sliding in the shell.
    bool tryCrouchSlide();
    bool crouchJump();                              // true when it swims instead
    void standUp();
    TileType scanCrouchedCeiling() const;           // nothing looks at what it finds
    void leaveShell();
    void setShellTargetSpeed();                     // on the ground: by its slope
    fx32 getShellSlopeSpeed() const;
    fx32 getSlideSpeed(u8 direction) const;         // on its back; downhill, whatever the direction

    // The steps of a ground pound.
    void beginGroundPoundRoll();
    void beginGroundPoundHang();
    void beginGroundPoundFall();
    bool landGroundPound();                         // false
    void setGroundPoundLandAnimation();
    void updateGroundPoundPreLand();                // PHYSICS_GROUND_POUND_PRE_LAND
    void slideFromGroundPound(fx32 speed);          // inline

    // Bumped into something: until it lies there and gets up.
    void beginBumpAnimation();                      // by bumpKind
    void updateBumpFlight();                        // both are inline
    void updateBump();

    // On narrow ledges.
    void spawnLedgeHandDust();                      // inline
    void updateLedgeWalkAnimation();
    void updateLedgeHangAnimation();
    void updateShuffleSFX();

    void transitBeginIdlePose(bool doBlend);
    void updateCommonAnimations(bool doBlend, bool idle);
    void beginIdleAnimation(bool doBlend, fx32 speed);
    void switchMegaAnimation(bool doBlend, fx32 speed);
    void switchMegaWalkAnimation(fx32 speed);
    bool isWalkKeyHeld() const;                     // these are inline
    bool isAgainstConveyor() const;
    void playWalkAnimation(u32 id, bool doBlend, fx32 speed);
    fx32 getMegaWalkAnimationSpeed(fx32 speed) const;       // on land
    fx32 getWalkAnimationSpeed(fx32 speed) const;
    fx32 getCutsceneWalkAnimationSpeed(fx32 speed) const;
    bool updateCutsceneGround();                            // true on the ground; and what kind it is
    void stopMoving();
    void updateGoalCap();

    // Steps of the cutscenes. The bool ones are true when the step is over.
    void cutsceneBeginStanding(u32 animation, bool doBlend);        // inline; in the air it falls first
    bool bossWalkToSwitch();
    bool bossUpdateChasePeach();
    void bossBeginChasePeach();
    void bossUpdateDash();
    void bossBeginReactPeach();
    void bossBeginStarePeach();
    void bossBeginCallPeach();
    bool deathUpdateFlight();
    void deathBeginFlight(bool burning);
    bool deathPoseCompleted();
    void deathBeginDeadPose();
    bool transitUpdateConnectedPipe(unsigned short& targetDirection);
    void transitBeginConnectedPipe();
    void stepToPipeNode(const StagePathNode& node);                 // inline
    bool transitAdjustPipePositionY(fx32 step, fx32 target);
    bool transitAdjustPipePositionX(fx32 step, fx32 target);
    bool transitAdjustPipePositionX(fx32 step);
    bool cutsceneUpdateWalk(bool shellSlide);
    void cutsceneBeginWalk(bool shellSlide);
    void cutsceneSetWalkAnimation(bool shellSlide);
    bool bossPeachKissedCompleted();
    void bossBeginPeachKissed();
    bool bossPeachKissCompleted();
    void bossBeginPeachKiss();
    bool bossUpdateRemoveCap();
    void bossBeginRemoveCap();
    void bossBeginWaitPeach();
    void bowserJrBeginVictoryPose();
    void bossBeginVictoryPose();
    bool goalMegaClearCompleted();
    void goalBeginMegaClear();
    bool goalUpdateRemoveCap();
    bool goalUpdatePutCap();
    void goalBeginRemoveCap();
    void goalFaceCamera();
    bool goalJumpLandCompleted();
    void goalBeginJumpLand();
    bool cutsceneUpdateJump();
    void goalBeginPoleJump();
    bool transitStepCompleted();
    bool goalPoleTurn();
    void goalBeginPoleWait();
    bool goalPoleSlideCompleted();
    void goalBeginPoleSlide();
    bool goalPoleGrabCompleted();
    void goalBeginPoleGrab();
    void cutsceneBeginIdlePose();
    bool transitUpdateJump(bool touchGround);
    void transitSpawnJump();
    void transitJump(fx32 velocity);
    bool unusedVictoryUpdateJump();
    void unusedVictoryBeginJump();
    bool transitTurn();
    void unusedVictoryBeginTurn();
    bool unusedVictoryWalk();
    void beginUnusedVictoryTransition();
    void updateStepParticles();

    // Transitions: what the player does on its own.
    bool areaTransitState(void* arg);
    bool viewTransitState(void* arg);               // arg not NULL: comesBack
    static void purgeInactiveActors();
    void beginEntranceTransition(EntranceType type);
    void transitEntranceSpawn(EntranceType type);
    void beginEntrancePose(EntranceType type);
    void transitEntranceWarp(EntranceType type);
    bool pitDeathTransitState(void* arg);
    bool poisonDeathTransitState(void* arg);
    bool lavaDeathTransitState(void* arg);
    bool standardDeathTransitState(void* arg);
    void beginDeathTransition();
    void updateDeathFlight();                       // inline
    bool unusedVictoryTransitState(void* arg);
    bool turntableTransitState(void* arg);
    bool turntableTurnTransitState(void* arg);              // it turns to its direction, too
    bool shootWorldCannonTransitState(void* arg);
    bool inactiveTransitState(void* arg);
    bool bossVictoryTransitState(void* arg);
    bool bossDefeatTransitState(void* arg);
    bool bossCutsceneTransitState(void* arg);
    bool cutsceneTransitState(void* arg);
    bool bowserJrVictoryTransitState(void* arg);
    bool versusDummyTransitState(void* arg);
    bool versusCompleteTransitState(void* arg);
    bool versusTimesUpTransitState(void* arg);
    bool flagpoleWaitTransitState(void* arg);
    bool flagpoleTransitState(void* arg);
    void goalMegaClear();
    void goalSpawnFireworks();
    u32 playGoalFanfare();
    bool vineTransitState(void* arg);
    void beginVineTransition();
    bool jumpTransitState(void* arg);
    void beginJumpTransition();
    bool warpZoneTransitState(void* arg);
    bool vsPipeTransitState(void* arg);
    void beginVSPipeTransition();
    bool exitDoorTransitState(void* arg);
    void beginExitBossDoorTransition();
    void beginExitMiniDoorTransition();
    void beginExitStandardDoorTransition();
    void beginExitDoorTransition();
    bool enterDoorTransitState(void* arg);
    void enterDoorClose();
    void enterDoorWalk();
    void enterDoorOpen();
    void beginEnterDoorTransition(DoorType door);
    // The first eight are inline.
    void beginPipeWalk();
    void beginSidePipe();
    void beginVerticalPipe();
    void beginCrawl();
    void updateCrawl();
    void beginPipeExit(u32 kind, fx32 distanceX, fx32 distanceY);   // kind: PipeExit
    void startPipeExit();
    void endPipeExit();
    bool exitPipeRightTransitState(void* arg);
    void beginExitPipeRightTransition();
    bool crawlPipeLeftTransitState(void* arg);
    bool enterPipeLeftTransitState(void* arg);
    bool exitPipeLeftTransitState(void* arg);
    void beginExitPipeLeftTransition();
    bool crawlPipeRightTransitState(void* arg);
    bool enterPipeRightTransitState(void* arg);
    bool exitPipeDownTransitState(void* arg);
    void beginExitPipeDownTransition();
    bool crawlPipeUpTransitState(void* arg);
    bool enterPipeUpTransitState(void* arg);
    bool exitPipeUpTransitState(void* arg);
    void beginExitPipeUpTransition();
    bool crawlPipeDownTransitState(void* arg);
    bool enterPipeDownTransitState(void* arg);
    void transitPipeExit(PipeType type);
    // The first three are inline.
    void countHorizontalKeys();
    bool tryTransitPipe(StateFunction enter, StateFunction crawl);
    bool tryTransitDoor();
    bool defaultTransitState(void* arg);
    void transitMegaShrink();
    bool tryTransitVersusDummy();
    bool tryTransitVersusComplete();
    bool updateTransitionState(void* arg);
    bool switchTransitionState(StateFunction function, void* arg);
    void transitIdle(u32 doBlend);          // inline; it stands still

    void endVineTransition();
    void endJumpTransition();
    void spawnFalling();
    void spawnDefault();
    void updateTransitCollision();
    void signalFlagpoleWait();
    void transitFlagpoleWait();
    void transitVictory();
    void transitTurntable();
    void transitTurntableTurn();
    void transitWorldCannon(const ShootCannonArg* arg);
    void tryLeaveTransition();
    void enterTransition(bool visible);

    void beginBossDefeatCutscene();
    void endCutscene();
    void beginCutscene(bool castleBoss);

    // Coming into a level, by EntranceType.
    void spawnVine();
    void spawnJumping();
    void spawnVSPipe();
    void spawnDoor15();
    void spawnDoor14();
    void spawnDoor();
    void spawnMiniPipeRight();
    void spawnMiniPipeLeft();
    void spawnMiniPipeDown();
    void spawnMiniPipeUp();
    void spawnPipeRight();
    void spawnPipeLeft();
    void spawnPipeDown();
    void spawnPipeUp();

    // Powerups.
    void switchPowerupDirect(PowerupState powerup);
    bool updatePowerupState();
    bool updateMegaRevert();
    void revertMegaGrowing(fx32 animationFrame);
    bool updatePowerupSwitch();
    void preparePowerupSwitch();
    u32 updatePowerupScaleAnimation();
    bool updateMegaGrowing();
    void growToMega();
    bool updatePowerupApplied();
    bool updateMegaShrinking();
    void megaShrunk();
    void switchFromMega();
    bool isMegaBlocked() const;             // inline; no room to grow
    void applyModelScale();                 // inline
    bool updatePowerupGain();
    void disableTransitParticles();
    void powerupApplied();
    void switchBodyAnimations(u32 sourceModel, u32 targetModel);
    void switchPowerupModel();
    void playPowerupSound();

    // Animations.
    void setHeadAnimation(u32 id);
    bool isBodyAnimationPassing(s16 frame) const;
    fx32 getBodyAnimationSpeed() const;
    void setBodyAnimationSpeed(fx32 speed);
    u16 getBodyAnimationFrame() const;
    void setBodyAnimationFrame(u16 frame);
    bool isBodyAnimationCompleted() const;
    void updateAnimation();
    void continueAnimation(u32 id, fx32 speed);     // blends into it, unless it is the one already
    void setupCarryPartialAnimation(bool throwing);
    void setCapAnimation();
    void setAnimation(u32 id, bool doBlend, FrameMode frameMode, fx32 speed, u16 frame);

    static const u8 bumpedAnimationIDs[4];                  // by BumpKind
    static const u8 bumpFallFrames[4];                      // of them, until it lies on the ground
    static const s16 turnEndRotationY[2];                   // by direction
    static u32 fallAnimations[7];                           // these two by jumpVariation
    static u32 jumpEndAnimations[7];
    static u32 doubleJumpEndAnimations[5];
    static u32* landAnimations[3];                          // by consecutiveJumps
    static const u32 characterAnimFileIDs[2];

    // By CollisionMgr::Steepness. The stop ones without a direction held.
    static const fx32 uphillStopAccelerations[CollisionMgr::STEEPNESS_COUNT];
    static const fx32 uphillAccelerations[CollisionMgr::STEEPNESS_COUNT];
    static const fx32 downhillStopAccelerations[CollisionMgr::STEEPNESS_COUNT];
    static const fx32 downhillAccelerations[CollisionMgr::STEEPNESS_COUNT];

    static const u32 wallJumpCollisionFlags[2];             // CollisionFlag, by direction
    static const fx32 quicksandVelocitiesX[2];
    static const s32 bumpUnitDirections[4];
    static const s16 entranceSpawnInvincibleCooldown[22];   // by EntranceType
    static const fx32 starRollSideSensorSizes[6][2];
    static const fx32 ledgeWalkAnimSpeeds[32];
    static const fx32 ledgeGrabAnimSpeeds[32];
    static const fx32 powerupShrinkAnimationHeights[7][7];  // both by PowerupScaleAnimType
    static const fx32 powerupShrinkAnimationOffsets[7][7];  // while it hangs from monkey bars
    static const u32 liquidWaveLevels[8];
    static const JumpCurveLimitTable jumpCurveLimitTables[2];
    static const JumpCurveAccelTable jumpCurveAccelTables[2];

    // By character.
    static const CharacterAnimation idleAnimations[2];
    static const CharacterAnimation walkAnimations[2];
    static const CharacterAnimation runAnimations[2];
    static const CharacterAnimation smallLandAnimations[2];
    static const Animation jumpVariationAnimations[7];
    static const CarryAnimation carryAnimations[2];
    static AnimationSet animationSets[];                    // by PlayerAnimation

    // By powerup.
    static const PowerupParam powerupParams[7];
    static const fx32 rollSensorTops[6];                    // of the top sensor, while it turns over in a jump
    static const SensorConfig sensorsMini;
    static const SensorConfig sensorsSmall;
    static const SensorConfig sensorsSuper;
    static const SensorConfig sensorsMega;
    static const FxRect hitboxMini;
    static const FxRect hitboxSmall;
    static const FxRect hitboxSuper;
    static const FxRect hitboxMega;
    static const FxRect fenceSlamHitbox;
    static const u16 climbStepFrames[2][2];                 // of the climbing animations, by ClimbableType
    static const FxRect slidingHitboxes[2];
    static const AcConfig acConfig;
    static const AcConfig specialAcConfig;

    // Sounds, by character.
    static const u32 switchMegaSFXs[2];
    static const u32 spinJumpSFXs[2];
    static const u32 cannonSFXs[2];
    static const u32 grabRopeSFXs[2];
    static const u32 buriedSFXs[2];
    static const u32 electrocutedSFXs[2];
    static const u32 holdLedgeSFXs[2];
    static const u32 tripleJumpSFXs[2];
    static const u32 climbLedgeSFXs[2];
    static const u32 jumpLedgeSFXs[2];
    static const u32 unbalancedRopeSFXs[2];
    static const u32 winSFXs[2];
    static const u32 lavaDamageSFXs[2];
    static const u32 throwSFXs[2][2];
    static const u32 doubleJumpSFXs[2][2];
    static const u32 wallJumpSFXs[2][3];
    static const u32 jumpSFXs[8];

    // By how many fireworks there are at the end of a level.
    static const FireworkParam fireworkSet1[1];
    static const FireworkParam fireworkSet2[2];
    static const FireworkParam fireworkSet3[3];
    static const FireworkParam fireworkSet4[4];
    static const FireworkParam fireworkSet5[5];
    static const FireworkParam fireworkSet6[6];
    static const FireworkParam fireworkSet7[7];
    static const FireworkParam fireworkSet8[8];
    static const FireworkParam fireworkSet9[9];
    static const u32 fireworkParticleIDs[3][5];

    static const fx32 megaStarOffsetsX[16];                 // where the stars around Mega Mario come up, one after the other
    static const fx32 megaStarOffsetsY[16];
    static Vec3 renderPosition;                             // where and how large it is drawn
    static Vec3 renderScale;

    static Object* construct();
    static const ActorProfile profile;
    static Vec2 attachedHitboxSize;                         // half of it, before modelScale
    static fx32 bumpHeight;                                 // how deep both players are in each other
    static fx32 bumpSideHeight;                             // deeper than this they stand side by side
    static Vec3 bumpPosition;
    static BumpOffender bumpOffender;                       // who ground pounded the other player
};
CHECK_SIZEOF(Player, 0xBCC);

inline bool isSet(const Player::StateFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const Player::MetaFunction& function) { return *(const u32*)&function != 0; }

inline bool Player::isFree() const
{
    switch (constrainedMovement) {
    case CONSTRAINED_SHOCKED:
    case CONSTRAINED_DAMAGED:
    case CONSTRAINED_TORNADO:
    case CONSTRAINED_CANNON:
        return false;
    }
    return !transitioningFlag && !(physicsFlag & (PHYSICS_CLIMBING | PHYSICS_LAKITU_CLOUD));
}

inline void Player::transitIdle(u32 doBlend)
{
    switchMainState(&Player::idleState, &doBlend);
}

inline void Player::setCollisionLayer(u8 layer)
{
    activeCollider.layerID = layer;
    collisionMgr.layerID = layer;
    platformMgr.groupID = layer;
}

inline void Player::continueAnimation(u32 id, fx32 speed)
{
    if (animID != id)
        setAnimation(id, true, FRAME_RESTART, speed, 0);
    else
        setAnimation(id, false, FRAME_CONTINUE, speed, 0);
}

inline fx32 Player::getMegaWalkAnimationSpeed(fx32 speed) const
{
    if (speed < constants->walkMaxVelocity)
        return FX32(1);
    fx32 animSpeed = Math::atLeast(FX_Mul(speed, FX32(1.25)), FX32(0.5)) >> 2;
    if (animSpeed < FX32(1))
        return FX32(1);
    return FX_Mul(animSpeed, FX32(1.5));
}

inline fx32 Player::getWalkMaxVelocity() const
{
    return higherJumpFlag == 1 ? constants->walkMaxVelocityHigherJump : constants->walkMaxVelocity;
}

inline void Player::setWalkTarget(fx32 speed, u32 side)
{
    if (environmentFlag & ENVIRONMENT_SLOW_GROUND)
        targetVelH = speed;
    else
        targetVelH = FX_Mul(speed, collisionMgr.getSlopeWalkSpeed(side));
}

inline void Player::setRunTarget(fx32 speed, u32 side)
{
    if (environmentFlag & ENVIRONMENT_SLOW_GROUND)
        targetVelH = speed;
    else
        targetVelH = FX_Mul(speed, collisionMgr.getSlopeRunSpeed(side));
}

inline void Player::limitToTarget()
{
    if (isTurning())
        return;
    if (targetVelH < 0) {
        if (velH < targetVelH)
            velH = targetVelH;
    } else if (targetVelH > 0) {
        if (velH > targetVelH)
            velH = targetVelH;
    }
}

inline void Player::limitBothVelocities(fx32 limit)
{
    if (targetVelH < 0) {
        targetVelH = -limit;
        if (velH < -limit)
            velH = -limit;
    } else if (targetVelH > 0) {
        targetVelH = limit;
        if (velH > limit)
            velH = limit;
    }
}
