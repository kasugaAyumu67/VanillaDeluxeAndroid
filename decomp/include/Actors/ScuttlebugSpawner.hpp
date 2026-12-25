#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Lets Scuttlebugs come down from above the picture while a player is in its zone: object 0x3F.
class ScuttlebugSpawner : public StageEntity {
public:
    typedef bool (ScuttlebugSpawner::*StateFunction)();

    enum { SETTING_ZONE_SHIFT = 8 };
    enum { TIME_COUNT = 8, PLACE_COUNT = 4 };

    Vec3 unk3F4;
    const StateFunction* updateFunction;
    u16 timer;                              // until the next two
    u16 secondTimer;                        // the other player's, with separateTimers
    u16 spawnCount;                         // so far
    u8 unk40E;
    u8 separateTimers;                      // nothing sets it
    u8 zoneID;
    u8 unk411;
    u8 unk412;
    s8 updateStep;                          // -1: the state ends

    ScuttlebugSpawner() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~ScuttlebugSpawner() {}

    void destroyOutOfView();                // when no player is in its view
    bool spawnState();
    void updateTimer(Player& player, bool second);
    void spawnScuttlebugs(Player& player);
    bool isInZone(const Player& player) const;
    bool updateState();
    bool switchState(const StateFunction* function);

    static bool loadResources();
    static Object* construct();

    static const fx32 leftPlacesY[PLACE_COUNT];     // up from the top of the picture
    static const fx32 rightPlacesY[PLACE_COUNT];
    static const u16 times[TIME_COUNT];
    static const StateFunction spawnFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(ScuttlebugSpawner, 0x414);
