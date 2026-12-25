#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// While a player is in its zone, Bullet Bills come in from the edge of the screen. Object 0x3A.
class BulletBillSpawner : public StageEntity {
public:
    typedef bool (BulletBillSpawner::*StateFunction)();

    enum HeightMode {                       // where they come
        HEIGHT_RANDOM,                      // anywhere
        HEIGHT_OF_PLAYER,
        HEIGHT_OF_SPAWNER                   // and all others: its own, at random up to heightRange pixels higher
    };

    enum Setting {
        SETTING_HEIGHT_MODE = 0xF,
        SETTING_HEIGHT_RANGE_SHIFT = 4,     // 0 is 1
        SETTING_ZONE_SHIFT = 8,
        SETTING_UNK_SHIFT = 16
    };

    const StateFunction* updateFunction;
    fx32 left;                              // of the players' range in the unused states; never set
    fx32 right;
    fx32 y;
    u16 timer;
    u16 unk406;
    u8 heightMode;                          // HeightMode
    u8 zoneID;
    u8 unk40A;
    u8 heightRange;
    s8 playerID;                            // the one in the range
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~BulletBillSpawner() {}

    void leaveWithView();                   // it goes when no player is in its view
    void spawnBulletBill(const Player& player);
    bool isInZone(const Player& player) const;
    bool isPlayerInRange();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool mainState();
    bool straightState();                   // unused: from the four sides at once
    bool diagonalState();                   // unused: from the four corners

    static bool loadResources();
    static Object* construct();

    static const StateFunction straightFunction;
    static const StateFunction mainFunction;
    static const StateFunction diagonalFunction;
    static const fx32 spawnOffsetsX[8];     // on the screen: the four sides, then the four corners
    static const fx32 spawnOffsetsY[8];     // downward
    static const ActorProfile profile;

private:
    void spawnAround(u8 first, u8 end);
};
CHECK_SIZEOF(BulletBillSpawner, 0x410);
