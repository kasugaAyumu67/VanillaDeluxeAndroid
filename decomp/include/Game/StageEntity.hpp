#pragma once

#include "Game/StageActor.hpp"
#include "Sound/SND.hpp"

// How something was hit, or what it still has to react to: bits of StageEntity::collisionType. The first ones say which
// events that reach a whole view it takes part in (Stage::globalCollisionTrigger has the ones of this frame).
enum CollisionType {
    COLLISION_UNK1 = 1,
    COLLISION_GROUND_POUND_0 = 2,       // the shock of the player's mega ground pound, when it stands on the ground
    COLLISION_GROUND_POUND_1 = 4,       // the other player's
    COLLISION_AIR_GROUND_POUND_0 = 8,   // in the air too
    COLLISION_AIR_GROUND_POUND_1 = 0x10,
    COLLISION_FIREBALL = 0x20,
    COLLISION_ENTITY = 0x40,            // a shell or something thrown
    COLLISION_BLOCK = 0x80,             // the block below was hit
    COLLISION_STAGE_BEATEN = 0x100,
    COLLISION_STARMAN = 0x200,
    COLLISION_MEGA = 0x400,
    COLLISION_SPIN_DRILL = 0x800,
    COLLISION_SLIDING = 0x1000,
    COLLISION_STOMP = 0x2000,
    COLLISION_GROUND_POUND = 0x4000,
    COLLISION_BLUE_SHELL = 0x8000,
    COLLISION_FENCE_SLAM = 0x10000
};

enum PlayerStompType {
    STOMP_NONE,
    STOMP_NORMAL,
    STOMP_MINI                          // mini Mario only bounces
};

// What touched it in this frame, noted by simplePlayerActiveCallback().
struct SimplePlayerCollision {
    Player* player;
    fx32 dx;                            // how far they overlap
    fx32 dy;
};
CHECK_SIZEOF(SimplePlayerCollision, 0xC);

struct SimplePlayerSpecialCollision {   // the same with the player's second collider: a slide, a kick, a punch
    Player* player;
    fx32 dx;
    fx32 dy;
    u16 attacks;
};
CHECK_SIZEOF(SimplePlayerSpecialCollision, 0x10);

typedef u64 EventMask __attribute__((aligned(4)));      // a bit for each of a stage's events

struct EventIDs {                       // of the events that start and stop it, from 1; 0 for none
    u8 first;
    u8 second;
};

enum {
    SFX_STOMP = 0x6E,
    SFX_HIT = 0x70,                     // and seven more, each higher, for hits in a row
    SFX_HIT_LAST = 0x77,
    SFX_SHELL_BOUNCE = 0x16F,
    SFX_SPLASH = 0x173,
    SFX_MEGA_HIT = 0x178,
    SFX_ONE_UP = 0x17B
};

// Every enemy, item and object of a stage.
class StageEntity : public StageActor {
public:
    enum Property {                     // from its object's description, bits
        PROPERTY_1 = 1,                 // turned off when it is let go; never read here
        KEEP_INACTIVE = 2,              // stays when no player is near
        SPLASHES = 4,                   // in liquids
        SURVIVES_GOAL = 0x10,           // when the stage is beaten
        NO_GROUND_POUND = 0x20,         // what doesn't hurt it
        NO_MEGA_KICK = 0x40,
        NO_MEGA = 0x80,
        NO_STARMAN = 0x100,
        NO_SLIDING = 0x200,
        NO_BLUE_SHELL = 0x400,
        FENCE_SLAM = 0x800,             // what hurts it
        SPIN_DRILL = 0x1000,
        NO_FIREBALL = 0x4000,           // doesn't wiggle when one hits
        IS_SHELL = 0x8000               // rolls when it is thrown
    };

    enum SpawnSetting {                 // from its object's description, bits
        SINGLE_PLAYER_ONLY = 1,
        VERSUS_ONLY = 2,
        ALWAYS_LOAD = 4,                // not only near a player
        IGNORE_VIEW = 8
    };

    enum UpdateState {                  // which function runs each frame
        UPDATE_MAIN,
        UPDATE_STATE1,
        UPDATE_DEFEATED,
        UPDATE_DEFEATED_MEGA,
        UPDATE_FENCE_TURNING,
        UPDATE_CARRIED,
        UPDATE_RELEASED,
        UPDATE_DROPPED,
        UPDATE_DROPPED_HEAVY,
        UPDATE_ROLLING
    };

    enum CarriedAction {                // what the player that carries it wants, bits
        CARRIED_RELEASE = 1,
        CARRIED_THROW = 2
    };

    enum ReleaseMode {                  // what it does when it is let go
        RELEASE_STILL,
        RELEASE_DROP,
        RELEASE_DROP_HEAVY
    };

    enum ScoreType {
        SCORE_REGULAR,
        SCORE_ENHANCED,
        SCORE_NONE
    };

    enum CollisionResponse {            // what updateCollisionSensors() found, bits
        TOUCHES_BOTTOM = 1,
        TOUCHES_TOP = 2,
        TOUCHES_SIDES = 4,
        TOUCHES_ANY = 7
    };

    enum InactiveFlag {                 // for destroyInactive(), bits
        INACTIVE_KEEP = 1,              // it stays after all
        INACTIVE_IN_VIEW = 2            // the distance to the players doesn't count
    };

    enum ShellStop {
        NOT_IN_SHELL,
        IN_SHELL,
        STOPPED_SHELL                   // it was going towards this
    };

    enum SolidFlag {                    // for updateSolidActiveCollider(), bits
        SOLID_NOT_SIDES = 1,
        SOLID_NOT_BELOW = 4,            // doesn't move a player that hits it from below
        SOLID_NOT_ABOVE = 8
    };

    enum SolidSide {                    // where the player touched it, bits
        SOLID_LEFT = 1,
        SOLID_RIGHT = 2,
        SOLID_BELOW = 4,
        SOLID_ABOVE = 8
    };

    u8 unk2C4;
    u16 properties;                     // Property
    u16 spawnSettings;                  // SpawnSetting
    u16 inactiveDestroyFlag;
    u8 cooldownA;                       // count down to 0, for its own use
    u8 cooldownB;
    u32 unk2D0;
    SimplePlayerCollision simplePlayerCollision[2];
    SimplePlayerSpecialCollision simplePlayerSpecialCollision[2];
    Vec3 unk30C;
    Vec3 externalForce;                 // of the ground: conveyor belts
    fx32 releaseForceX;
    fx32 releaseForceY;
    EventMask eventMask;                // of events: it is only there while one of them is on
    EventIDs events;
    u32 updateStateID;                  // UpdateState
    u32 unk344;
    u32 spawnPlayerID;                  // the player whose view it came into
    s32 stompSFX;                       // or -1
    s32 liquidWaveLevel;                // how big the waves of its splashes are
    u32 carriedAction;                  // CarriedAction
    u32 collisionData;                  // the collider's shared data
    Vec3 wiggleScale;                   // scale, changed while a fireball makes it wiggle
    Vec2 activeSize;                    // in pixels: it goes away when no player is that near
    Vec2 renderSize;                    // it isn't drawn out of the screen
    Vec2 viewOffset;                    // of both, from its position
    Vec2 collisionSelfPos;              // where the last collision was, in its collider and in the other's
    Vec2 collisionActorPos;
    fx32 wiggleFactor;
    u32 unk3AC;
    u32 unk3B0;
    u32 collisionType;                  // CollisionType
    fx32 kickedInWallDistance;
    u16 wiggleTimer;
    u16 liquidFlag;                     // it is in a liquid
    u16 releaseMode;                    // ReleaseMode
    u16 thrownFlag;                     // it was thrown, not dropped
    u16 unk3C4;
    u16 playerCollisionCooldown[2];     // frames until each player can touch it again
    u16 simplePlayerCollisionResult;    // the bits of simplePlayerCollisionFlags and simplePlayerSpecialCollisionFlags
    u16* objectRespawnTimer;
    bool defeatedLeftLiquid;
    u8 defeatedInLiquid;
    u8 manualTimerA;
    u8 unk3D3;
    u8 cooldownC;
    u8* objectSpawnFlags;               // of its place in the stage
    u8 playerDirection;                 // of the player that carries it
    u8 scoreCombo;                      // how many a shell hit
    u8 scoreType;                       // ScoreType
    bool kickedFaster;
    bool unk3E0;
    u8 unk3E1;
    u8 blockHitDirection;
    u8 defeatedArg;
    bool permanentDestroy;              // it doesn't come back
    u8 unk3E5;
    bool forceUpdate;                   // even when Stage::freezeFlag or freezeFlag is set
    s8 unk3E7;
    bool relativeDefeatSpin;            // it turns forward, not always the same way
    bool forceRender;
    bool quicksandFlag;                 // it stands on quicksand
    bool slipperyFlag;                  // it stands on ice
    u8 stompTriggerHeight;              // how deep a player has to be in it for a stomp: an index
    u8 unk3ED;
    u8 collisionDirection;              // away from what hit it
    bool freezeFlag;
    u8 backLayer;                       // bool: it is behind the fence
    bool kickedInWall;                  // a shell that was kicked where a wall is
    s8 functionStep;

    StageEntity();
    virtual s32 onUpdate();
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual bool preRender();
    virtual ~StageEntity() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual bool updateState1();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual bool updateFenceTurning();
    virtual bool updateCarried();
    virtual bool updateReleased();
    virtual bool updateDropped();
    virtual bool updateDroppedHeavy();
    virtual bool updateRolling();
    virtual void updateAnimation();
    virtual void thrown();
    virtual void thrownStop();
    virtual void virt34();
    virtual void grabbed();
    virtual void released();
    virtual void shellStarted(Player& player);
    virtual void shellKicked();
    virtual void shellStopped();
    virtual void updateFireballWiggle();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onSpinDrillHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void onFenceSlamHit();
    virtual void onMegaGroundPound();
    virtual void onStageBeaten(Player& player);
    virtual void onFatalDamage();                   // lava, crushed
    virtual void onMegaWalkShockwave();
    virtual void onMegaGroundPoundShockwave();
    virtual void stopMovement();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);      // true when it was hit
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY);
    virtual void fenceDisableCollision();
    virtual void fenceSwitchDirection();
    virtual void doPlayerJump(Player& player, fx32 velocity);

    // Life in the stage.
    void destroy(bool permanent);
    bool destroyInactive(u32 flags);                // InactiveFlag; far from every player or out of its view it goes away
    void assignView(const Vec3& position);
    bool isPlayerInZone(const Player& player, u8 zoneID) const;
    // Turns an event on or off, for a time in units of 10 frames; 0 is forever. atEnd: enable is meant for then instead.
    void setTimedEvent(u8 eventID, s32 time, BOOL enable, u8 atEnd, BOOL playSFX);
    static bool isOutOfView(const Vec3& position, const FxRect& boundingBox, u8 viewID);
    static u16 getActorID(u16 objectID);
    static u32 getRandom();
    u8 getSpriteFlags(u16 spritePriority) const;    // OAM::Flags; 0 for the area's priority
    Vec3 normalizeSafe(Vec3& v) const;              // a zero vector stays
    void setRowInUse(u32 row);
    void clearRowInUse(u32 row);

    FxRect getBoxAround(const Vec2& size) const;    // activeSize or renderSize, from its position
    void playStompSFX() const;
    void playHitSFX(s32 combo) const;               // higher with each hit in a row
    void notifyHit(const Player& player);           // who hit it and from where
    void scoreHit();                                // the points for being hit, to linkedPlayerID
    void scoreHits(s32 combo);                      // more for each one in a row
    void knockOff(fx32 velocityY, fx32 accelY);     // defeated, it flies to the side it was hit to
    void releaseFromPlayers();                      // no player carries it any more
    void updateCooldowns();

    // Movement.
    void applyMovement();                           // along the ground, with externalForce
    void updateBounce(fx32 thresholdY, fx32 amountX, fx32 amountY);
    bool rotateToTarget(s16* target, s16* step);    // an angle and a speed for each direction
    CollisionMgr::Result updateSideSensors();
    CollisionMgr::Result updateBottomSensor();
    CollisionMgr::Result updateTopSensor() { return collisionMgr.updateTopSensor(collisionMgr.collisionResult); }
    CollisionResponse updateCollisionSensors();
    bool checkCrushed() const;
    void applyFireballWiggle();                     // to wiggleScale
    void switchFenceLayer();
    void fenceTurning();

    // Liquids.
    bool checkLavaCollision(const Vec3& position) const;
    // Whether it went through the surface: splashes and returns the LiquidType.
    static u32 checkLiquidCollision(const Vec3& position, const Vec3& lastPosition, s32 waveLevel, bool playSFX);
    bool updateLiquidPhysics(const Vec3& position, fx32 defaultAccelY);
    void updateLiquidCollision(const Vec3& position, fx32 defaultAccelY);
    u32 updateLiquids(fx32 defaultAccelY);          // the kind of liquid it just went into or out of

    // Being hit: whether it can be, and by which player.
    bool setGroundPoundCollision(const Player& player);
    bool setBlueShellCollision(const Player& player);
    void setStompCollision(const Player& player);
    bool setSpinDrillCollision(const Player& player);
    bool setMegaKickCollision(const Player& player);
    bool setMegaCollision(const Player& player);
    bool setFenceSlamCollision(const Player& player);
    bool setSlidingCollision(const Player& player);
    bool setStarmanCollision(const Player& player);
    bool isPlayerStomping(ActiveCollider& collider, Player& player, bool allowClippedJump) const;
    PlayerStompType updatePlayerStomp(ActiveCollider& collider, fx32 jumpVelocity, bool allowClippedJump, bool noPoints);
    void onPlayerStomp(Player& player, fx32 jumpVelocity, bool noPoints);
    u32 updateSolidActiveCollider(u32 push, u32 flags, u8 playerID);       // SolidSide
    ShellStop stopPlayerInShell(ActiveCollider& collider, Player& player);      // and don't hurt it
    void spawnCoin();
    // Lets an item go: what comes with it is an index of droppedItems, settings are more bits for the item.
    Actor* dropItem(const Vec3& position, u32 index, s32 playerID, u32 settings, u8 direction);
    Actor* dropItem(const Vec3& position, u32 index, s32 playerID, u32 settings, bool away, bool inFront);    // from the player

    // Being carried.
    bool tryGrab(Player& player);
    bool updateCarriedCollision();                  // true when it is stuck in a wall
    void startAttack(u16 groups, AcCallback callback);      // hurts others, also these
    void stopAttack(u16 groups);
    void turnAround();
    bool isCenterInWall() const;
    bool defeatCrushed(s32 playerID);               // both true when it was; the player gets the points
    bool defeatReleasedInWall(s32 playerID);
    bool tryAttachToPlayerHands(fx32 z, fx32 y, fx32 x);
    void attachToPlayerHands(fx32 z, fx32 y, fx32 x);

    // Where the players are.
    bool checkPlayersInRange(fx32 x) const;
    bool checkPlayersInRange(fx32 x, fx32 y) const;
    u8 getVerticalDirectionToPlayer(const Vec3& position) const;
    u8 getHorizontalDirectionToPlayer(const Vec3& position) const;

    // Points, with the number that rises. The place is relative to its position.
    void getScorePointsRegular(u32 type, fx32 x, fx32 y, s32 playerID) const;
    void getScorePointsEnhanced(u32 type, fx32 x, fx32 y, s32 playerID) const;
    void getScorePointsStageBeaten(u32 type, fx32 x, fx32 y, s32 playerID) const;
    static void getScorePointsRegular(const Vec3& position, u32 type, s32 playerID);
    static void getScorePointsEnhanced(const Vec3& position, u32 type, s32 playerID);
    static void getScorePointsStageBeaten(const Vec3& position, u32 type, s32 playerID);
    static void getCollectablePoints(u32 type, s32 playerID);
    static void spawnRedCoinNumber(const Vec3& position, u32 coins, s32 playerID);

    // For its collider.
    static void damagePlayerCallback(ActiveCollider& self, ActiveCollider& other);
    static void entityAsWeaponActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static void shellActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static void simplePlayerActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static bool isBelowCamera(fx32 positionY, ActiveCollider& collider, s8 playerID);

    // By direction.
    static const s8 unitDirection[2];
    static const s16 directionalRotationY[2];
    static const s16 rollingRotationYVelocity[2];           // of a shell that is a model
    static const s16 directionalRotationYVelocity[2];
    static const fx16 directionalDefeatedHVelocity[2];
    // By backLayer.
    static const u8 layerFlag[2];
    static const fx32 layerPosition[2];
    static const s16 pushedKickSpeed[2];
    static const fx16 groundPoundedSpeed[2];        // of a shell that a ground pound makes roll
    static const fx16 throwSpeed[2];                // the player's own comes on top, if it goes that way
    static const fx32 stoppedSpeed[2];              // of a shell that is stopped in a wall
    static const fx32 releaseSpeed[3];              // by releaseMode, when it isn't thrown
    static const CollisionMgr::LineSensorH shellBottomSensor;       // of one that rolls
    // By player.
    static const u16 simplePlayerCollisionFlags[2];
    static const u16 simplePlayerSpecialCollisionFlags[2];

    // By the type of points: what is shown (an effect) and how many. From some type on it is a 1-Up.
    enum {
        REGULAR_ONE_UP = 8,
        ENHANCED_ONE_UP = 5
    };
    static const u8 regularPointsEffects[10];
    static const s32 regularPoints[10];
    static const u8 enhancedPointsEffects[10];
    static const s32 enhancedPoints[10];
    static const u8 stageBeatenPointsEffects[10];
    static const s32 stageBeatenPoints[10];
    static const fx32 pointsHeights[6];             // over a player, by powerup

    static const s32 droppedItems[16];              // SpawnItem
    static const fx32 megaKickSpeed[2];             // by direction

    static const fx32 stompDepths[2][5];            // how deep a player can be in it, by stompTriggerHeight
    static u8 stompGraceTimer;                      // frames after a stomp in which the next one is easier

    static const u8 spritePriorities[4][4];         // by the area's priority: OAM::Flags
    static u32 rowsInUse;                           // never read
};
CHECK_SIZEOF(StageEntity, 0x3F4);

inline FxRect StageEntity::getBoxAround(const Vec2& size) const
{
    FxRect box;
    box.x = viewOffset.x << 12;
    box.y = viewOffset.y << 12;
    box.halfWidth = size.x << 11;
    box.halfHeight = size.y << 11;
    return box;
}

inline void StageEntity::playHitSFX(s32 combo) const
{
    SND::playSFX(combo < 8 ? SFX_HIT + combo : SFX_HIT_LAST, &position);
}

inline void StageEntity::scoreHit()
{
    if (scoreType == SCORE_REGULAR)
        getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    else if (scoreType == SCORE_ENHANCED)
        getScorePointsRegular(4, 0, FX32(24), linkedPlayerID);
}

inline void StageEntity::scoreHits(s32 combo)
{
    if (scoreType == SCORE_REGULAR)
        getScorePointsRegular(combo, 0, FX32(24), linkedPlayerID);
    else if (scoreType == SCORE_ENHANCED)
        getScorePointsEnhanced(combo, 0, FX32(24), linkedPlayerID);
}

inline void StageEntity::knockOff(fx32 velocityY, fx32 accelY)
{
    defeat(directionalDefeatedHVelocity[direction], velocityY, accelY, 0);
}

inline void StageEntity::startAttack(u16 groups, AcCallback callback)
{
    activeCollider.config.detectGroups |= groups;
    activeCollider.config.attack = ATTACK_ENTITY;
    activeCollider.config.callback = callback;
}

inline void StageEntity::stopAttack(u16 groups)
{
    activeCollider.config.detectGroups &= ~groups;
    activeCollider.config.attack = ATTACK_NONE;
    activeCollider.config.callback = damagePlayerCallback;
}

inline void StageEntity::playStompSFX() const
{
    if (stompSFX != -1)
        SND::playSFX(stompSFX, &position);
}
