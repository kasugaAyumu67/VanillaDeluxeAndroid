#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// A tower of cannons that shoot Bullet Bills and turn around, and of blocks between them. Object 0x106. Everything of a
// level of the tower is a bit in a byte or an entry in a list; direction and permanentDestroy have a bit for each too.
class RotatingCannon : public StageEntity {
public:
    typedef bool (RotatingCannon::*StateFunction)(s32 level);

    enum Setting {
        SETTING_DIRECTIONS = 0xFF,
        SETTING_BLOCKS = 0xFF00,
        SETTING_BLOCKS_SHIFT = 8,
        SETTING_COUNT = 0x70000,            // 0 is 1
        SETTING_COUNT_SHIFT = 16,
        SETTING_TURN_DIRECTIONS = 0xFF00000,
        SETTING_TURN_DIRECTIONS_SHIFT = 20,
        SETTING_RANDOM = 0x10000000         // the way the cannons turn, and when they shoot
    };

    enum { MAX_COUNT = 8 };

    enum ModelID { MODEL_CANNON, MODEL_BLOCK, MODEL_COUNT };

    Collider collider;
    u8 blocks;                              // the levels without a cannon
    u8 count;
    u8 turnDirections;
    bool touched;                           // by a player in this frame: it doesn't stop turning
    u8 goneLevels;                          // out of the screen, once it is broken
    u8 allLevels;
    Vec3 positions[MAX_COUNT];              // of the pieces, once it is broken
    Vec3 velocities[MAX_COUNT];
    Model models[MODEL_COUNT];
    StateFunction updateFunctions[MAX_COUNT];
    ColliderInfo colliderInfo;
    s16 rotationsX[MAX_COUNT];
    s16 rotationsY[MAX_COUNT];
    u8 shootTimers[MAX_COUNT];
    u8 pauseTimers[MAX_COUNT];              // after a shot
    s8 updateSteps[MAX_COUNT];              // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~RotatingCannon() {}
    virtual bool updateMain();
    virtual bool skipRender();

    static void sideCollision(StageActor& self, StageActor& other);
    static void topCollision(StageActor& self, StageActor& other);

    bool updateState(s32 level);
    bool switchState(StateFunction function, s32 level);
    bool isInState(StateFunction function, s32 level) const { return updateFunctions[level] == function; }
    bool brokenState(s32 level);
    bool turnState(s32 level);
    bool shootState(s32 level);             // a block waits for the next cannon above, or below, to turn

    static bool loadResources();
    static Object* construct();

    static const s16 directionRotationsY[2];
    // Of the pieces, by level.
    static const fx32 shardVelocitiesY[MAX_COUNT];          // at random
    static const s32 shardRotationSpeedsY[MAX_COUNT];
    static const s32 shardRotationSpeedsX[MAX_COUNT];
    static const fx32 shardVelocitiesX[MAX_COUNT];
    static const ActorProfile profile;

private:
    void collide(StageActor& other);
};
CHECK_SIZEOF(RotatingCannon, 0x71C);

inline bool isSet(const RotatingCannon::StateFunction& function) { return *(const u32*)&function != 0; }
