#pragma once

#include "Types.hpp"

// A linear congruential generator; both halves of its 64-bit product are added together.
class Random {
public:
    u32 value;

    Random(u32 seed);
    ~Random() {}
    u32 update();
    static u32 generateSeed();      // from the console's noise: clocks, touch screen, wireless
};
CHECK_SIZEOF(Random, 4);
