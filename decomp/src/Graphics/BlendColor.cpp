// ov010
#include "Graphics/BlendColor.hpp"
#include "Math/Math.hpp"

bool BlendColor::blend(u16 newTarget, u32 factor)
{
    s16 r = (newTarget & 0x1F) << 8;            // 256 steps between two values
    s16 g = (newTarget >> 5 & 0x1F) << 8;
    s16 b = (newTarget >> 10 & 0x1F) << 8;
    if (target.r != r || target.g != g || target.b != b) {
        difference.r = factor * (r - color.r) >> 8;
        difference.g = factor * (g - color.g) >> 8;
        difference.b = factor * (b - color.b) >> 8;
    }
    target.r = r;
    target.g = g;
    target.b = b;
    s16 leftR = blendChannel(color.r, target.r, difference.r);
    s16 leftG = blendChannel(color.g, target.g, difference.g);
    s16 leftB = blendChannel(color.b, target.b, difference.b);
    return leftR == 0 && leftG == 0 && leftB == 0;
}

s16 BlendColor::blendChannel(s16& channel, s16 target, s16 amount)
{
    channel += amount;
    if (amount < 0) {
        if (channel < target)
            channel = target;
    } else if (amount > 0) {
        if (channel > target)
            channel = target;
    }
    s32 left = target - channel;
    return MATH_ABS(left);
}

BlendColor::~BlendColor()
{
}

BlendColor::BlendColor()
{
    color = Rgb(0, 0, 0);
    target = Rgb(-1, -1, -1);                   // none: the first one differs from it
}
