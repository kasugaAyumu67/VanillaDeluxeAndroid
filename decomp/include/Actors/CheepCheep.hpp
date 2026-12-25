#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A Cheep Cheep: object 0x1C.
class CheepCheep : public StageEntity3DAnm {
public:
    typedef bool (CheepCheep::*StateFunction)();

    enum ObjectID {
        CHEEP_CHEEP = 0x1C,
        COIN_CHEEP_CHEEP = 0x1E
    };

    enum Type {                             // the lowest four bits of its settings
        TYPE_NORMAL,
        TYPE_CHASING,                       // the red one
        TYPE_JUMPING,                       // out of the water and back in
        TYPE_CRAWLING,                      // along the ground, walls and ceilings
        TYPE_COINS,                         // coins follow it
        TYPE_COINS_WAITING,                 // the same, but it stays where it is until a player comes, and flees
        TYPE_SPAWNED,                       // of a CheepCheepSpawner
        TYPE_SPAWNED_CHASING
    };

    enum Setting {
        SETTING_TYPE = 0xF,
        SETTING_SURFACE_SHIFT = 8,          // TYPE_CRAWLING: where it starts, a CollisionMgr::SurfaceDirection
        SETTING_SLOW_SHIFT = 12,
        SETTING_DIRECTION_SHIFT = 31        // of the types that don't look for the player
    };

    enum ChaseStep {
        CHASE_LOOKING,                      // it swims as the others do
        CHASE_RUSHING,                      // at the player
        CHASE_TURNING_BACK                  // until it is level again
    };

    enum { COIN_COUNT = 5, TRAIL_LENGTH = 256 };

    u32 coinGUIDs[COIN_COUNT];              // 0: taken
    const StateFunction* updateFunction;
    Vec3 unk4D4;
    fx32 spawnY;
    fx32 crawlSpeed;
    fx32 trailX[TRAIL_LENGTH];              // where it was in the last frames
    fx32 trailY[TRAIL_LENGTH];
    u32 unkCEC[COIN_COUNT];
    fx32 unkD00[COIN_COUNT];                // from one coin to the next up and down by turns; nothing reads it
    u32 type;                               // Type
    u32 depth;                              // how far below the surface it stays, an index; always 0
    u32 surface;                            // the settings' SurfaceDirection
    u32 slow;
    u32 unkD24;
    u32 danceAngle;                         // how far it has turned to the music
    u16 trailIndex;                         // of the next place
    u16 coinDelays[COIN_COUNT];             // how many frames each coin is behind
    u16 turning;
    u16 lostSurface;                        // TYPE_CRAWLING
    u16 palette;                            // index of paletteOffsets: 1 is red
    u16 inWhirlpool;                        // in this frame
    u16 dancing;
    u8 currentSurface;                      // the SurfaceDirection it crawls on; nothing reads it
    bool swings;                            // it swims up and down although it isn't red
    u8 unkD44[COIN_COUNT];
    s8 updateStep;                          // -1: the state ends
    u8 coinsToSpawn;                        // one in each frame
    u8 chaseStep;                           // ChaseStep
    u8 swingCount;                          // odd: it goes up
    u8 chaseCooldown;                       // until it looks for the player again
    bool defeatedInWater;                   // TYPE_JUMPING: it has fallen back in

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~CheepCheep() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onStomped();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();

    void updateCoins();                     // makes them and lets them follow
    void destroyCoins();
    void releaseCoins();

    bool updateTurnRotation();              // always false
    void updateMusicEvents();
    void updateAnimationSpeed();
    bool stayBelowSurface();                // true when it was above

    bool updateState();
    bool switchState(const StateFunction& function);
    bool swimState();
    bool chaseState();
    bool crawlState();
    bool jumpState();
    bool waitState();
    bool fleeState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction jumpFunction;
    static const StateFunction waitFunction;
    static const StateFunction chaseFunction;
    static const StateFunction crawlFunction;
    static const StateFunction swimFunction;
    static const StateFunction fleeFunction;

    static const u8 surfaceDirections[4];           // by the settings' surface, as the next two
    static const fx32 crawlOffsetsY[4];
    static const fx32 crawlOffsetsX[4];
    static const s16 rotationsY[2];                 // by direction, as the next one
    static const s16 rotationSpeeds[2];
    static const u16 paletteOffsets[2];
    // By direction.
    static const fx32 slowVelocitiesX[2];
    static const fx32 velocitiesX[2];
    static const fx32 jumpVelocitiesX[2];
    static const fx32 fleeVelocitiesX[2];
    static const fx32 chaseRanges[2];               // how far it sees
    // Swimming up and down: [0] is for down, [1] for up. The speed changes in steps until it is at its limit.
    static const fx32 swingSteps[2];                // of those with coins, and when it flees
    static const fx32 swingLimits[2];
    static const fx32 redSwingSteps[2];
    static const fx32 redSwingLimits[2];
    static const fx32 slowSwingSteps[2];            // of a red one that is slow: there is none
    static const fx32 slowSwingLimits[2];
    static const u16 defaultCoinDelays[COIN_COUNT];
    static const fx32 depths[3];
    static const CollisionMgr::PointSensor sensor;  // for all sides
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static u16 paletteBase;                         // where the model's palette is in video memory

private:
    bool hasCoins() const { return type == TYPE_COINS || type == TYPE_COINS_WAITING; }
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    void swimAhead(const fx32* velocities);         // by direction
    void swing(const fx32* steps, const fx32* limits);      // only changes its direction at the limit itself
    void swingWide();                               // with swingSteps
    s16 getTilt(const Vec3& way) const;             // rotation.x for looking there
    bool tiltToVelocity(s16 step);                  // true when it looks where it goes
    void tiltSmoothly() { tiltToVelocity(depth == 0 ? 0x100 : 0x40); }
    fx32 getHighestY() const;                       // it doesn't swim above this
    void knockOut(u8 side);                         // defeated, it goes on to this side
    void hurt(Player& player);
};
CHECK_SIZEOF(CheepCheep, 0xD50);

// One with coins behind it: object 0x1E.
class CoinCheepCheep : public CheepCheep {
public:
    enum { SETTING_WAITS = 0xF };           // TYPE_COINS_WAITING when it isn't 0, else TYPE_COINS

    virtual ~CoinCheepCheep() {}

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(CoinCheepCheep, 0xD50);
