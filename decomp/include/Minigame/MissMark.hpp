#pragma once

#include "Math/Vec.hpp"
#include "Minigame/Picture.hpp"

namespace Minigame {

// ov127: a mark that rises from the bottom of the lower screen where a character fell down: the first, second and third miss
// each have their own picture. The last one stays.
class MissMark {
public:
    Vec2 position;
    Vec2 velocity;
    fx32 swing;                         // how far it goes to the side
    fx32 swingFactor;                   // the swing gets smaller
    s16 active;                         // 0 or 1
    s16 number;                         // which miss, from 0
    s16 angle;
    s16 timer;

    MissMark() {}

    void draw();
    void update();
    void clear();
};
CHECK_SIZEOF(MissMark, 0x28);

namespace MissMarks {

enum { COUNT = 3 };

void start(s32 misses, const GXOamAttr* const* pictures);       // misses: so far; pictures: COUNT of them, NULL for the usual
void add(s32 x, s32 y);                 // the next miss, in pixels; nothing after the last one
void update();
void draw();

}
}
