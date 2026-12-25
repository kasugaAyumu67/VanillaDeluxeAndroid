#pragma once

#include "Actors/Lakitu.hpp"

// Sends a Lakitu while a player is in its zone, and another one some time after he is gone: object 0x3B.
class LakituSpawner : public StageEntity {
public:
    typedef bool (LakituSpawner::*StateFunction)();

    enum Setting {
        SETTING_MULTI_TARGET = 0xF,         // one Lakitu for each player, not one for both
        SETTING_SPINY_TYPE = 0xF0,          // the lowest of Lakitu's settings
        SETTING_SPINY_TYPE_SHIFT = 4,
        SETTING_ZONE_SHIFT = 8
    };

    const StateFunction* updateFunction;
    Lakitu* lakitus[2];                     // in this frame, by player
    u32 lakituGUIDs[2];
    u16 spawnCooldowns[2];
    u8 multiTarget;
    u8 zoneID;
    u8 spinyType;
    u8 unk40F;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~LakituSpawner();

    void updateDestroy();                   // when no player is in its view
    bool mainState();
    void dismissLakitu(Lakitu* lakitu);
    void updateSpawner(Player* player, u32 lakituID);
    Lakitu* spawnLakitu(Player* player);
    bool targetAvailable(Player* player);   // it is in the zone

    void callState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const StateFunction mainFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(LakituSpawner, 0x414);
