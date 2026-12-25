#pragma once

#include "Math/Vec.hpp"

namespace Minigame {

#define MAX_STOMP_NUMBERS 16

// ov128: how many Fly Guys there have been, in the place where one was stomped (Bounce and Trounce). It rises, slower
// and slower, and doesn't stop between the screens.
class StompNumber {
public:
    StompNumber* next;                  // of those that are active
    Vec2 position;                      // for drawNumber(ON_BOTH)
    Vec2 target;
    Vec2 speed;
    s16 timer;
    s16 number;
    s16 active;                         // 0 or 1

    StompNumber() {}
    ~StompNumber() {}

    void draw();
    void update();
    void start(fx32 x, fx32 y, s16 number);
    void unlink();
    void link();

    // All of them; the game has the objects.
    static void drawAll();
    static void updateAll();
    static void clearAll();
    static void add(fx32 x, fx32 y, s16 number);        // FlyGuys::showScore: they call this one
    static void setup(StompNumber* numbers, s32 count);

    static StompNumber* first;
    static StompNumber* numbers;
    static s32 digits;                  // OnePlayerGame::Digits
    static s32 count;
};
CHECK_SIZEOF(StompNumber, 0x30);

}
