#pragma once

#include "Math/Vec.hpp"

// Moves something to a target in a number of frames, along an arc.
class ArcFunction {
public:
    Vec3 target;
    fx32 factor;                    // how fast the arc bends
    fx32 range;                     // how high it goes
    fx32 value;                     // how high it is now, above the straight way
    fx32 stepX;
    fx32 stepY;
    s32 duration;                   // frames
    s32 current;

    ArcFunction();
    ~ArcFunction();
    void init(const Vec3& target, const Vec3& start, fx32 range, s32 duration);
    bool process(Vec3& position);   // once a frame; true when it is there
};
CHECK_SIZEOF(ArcFunction, 0x2C);
