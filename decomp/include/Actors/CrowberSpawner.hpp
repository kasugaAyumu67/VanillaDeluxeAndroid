#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

class Player;

// Sends a Crowber while the player is in its zone, and another one some time after it is gone: object 0x9A.
class CrowberSpawner : public StageEntity {
public:
    typedef bool (CrowberSpawner::*StateFunction)();

    enum { SETTING_ZONE_SHIFT = 8 };

    StateFunction updateFunction;
    u32 crowberGUID;
    u16 spawnCooldown;
    u8 zoneID;
    s8 updateStep;                          // -1: the state ends

    CrowberSpawner() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~CrowberSpawner() {}

    bool mainState();
    u32 spawn(const Player& player);        // out of the picture, on the side the player goes to; its guid or 0
    bool updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(CrowberSpawner, 0x404);

inline bool isSet(const CrowberSpawner::StateFunction& function) { return *(const u32*)&function != 0; }
