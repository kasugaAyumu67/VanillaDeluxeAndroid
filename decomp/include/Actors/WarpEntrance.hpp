#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// An invisible box: a player that touches it goes to another entrance. Object 0x57.
class WarpEntrance : public StageEntity {
public:
    typedef bool (WarpEntrance::*StateFunction)();

    enum Kind {
        KIND_NORMAL,
        KIND_CLIMBING,                      // only for who climbs, such as on a vine
        KIND_WAITS = 3                      // even with SETTING_AT_ONCE
    };

    enum Setting {
        SETTING_ENTRANCE = 0xF,
        SETTING_HEIGHT_SHIFT = 4,           // in tiles, less one
        SETTING_WIDTH_SHIFT = 8,
        SETTING_KIND_SHIFT = 16,            // two bits
        SETTING_SLIDES_SHIFT = 19,
        SETTING_AREA_SHIFT = 20,            // from 1; 0: the same area
        SETTING_AT_ONCE_SHIFT = 24,
        SETTING_MEGA_SHIFT = 28
    };

    enum WarpStep {
        WARP_WAITS,
        WARP_BEGINS,
        WARP_DONE
    };

    enum Way {
        WAY_UNSET,
        WAY_FROM_CANNON = 2,                // the player flies out of a cannon: it takes longer
        WAY_NORMAL
    };

    FxRect box;
    Player* player;
    const StateFunction* updateFunction;
    u32 letsMegaIn;
    u8 entranceID;
    u8 stageArea;
    u16 width;
    u16 height;
    u16 kind;                               // Kind
    u16 slidesDown;                         // the picture closes from above
    u16 timer;
    u16 way;                                // Way
    u16 atOnce;
    u16 warpStep;                           // WarpStep
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual ~WarpEntrance() {}
    virtual bool updateMain();

    bool isOpen() const;                    // its event is on, or it has none
    bool updateWarpTrigger();               // true when a player has come in
    void beginWarp(Player& player);
    void warpPlayer(Player* player);

    bool updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static Object* construct();

    static const StateFunction mainFunction;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(WarpEntrance, 0x424);
