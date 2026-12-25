#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Lets coins fall out when its event is on, or with a sign in the music. Object 0x5C.
class CoinSpawner : public StageEntity {
public:
    typedef bool (CoinSpawner::*StateFunction)();

    enum Setting {
        SETTING_COUNT = 0xFF,
        SETTING_SPEED_SHIFT = 8,            // Coin::SETTING_SPEED_SHIFT
        SETTING_MUSIC_SHIFT = 28
    };

    const StateFunction* updateFunction;
    u32 musicTriggered;
    u32 coinsLeft;
    u32 coinCount;
    u32 coinSpeed;
    u32 triggerSpawn;                       // the coins come, one in each frame
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual ~CoinSpawner() {}
    virtual bool updateMain();

    void updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static Object* construct();

    static const StateFunction mainFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(CoinSpawner, 0x410);
