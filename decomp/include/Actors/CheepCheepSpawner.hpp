#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Lets Cheep Cheeps swim into the picture from its sides while a player is in its zone: object 0x3C.
class CheepCheepSpawner : public StageEntity {
public:
    typedef bool (CheepCheepSpawner::*StateFunction)();

    enum Setting {
        SETTING_AT_PLAYER = 0xF,            // in Mario vs. Luigi they can come at the player's height
        SETTING_KIND_SHIFT = 4,             // index of fishTypes
        SETTING_KIND = 0xF,
        SETTING_ZONE_SHIFT = 8
    };

    enum {
        PAIR_COUNT = 2,                     // of the normal ones there are never more
        COLUMN_COUNT = 4,                   // where they start: each a tile further out of the picture
        ROW_COUNT = 9,
        PAIR_ROW_COUNT = 8,
        CHOICE_COUNT = 9
    };

    u32 fishGUIDs[PAIR_COUNT];
    const StateFunction* updateFunction;
    Vec3 lastPosition0;                     // of each player, in the last frame; only x is used
    Vec3 lastPosition1;
    fx32 distance;                          // how far the players went since the last group came
    u32 unk424;
    u16 fishLeft;                           // of the group that comes now
    u16 usedChoices;                        // a bit for each; what is chosen isn't used for anything
    u16 groupParity;
    u16 usedColumns;                        // by this group
    u16 usedRows;
    u16 cooldown;                           // until the next group
    u16 groupCount;
    u16 groupTimer;                         // until the last one of the group
    u8 lastRow;                             // of the pair
    u8 atPlayer;                            // SETTING_AT_PLAYER
    u8 zoneID;
    u8 fishType;                            // CheepCheep::Type
    s8 updateStep;                          // -1: the state ends

    CheepCheepSpawner() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~CheepCheepSpawner() {}

    void destroyOutOfView();                // when no player is in its view
    void updateDistance();
    void spawnForPlayer(Player& player, Player& other, u8 number);      // when both players get one
    void spawnFish(Player& player);
    s32 findFreeSlot();                     // PAIR_COUNT: none
    void spawnPairFish(Player& player, s32 slot);
    bool isInZone(const Player& player) const;

    bool updateState();
    bool switchState(const StateFunction& function);
    bool groupState();                      // one to three at a time, again and again
    bool pairState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction pairFunction;
    static const StateFunction groupFunction;

    static const u8 fishTypes[2];
    static const u16 groupTimes[4];         // one of them by chance
    static const fx32 numberOffsetsY[4];
    static const ActorProfile profile;

private:
    bool spawnsRed() const;
    void startGroup(Player& player);
    void track(const Player& player, Vec3& lastPosition);
};
CHECK_SIZEOF(CheepCheepSpawner, 0x440);
