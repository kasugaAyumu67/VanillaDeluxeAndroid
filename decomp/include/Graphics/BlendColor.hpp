#pragma once

#include "Types.hpp"

// A color on its way to another one.
class BlendColor {
public:
    struct Rgb {
        s16 r;
        s16 g;
        s16 b;

        Rgb() {}
        Rgb(s16 r_, s16 g_, s16 b_) { r = r_; g = g_; b = b_; }
    };

    Rgb color;
    Rgb target;
    Rgb difference;                 // what one step adds

    BlendColor();
    virtual ~BlendColor();

    void set(u16 shown);                    // without a target yet
    bool blend(u16 target, u32 factor);     // one step of factor/256 of the way; true once it is there
    s16 blendChannel(s16& channel, s16 target, s16 amount);     // returns how far it still is
};
CHECK_SIZEOF(BlendColor, 0x18);

inline void BlendColor::set(u16 shown)
{
    color = Rgb((shown & 0x1F) << 8, ((shown & 0x3E0) >> 5) << 8, ((shown & 0x7C00) >> 10) << 8);
    target = Rgb(-1, -1, -1);
}
