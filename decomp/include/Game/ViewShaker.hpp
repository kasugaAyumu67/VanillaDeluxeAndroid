#pragma once

#include "Types.hpp"

// Shakes a player's screen.
class ViewShaker {
public:
    enum Kind {                     // the others are by objects: 3 to 8
        MEGA_STEP,
        MEGA_LAND,
        MEGA_GROUND_POUND,
        KIND_COUNT = 10
    };

    enum Flag {
        TRIGGERS_MEGA_GROUND_POUND = 1,         // for everything in the view, as Mega Mario does it
        TRIGGERS_MEGA_WALK = 2,
        TRIGGERS_MEGA_POUND = 4,
        LESS_SIDEWAYS = 8                       // half as far as up and down
    };

    struct Config {
        fx32 end;                               // how far it shakes in the end: 0, or it goes on until something ends it
        fx32 width;                             // how far now; 0: not at all
        fx32 slowdown;                          // the part of the way to the end it comes closer in each frame
        fx32 maxStep;
        fx32 minStep;
        u32 flags;                              // Flag
    };
    CHECK_SIZEOF(Config, 0x18);

    static fx32 offsetX[2];         // of each player's screen, now
    static fx32 offsetY[2];

    static void start(u8 kind, u8 viewID, s8 playerID, bool triggerActions);    // of this player only
    static void start(u8 kind, u8 viewID, s8 playerID);     // and the other one, when they are in the same view
    static void start(u8 kind, u8 viewID);                  // of everyone in it
    static void setConfig(u8 playerID, const Config& config);
    static void create();           // when an area starts
    static void reset();
    static void destroy();
    static void update();           // every frame

    struct Direction {
        s32 x;
        s32 y;
    };

    enum { DIRECTION_COUNT = 8 };

    static Config active[2];        // of each player
    static const Config configs[KIND_COUNT];
    static const Direction directions[DIRECTION_COUNT];
};
