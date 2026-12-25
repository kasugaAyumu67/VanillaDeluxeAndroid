#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"

// Lets coins or Goombas fall into the picture when a ground pound of Mega Mario shakes the ground: once, from
// Stage::spawnMegaDrop(), or as an object of the area whenever the player is in a zone. Object 0x3E.
class MegaDropSpawner : public StageEntity {
public:
    typedef bool (MegaDropSpawner::*StateFunction)();

    enum Kind { DROP_COINS, DROP_GOOMBAS };
    enum { DROP_COUNT = 5, ACTIVE_MAX = 8 };

    enum Setting {
        SETTING_ZONE_SHIFT = 8,
        SETTING_KIND_SHIFT = 24,
        SETTING_ONCE_SHIFT = 28
    };

    u32 dropGUIDs[ACTIVE_MAX];              // of what has fallen and is still there; 0: free
    u16 dropObjectIDs[Game::PLAYER_MAX];
    const StateFunction* updateFunction;
    Player* players[Game::PLAYER_MAX];
    u8 kind;                                // Kind
    u8 once;                                // not 0: only once, see above
    u8 dropsLeft[Game::PLAYER_MAX];         // one falls in each frame
    u8 unk428;
    u8 zoneID;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~MegaDropSpawner() {}

    void destroyOutOfView();                // when no player is in its view any more
    void start(Player& player);
    void startInZone(Player& player);
    void drop(s8 playerID);
    s32 findFreeSlot() const;               // -1: none
    bool isInZone(const Player& player) const;

    bool updateState();
    bool switchState(const StateFunction& function);
    bool onceState();
    bool zoneState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction onceFunction;
    static const StateFunction zoneFunction;
    static const u16 zoneObjectIDs[2];      // one of them by chance
    static const u16 onceObjectIDs[2];      // by Kind
    static const fx32 randomOffsets[3];
    static const fx32 dropOffsets[DROP_COUNT];      // from the middle of the screen
    static const ActorProfile profile;
};
CHECK_SIZEOF(MegaDropSpawner, 0x42C);
