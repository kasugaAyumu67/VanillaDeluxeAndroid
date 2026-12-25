#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

class Player;

// Sends a Spike Bass while the player is in its zone, and another one some time after it is gone: object 0x9D.
class SpikeBassSpawner : public StageEntity {
public:
    typedef bool (SpikeBassSpawner::*StateFunction)();

    enum { SETTING_ZONE_SHIFT = 8 };

    StateFunction updateFunction;
    u32 spikeBassGUID;
    u16 spawnCooldown;
    u8 zoneID;
    s8 updateStep;                          // -1: the state ends

    SpikeBassSpawner() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~SpikeBassSpawner() {}

    bool mainState();
    u32 spawn(const Player& player);        // out of the picture, on the side the player goes to; its guid or 0
    void updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikeBassSpawner, 0x404);

inline bool isSet(const SpikeBassSpawner::StateFunction& function) { return *(const u32*)&function != 0; }
