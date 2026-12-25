#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Bob-omb. Object 0x23.
class BobOmb : public StageEntity {
public:
    typedef bool (BobOmb::*StateFunction)(void* arg);

    enum { MONTY_TANK = 0x2B };             // the object it is thrown and shot by

    enum Setting {
        SETTING_HELD = 0x80000000,          // by Monty Tank
        SETTING_FROM_PIPE = 0x40000000,     // it comes out of a pipe, which way: PipeDirection
        SETTING_PRIMED = 0x20000000,        // shot by Monty Tank
        SETTING_PIPE_DIRECTION = 3
    };

    enum PipeDirection {
        PIPE_UP,
        PIPE_DOWN,
        PIPE_LEFT,
        PIPE_RIGHT,
        PIPE_SIDEWAYS = 2                   // the bit
    };

    enum Animation {
        ANIMATION_STAND,
        ANIMATION_WALK,
        ANIMATION_TICK
    };

    enum { BLAST_TILES = 9 };

    ModelAnm model;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    u32 montyTankGUID;
    u16 explodeFrame;
    u16 fuseTimer;
    s8 playerID;                            // who gets the points for what it blows up
    u8 explodeDelay;
    s8 updateStep;                          // -1: the state ends
    bool attachToMontyTank;
    bool primedLanded;
    bool primedSpawn;                       // Monty Tank's: it blows up when it hits the tank
    u8 primedSpawnCooldown;                 // it goes through tiles until then

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BobOmb() {}
    virtual bool updateMain();
    virtual bool updateCarried();
    virtual bool updateDropped();
    virtual void updateAnimation();
    virtual void thrown();
    virtual void thrownStop();
    virtual void grabbed();
    virtual void released();
    virtual void onBlockHit();
    virtual void onFireballHit();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    static BobOmb* spawnFromMontyTank(const Vec3& position, bool primed);
    void explode();                         // out of the hands of a player too

    static void groundPoundedActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static void weaponActiveCallback(ActiveCollider& self, ActiveCollider& other);
    static void explodeCallback(ActiveCollider& self, ActiveCollider& other);

    void updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool pipeOutState(void* arg);
    bool montyTankHeldState(void* arg);
    bool explodeState(void* arg);
    bool bumpedState(void* arg);            // a player ran into it while it was ticking
    bool groundPoundedState(void* arg);
    bool tickingState(void* arg);
    bool turnState(void* arg);              // then goes on with what it did before
    bool walkState(void* arg);

    void setBumped();                       // the speed bumpedState() starts with
    bool tickFuse();                        // true when it is time to explode

    static bool loadResources();
    static Object* construct();

    static const u8 tileShardTypes[4];      // of the breakable tiles, from the fourth one to the first
    // By direction.
    static const fx16 directionalWalkVelocities[2];
    static const fx16 directionalBumpedVelocities[2];
    static const s16 directionalTurnRotationSpeeds[2];
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    // By PipeDirection.
    static const fx32 pipeOutVelocitiesX[4];
    static const fx32 pipeOutVelocitiesY[4];
    static const AcConfig acConfig;
    static const s16 blastGrid[2][BLAST_TILES];             // x and y of the tiles it destroys, one after the other
    static const ActorProfile profile;

private:
    void setDirection(u8 newDirection);     // and turns it there at once
    void leaveCarriedState();
    void linkCollider();
    void updateSensors();
    void bounceBack(u8 side);
    bool touchPlayer(ActiveCollider& self, ActiveCollider& other, Player& player);  // false: that is all
    void scoreFor(StageEntity& target, s32 combo, s32 comboEnhanced, s32 scorer) const;
};
CHECK_SIZEOF(BobOmb, 0x4BC);

inline bool isSet(const BobOmb::StateFunction& function) { return *(const u32*)&function != 0; }
