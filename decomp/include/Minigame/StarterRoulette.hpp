#pragma once

#include "Types.hpp"

namespace Minigame {

// ov129: "Who will start?": the players' names take turns on the upper screen, slower and slower, for 3 seconds.
class StarterRoulette {
public:
    s32 timer;                          // -1: over
    s32 stepTimer;                      // until the next name
    s32 side;                           // ScreenSide
    s16 unkC;
    s16 x;
    s16 y;
    u8 shownPlayer;
    u8 starter;

    StarterRoulette();
    void start(s32 starter);            // VersusGame::firstPlayer
    void update();
    void draw();
    bool isDone() const { return timer < 0; }
};
CHECK_SIZEOF(StarterRoulette, 0x14);

}
