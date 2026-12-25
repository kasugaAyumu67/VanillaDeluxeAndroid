#pragma once

#include "Game/StageActor.hpp"
#include "Graphics/BlendColor.hpp"
#include "Nitro/Pad.hpp"
#include "Player/PlayerModel.hpp"
#include "Player/PlayerSounds.hpp"

enum PowerupState {
    POWERUP_SMALL,
    POWERUP_SUPER,
    POWERUP_FIRE,
    POWERUP_MEGA,
    POWERUP_MINI,
    POWERUP_SHELL
};

enum PlayerHeight {
    HEIGHT_MINI,
    HEIGHT_SMALL,
    HEIGHT_SUPER,
    HEIGHT_MEGA
};

enum PlayerShellState {
    SHELL_NONE,
    SHELL_IDLE,
    SHELL_SLIDING
};

enum PlayerDamageType {
    DAMAGE_HIT,
    DAMAGE_BUMPED,
    DAMAGE_LAVA,
    DAMAGE_ELECTRIC,
    DAMAGE_POISON,
    DAMAGE_DEATH,
    DAMAGE_PIT
};

// Where something that spins wants the player.
class SpinState {
public:
    Vec3 position;
    fx32 exitVelocity;          // to the side, when it lets go
    fx32 radius;                // how far from its middle the player is
    u16 rotationTimer;
    u16 unk1E;
    bool spinning;
    bool enable;
    u8 direction;

    SpinState();
    virtual ~SpinState();
};
CHECK_SIZEOF(SpinState, 0x24);

// What the rest of the game knows of a player; what the player does is in Player.
class PlayerBase : public StageActor {
public:
    enum ActionFlag {                       // what the player does and what happens to it
        ACTION_DAMAGED = 1,
        ACTION_STARMAN_JUMP = 2,
        ACTION_WALL_SLIDE = 4,
        ACTION_CROUCH_MOVEMENT = 0x10,      // for one frame; nothing sets it
        ACTION_WALL_JUMP = 0x20,
        ACTION_CLIPPED = 0x40,
        ACTION_RELEASED_ACTOR = 0x80,
        ACTION_LOCK_CARRIED_ACTOR = 0x100,
        ACTION_CARRYING_LOCKED = 0x200,     // since it took it; nothing reads this
        ACTION_UNUSED_RUN = 0x800,          // it runs on its own; nothing sets this and the next
        ACTION_UNUSED_FAST_RUN = 0x1000,
        ACTION_FLAGPOLE_GRAB = 0x2000,
        ACTION_FLAGPOLE_SLIDE = 0x4000,
        ACTION_FLAGPOLE_END = 0x8000,
        ACTION_CLIMBING = 0x10000,
        ACTION_PUSHED_RIGHT = 0x20000,      // something solid moved it
        ACTION_PUSHED_LEFT = 0x40000,
        ACTION_BOUNCY_BRICKS_JUMP = 0x80000,
        ACTION_NO_GROUND = 0x100000,
        ACTION_UNUSED_KEEP_DIRECTION = 0x200000,    // the keys don't turn it around; nothing sets this
        ACTION_IN_SHELL = 0x400000,
        ACTION_GROUND_POUNDING = 0x800000,
        ACTION_BOWSER_JR_BEATEN = 0x1000000,
        ACTION_CUTSCENE_FREEZE = 0x10000000,
        ACTION_UNUSED_KEEP_DIRECTION_2 = 0x40000000,        // the same
        ACTION_SPINNING = 0x80000000
    };

    enum SubActionFlag {
        SUB_ACTION_CARRYING = 1,
        SUB_ACTION_LOCK_HORIZONTAL = 2,
        SUB_ACTION_UNUSED_WALL_RUN = 4,     // running it follows the ground up walls and ceilings; nothing sets this
        SUB_ACTION_INVISIBLE = 8,
        SUB_ACTION_SLIDING = 0x10,
        SUB_ACTION_SLIDE_JUMP = 0x20,
        SUB_ACTION_AIRBORNE = 0x40,
        SUB_ACTION_RELEASE_KEYS = 0x80,
        SUB_ACTION_TURNTABLE = 0x100,
        SUB_ACTION_TURNTABLE_STANDING = 0x200,      // it has stopped on it
        SUB_ACTION_FIX_DIRECTION = 0x400,
        SUB_ACTION_RUNNING = 0x800,
        SUB_ACTION_DISABLE_CAP = 0x1000,
        SUB_ACTION_DRILL_SPIN = 0x2000,
        SUB_ACTION_SPIN_BLOCK = 0x4000,
        SUB_ACTION_PUSHING_PLAYER = 0x8000, // for one frame
        SUB_ACTION_PLAYER_PUSHES_BACK = 0x10000,
        SUB_ACTION_GROUND_POUNDING = 0x20000,
        SUB_ACTION_KEEP_LAYER = 0x40000,    // its z stays as it is
        SUB_ACTION_IN_PIPE_CANNON = 0x80000,        // it has climbed in
        SUB_ACTION_ON_PIPE_CANNON = 0x100000,
        SUB_ACTION_USING_PIPE_CANNON = 0x200000,
        SUB_ACTION_MONKEY_BARS = 0x400000,
        SUB_ACTION_INVINCIBLE = 0x800000,   // with the music for it
        SUB_ACTION_SNOW_STUCK = 0x1000000,
        SUB_ACTION_NO_PIT_DEATH = 0x2000000,
        SUB_ACTION_BUMPED = 0x4000000,
        SUB_ACTION_LIGHTNING_SHOCK = 0x8000000,
        SUB_ACTION_SILENT_LANDING = 0x20000000,
        SUB_ACTION_MEGA_JUMP = 0x40000000,
        SUB_ACTION_NO_GROUND_POUND = 0x80000000     // two bosses throw it
    };

    enum PhysicsFlag {
        PHYSICS_ENTRANCE_OUT = 1,
        PHYSICS_NOT_SHOOTING = 2,
        PHYSICS_LOW_HITBOX = 4,
        PHYSICS_HANG_LEDGE = 8,
        PHYSICS_STARMAN = 0x20,
        PHYSICS_HELD = 0x10,                // by something above: it doesn't move
        PHYSICS_TEXTURES_OFF = 0x40,        // while it is drawn in one color, until restoreTextures()
        PHYSICS_NO_SWIM_START = 0x80,       // the state it is in looks after water itself
        PHYSICS_MATCH_WON = 0x100,          // Mario vs. Luigi is over: nothing hurts it
        PHYSICS_PARALYZED = 0x200,
        PHYSICS_BUMPED = 0x400,
        PHYSICS_HIT_CEILING = 0x800,
        PHYSICS_TALL_JUMP = 0x2000,
        PHYSICS_CLIMBABLE_ACTOR = 0x4000,
        PHYSICS_CLIMBING = 0x8000,
        PHYSICS_BURIED = 0x10000,
        PHYSICS_WATER_OUT = 0x20000,
        PHYSICS_WATER_TALL_JUMP = 0x40000,
        PHYSICS_WATER_IN = 0x80000,
        PHYSICS_IGNORE_HORIZONTAL_KEYS = 0x100000,
        PHYSICS_LAKITU_CLOUD = 0x200000,
        PHYSICS_WALKING_ON_WATER = 0x400000,
        PHYSICS_BOSS_DEFEATED = 0x800000,
        PHYSICS_GROUND_POUND_PRE_LAND = 0x1000000,
        PHYSICS_STANDARD_DOOR = 0x2000000,
        PHYSICS_BOSS_DOOR = 0x4000000,
        PHYSICS_SWIMMING = 0x8000000,
        PHYSICS_SLIPPING = 0x10000000,
        PHYSICS_NO_DOORS = 0x20000000,      // it can't go through one
        PHYSICS_ELECTROCUTED = 0x40000000,
        PHYSICS_TORNADO = 0x80000000        // nothing hurts it
    };

    enum TransitionFlag {
        TRANSITION_FINAL_BOSS = 1,
        TRANSITION_NO_BLINKING = 2,         // with damageCooldown: it isn't hurt, it has just come in
        TRANSITION_MATCH_LOST = 4,          // Mario vs. Luigi is over: it doesn't come back
        TRANSITION_LOOK_AT_BOSS = 8,
        TRANSITION_IN_SNOW = 0x10,          // for one frame: an object says that there is snow
        TRANSITION_MEGA_SHRINK = 0x40
    };

    enum CollisionFlag {                    // what it touches
        TOUCHES_GROUND = 1,
        TOUCHES_CEILING = 2,
        TOUCHES_PUSH_WALL = 4,
        TOUCHES_FULL_WALL_LEFT = 8,
        TOUCHES_FULL_WALL_RIGHT = 0x10,
        TOUCHES_WATER = 0x20,
        TOUCHES_CLIMBABLE_TOP_LEFT = 0x40,
        TOUCHES_CLIMBABLE_TOP_RIGHT = 0x80,
        TOUCHES_CLIMBABLE_BOTTOM_LEFT = 0x100,
        TOUCHES_CLIMBABLE_BOTTOM_RIGHT = 0x200,
        TOUCHES_CLIMBABLE = 0x3C0,          // any of these four
        TOUCHES_WALL_LEFT = 0x400,
        TOUCHES_WALL_RIGHT = 0x800,
        TOUCHES_EDGE = 0x1000,              // that it can hang from
        TOUCHES_TILE_BELOW = 0x2000,
        TOUCHES_SLIPPERY_GROUND = 0x4000,
        TOUCHES_COLLIDER_GROUND = 0x8000,
        TOUCHES_QUICKSAND_TOP = 0x10000,
        TOUCHES_QUICKSAND = 0x20000,
        TOUCHES_ROPE = 0x40000,
        TOUCHES_BLOCKED_SLOPE = 0x80000,
        TOUCHES_COLLAPSED_STAIRS = 0x100000,
        TOUCHES_SMOOTH_GROUND = 0x200000,   // slides on it don't get slower
        TOUCHES_LIQUID = 0x400000,
        TOUCHES_TIGHTROPE = 0x800000,
        TOUCHES_LEDGE = 0x1000000,
        TOUCHES_ONE_UP_BRICK = 0x2000000,
        TOUCHES_BROKEN_BLOCK = 0x4000000,   // Mega Mario walks through them
        TOUCHES_GROUND_SOON = 0x8000000,
        TOUCHES_POLE = 0x10000000,
        TOUCHES_SMOOTH_WALL_LEFT = 0x20000000,      // it doesn't slide down these or jump off them
        TOUCHES_SMOOTH_WALL_RIGHT = 0x40000000,
        TOUCHES_BROKEN_PIPE = 0x80000000
    };

    enum EnvironmentFlag {                  // what the place is like
        ENVIRONMENT_SLOW_GROUND = 1,
        ENVIRONMENT_SENSOR_SUBMERGED = 2,
        ENVIRONMENT_ACTIVATED_CEILING = 4,
        ENVIRONMENT_CONVEYOR_LEFT = 8,
        ENVIRONMENT_CONVEYOR_RIGHT = 0x10,
        ENVIRONMENT_SNOW = 0x20,
        ENVIRONMENT_SAND = 0x40,
        ENVIRONMENT_UNK80 = 0x80,           // from TILE_MODIFIER_15
        ENVIRONMENT_DESTROYED_GROUND = 0x100,
        ENVIRONMENT_SUBMERGED = 0x200,
        ENVIRONMENT_CLIMBABLE_TOP = 0x400,
        ENVIRONMENT_CLIMBABLE_BOTTOM = 0x800,
        ENVIRONMENT_DESTROYED_CEILING = 0x1000,
        ENVIRONMENT_LEFT_END = 0x2000,      // it stands at the end of where it can go
        ENVIRONMENT_RIGHT_END = 0x4000
    };

    enum ConstrainedMovement {              // why it doesn't go where the keys say
        CONSTRAINED_NONE,
        CONSTRAINED_PUSHING,
        CONSTRAINED_POLE,
        CONSTRAINED_CARRIED,                // by the other player
        CONSTRAINED_SHOCKED,
        CONSTRAINED_DAMAGED,
        CONSTRAINED_TORNADO,
        CONSTRAINED_CANNON
    };

    enum CameraMode {                       // where followCamera() lets the camera look
        CAMERA_FOLLOWS,                     // at the player
        CAMERA_SPIN_X,                      // to the middle of what spins the player, but as high as the player
        CAMERA_SPIN,
        CAMERA_STAYS,
        CAMERA_CATCHES_UP_Y,                // back to the player, then CAMERA_FOLLOWS
        CAMERA_CATCHES_UP_FAST,
        CAMERA_CATCHES_UP
    };

    // How fast a player gets faster or slower, by its speed and what it does.
    struct Accelerations {
        fx32 walk;                          // up to Constants::walkMaxVelocity
        fx32 walkRunKey;                    // the same with a run key held
        fx32 dash;                          // up to dashThreshold
        fx32 dashFast;                      // from there on
        fx32 turn;                          // against the way it goes
        fx32 tightrope;
        fx32 stopBackwards;                 // it goes the other way than it looks
        fx32 skid;
        fx32 unk20[4];                      // the first four again; not used
        fx32 airTurn;
        fx32 swimStop;
        fx32 swim;
        fx32 swimTurn;                      // also when it is too fast
        fx32 shocked;
        fx32 unk44;                         // not used
        fx32 unk48;
    };

    // How a powerup moves.
    struct Constants {
        fx32 scale;
        fx32 walkMaxVelocity;
        fx32 dashThreshold;
        fx32 dashMaxVelocity;
        fx32 dashMaxVelocityStarman;
        fx32 walkMaxVelocityHigherJump;     // these two with higherJumpFlag
        fx32 dashMaxVelocityHigherJump;
        fx32 walkMaxVelocityWater;
        fx32 jumpVelocity;
        fx32 unk24;
        fx32 quicksandJumpVelocity;
        fx32 quicksandInJumpVelocity;
        fx32 wallJumpVelocity;              // sideways
        fx32 bodyHeight;                    // how tall it stands
        fx32 width;
        fx32 height;
    };

    PlayerModel model;
    StageActor* linkedActor;                // what it carries or hangs on
    MtxFx43 handsMatrix;                    // where it holds what it carries, from getHandsPosition()
    const Constants* constants;
    FxRect boundingBox;
    SpinState spinState;
    BlendColor diffuse;
    BlendColor ambient;
    Vec3 positionStep;
    Vec3 unk734;
    Vec3 carriedOffset;                     // where it holds another player, in its hands
    u32 riddenCloudGUID;                    // of the Lakitu whose cloud it is in, 0: none
    fx32 modelScale;
    u32 unk75C;
    u32 unk760;
    u32 unk764;
    fx32 liquidY;
    u32 animID;
    s32 jumpKeysTimer;
    u32 unk774;
    u32 actionFlag;                         // ActionFlag
    u32 subActionFlag;                      // SubActionFlag
    u32 physicsFlag;                        // PhysicsFlag
    u32 transitionFlag;                     // TransitionFlag
    u32 collisionFlag;                      // CollisionFlag
    u32 lastCollisionFlag;
    u32 environmentFlag;                    // EnvironmentFlag
    u32 lastEnvironmentFlag;
    u32 invincibleMusicID;
    s16 damageCooldown;                     // frames it can't be hurt after it was
    u8 unk79E;
    u8 unk79F;
    u16 keysHeld;
    u16 keysPressed;
    u16 unk7A4;
    u16 unk7A6;
    bool updateLocked;                      // the other player stopped the stage
    u8 constrainedMovement;                 // ConstrainedMovement
    u8 characterID;                         // 0 Mario, 1 Luigi
    s8 runtimePowerup;                      // PowerupState, the one it changes to
    s8 currentPowerup;
    s8 previousPowerup;
    u8 unk7AE;
    u8 unk7AF;
    u8 transitioningFlag;
    bool skidTurn;                          // it skids and turns; nothing reads it
    u8 cameraMode;                          // CameraMode
    bool defeatedFlag;
    u8 playerID;
    bool visibleFlag;
    u8 unk7B6;
    s8 scoreComboStandard;                  // hits without touching the ground, for the points
    s8 scoreJumpVariation;
    s8 scoreComboStarman;
    s8 scoreComboSliding;
    s8 scoreComboBlueShell;
    s8 scoreComboFenceSlam;
    u8 unk7BD;
    u8 unk7BE;
    u8 higherJumpFlag;                      // 1: as with little gravity, with animations of its own
    u8 ropeJumpDuration;                    // of a jump off a tightrope
    u8 unhurtableTimer;                     // it doesn't blink meanwhile
    u8 noItemTimer;                         // until then it takes no items
    u8 unk7C3;

    PlayerBase();
    virtual ~PlayerBase();
    // All of these are Player's; here they do nothing. The bool ones say whether the player did it.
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
    virtual bool virt39();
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
    virtual bool virt57();
    virtual bool virt58();
    virtual bool getCannonTrigger();
    virtual void enterCannon(const Vec3& cannonPosition);
    virtual void leaveCannon(const Vec3& cannonPosition);
    virtual void enterPipeDown(const Vec3& pipePosition);
    virtual bool doLightningShock();
    virtual bool isControllable();
    virtual bool paralyze();
    virtual void setJumpTables(u8 higherJump);
    virtual bool bury();
    virtual bool trySwitchPowerupDirect(PowerupState powerup);
    virtual Vec3 getTopSensorPosition();
    virtual void onOneUpCollected();

    // Jumps that something makes it do.
    bool doTallJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);
    bool doWaterTallJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);
    bool doBouncyBricksJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation);
    fx32 processJumpVelocity(fx32 velocity) const;      // mini Mario is lighter
    bool getHigherJump() const;

    // Moving it out of something solid. False when a wall is in the way.
    bool limitedHorizontalWarp(fx32 distance);
    bool pushingHorizontalWarp(fx32 distance);
    bool safeHorizontalWarp(fx32 distance);
    bool safeVerticalWarp(fx32 distance);
    void setPosition2D(const Vec3& position);

    void setLinkedActor(StageActor* actor);             // NULL: nothing
    void removeLinkedActor(StageActor& actor);

    void startPowerupTimer();
    bool applyPowerup(PowerupState powerup);
    bool requestPowerupSwitch(PowerupState powerup);
    void powerupDummy();
    void saveCurrentPowerup() const;
    void applyStarman(u16 timer);
    void enableStarmanState();
    void disableStarmanState();
    void enableInvincibility(s32 bgmID);
    void disableInvincibility();
    void restoreTextures();
    void endParalysis();

    PlayerHeight getHeight() const;
    PlayerShellState getShellState() const;
    Vec3 getHeadPosition() const;
    s16 getDirectionalRotation(u8 direction) const;
    void followCamera(s32 playerID);
    bool onDefeated();                                  // true when a game goes on without it
    void spawnSnowParticles() const;

    bool isLocal() const { return linkedPlayerID == (s32)Game::localPlayerID; }     // not the other console's
    bool isMega() const { return currentPowerup == POWERUP_MEGA; }
    bool isMini() const { return currentPowerup == POWERUP_MINI; }
    bool isShell() const { return currentPowerup == POWERUP_SHELL; }
    bool isUnhurtable() const { return damageCooldown != 0 || unhurtableTimer != 0; }
    bool isStarman() const { return Game::playerStarmanTimer[linkedPlayerID] != 0; }
    bool isHoldingActor() const { return linkedActor != NULL; }             // or hanging on it
    bool isDrillSpinning() const { return actionFlag & ACTION_SPINNING && subActionFlag & SUB_ACTION_DRILL_SPIN; }

    // One more hit; returns how many it is, at most 8.
    s8 cycleStandardScoreCombo();
    s8 cycleStarmanScoreCombo();
    s8 cycleSlidingScoreCombo();
    s8 cycleBlueShellScoreCombo();
    s8 cycleFenceScoreCombo();

    void beginTransition();
    void endTransition();
    void freezeStage();
    void unfreezeStage();
    void signalLocked();                                // to the other player
    void signalUnlocked();

    bool playSFXContinuous(s32 sfxID, const Vec3* position) const;
    bool playSFXContinuous(s32 sfxID, const Vec3* position, s32 arg) const;
    bool playSFXUnique(s32 sfxID, const Vec3* position) const;
    bool playSFXUnique(s32 sfxID, const Vec3* position, s32 arg) const;
    void stopSFX(s32 sfxID) const;
    void stopBGM(s32 frames) const;
    void stopLocalBGM(s32 frames) const;

    // The keys, as each player has them: bits of the console's keys, 0 for not.
    void fetchKeys();
    void releaseKeys();
    void releaseHorizontalKeys();
    u16 getDirectionalKeysHeld() const;
    u16 getDirectionalKeysPressed() const;
    u16 getKeysPressed() const;                         // directions, jumping and running
    u16 getUpKeyHeld() const;
    u16 getDownKeyHeld() const;
    u16 getLeftKeyHeld() const;
    u16 getRightKeyHeld() const;
    u16 getDownKeyPressed() const;
    u16 getRKeyPressed() const;
    u16 getRKeyHeld() const;
    u16 getJumpKeysPressed() const;
    u16 getJumpKeysHeld() const;
    u16 getRunKeysPressed() const;
    u16 getRunKeysHeld() const;
    u16 getUpKeyHeldEx() const;                         // the Ex ones only without another direction
    u16 getDownKeyHeldEx() const;
    u16 getRunKeyHeld() const;
    u16 getRunKeyPressed() const;
    u16 getActionKeysHeld() const;
    u16 getActionKeysPressed() const;
    u16 getCarryKeysHeld() const;
    u16 getCarryKeysPressed() const;
    u16 getFireKeyPressed() const;
    u16 getJumpKeyPressed() const;
    u16 getJumpKeyHeld() const;
    u16 getHorizontalKeysHeld() const;
    bool isHorizontalKeyHeld() const { return (keysHeld & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0; }
    u16 getCrouchKeyHeld() const;
    u16 getCrouchKeyPressedEx() const;
    u16 getCrouchKeyHeldEx() const;
    u16 downKeyHeld() const;
    u16 upKeyHeld() const;
    u16 rightKeyHeld() const;
    u16 leftKeyHeld() const;
    u16 getGroundPoundCancelKeyHeldEx() const;
    bool getBufferedJumpPressed() const;                // in the last 4 frames

    // By direction.
    static const s16 directionalRotationY[2];
    static const s16 megaDirectionalRotationY[2];
    static const s16 ropeDirectionalRotationY[2];
    static const s16 shellDirectionalRotationY[2];
    static const s32 unitDirection[2];
    static const u32 wallClipCollisionMasks[2];         // CollisionMgr::Result
    static const u32 wallCollisionFlags[2];             // CollisionFlag
    // By the held horizontal keys.
    static const u8 horizontalKeysDirection[4];
    static const s32 horizontalKeysUnitDirection[4];
    // By direction: the key for it, and the other one.
    static const u32 horizontalKeysMask[2];
    static const u32 horizontalInvKeysMask[2];

    static const FxRect defaultBoundingBox;
    static const fx32 walkSpeedJumpModifier[16];
    static const Constants constantsMini;
    static const Constants constantsSmall;
    static const Constants constantsSuper;
    static const Constants constantsMega;
    static const Accelerations accelerations;
};
CHECK_SIZEOF(PlayerBase, 0x7C4);

inline s8 PlayerBase::cycleStandardScoreCombo()
{
    if (scoreComboStandard < 10)
        scoreComboStandard++;
    scoreJumpVariation++;
    scoreJumpVariation %= 4;
    if (scoreComboStandard > 8)
        scoreComboStandard = 8;
    return scoreComboStandard;
}

inline s8 PlayerBase::cycleStarmanScoreCombo()
{
    if (scoreComboStarman < 10)
        scoreComboStarman++;
    if (scoreComboStarman > 8)
        scoreComboStarman = 8;
    return scoreComboStarman;
}

inline s8 PlayerBase::cycleSlidingScoreCombo()
{
    if (scoreComboSliding < 10)
        scoreComboSliding++;
    if (scoreComboSliding > 8)
        scoreComboSliding = 8;
    return scoreComboSliding;
}

inline s8 PlayerBase::cycleBlueShellScoreCombo()
{
    if (scoreComboBlueShell < 10)
        scoreComboBlueShell++;
    if (scoreComboBlueShell > 8)
        scoreComboBlueShell = 8;
    return scoreComboBlueShell;
}

inline s8 PlayerBase::cycleFenceScoreCombo()
{
    if (scoreComboFenceSlam < 10)
        scoreComboFenceSlam++;
    if (scoreComboFenceSlam > 8)
        scoreComboFenceSlam = 8;
    return scoreComboFenceSlam;
}
