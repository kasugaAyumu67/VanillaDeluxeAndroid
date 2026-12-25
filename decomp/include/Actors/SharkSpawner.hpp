#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Sends sharks from the right edge of the picture while a player is in its zone: object 0x3D.
class SharkSpawner : public StageEntity {
public:
    typedef bool (SharkSpawner::*StateFunction)();

    enum Setting { SETTING_ZONE_SHIFT = 8 };
    enum { LANE_COUNT = 3, INTERVAL_COUNT = 8, COIN_COUNT = 3 };

    // It could make three coins too, but nothing ever sets coinCount.
    Vec3 coinPosition;
    const StateFunction* updateFunction;
    u32 unk408[2];
    u32 unk410;
    u32 unk414;
    u16 spawnTimers[2];
    u16 spawnCount;
    u8 lane;
    u8 coinCount;
    u8 coinRow;
    u8 coinDirection;
    u8 separateTimers;                      // bool: each player has sharks of their own; nothing sets it
    u8 zoneID;
    u16 unk424;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~SharkSpawner() {}

    void destroyWithoutPlayer();            // when no player is in its view
    bool spawnState();
    void updateTimer(const Player& player, s32 timer);
    Actor* spawnSharks(const Player& player);       // the first of the two
    void spawnCoin();
    bool isInZone(const Player& player) const;
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const fx32 secondOffsetsY[LANE_COUNT];
    static const fx32 coinOffsetsY[COIN_COUNT];
    static const fx32 coinOffsetsX[COIN_COUNT];
    static const fx32 lanesY[LANE_COUNT];   // from the top of the picture
    static const u16 spawnIntervals[INTERVAL_COUNT];
    static const StateFunction spawnFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SharkSpawner, 0x428);
