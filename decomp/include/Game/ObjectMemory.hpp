#pragma once

#include "Types.hpp"

// What objects remember when they are made again, such as that something was taken from them: a number for a place in an
// area. It starts empty in each stage.
namespace ObjectMemory {

enum {
    ENTRY_COUNT = 32,
    NO_AREA = 0xFFFF
};

struct Entry {
    u16 area;                       // Stage::loadedArea
    u16 x;                          // in pixels
    u16 y;
    u16 value;
};
extern Entry entries[ENTRY_COUNT];

void store(fx32 x, fx32 y, u32 value);
u32 load(fx32 x, fx32 y);           // 0 when nothing was stored
void clear();

}
