#pragma once

#include "Nitro/Gx.hpp"

// Moves the other screen's backgrounds: what is set during a frame is shown from the next vertical blank on.
namespace SubScroll {

struct State {
    s32 x[4];
    s32 y[4];
    bool changed[4];
};
CHECK_SIZEOF(State, 0x24);

extern State state;

void set(s32 bg, s32 x, s32 y);
void stop();
void start();
void onVBlank();
void apply(State* state);

}
