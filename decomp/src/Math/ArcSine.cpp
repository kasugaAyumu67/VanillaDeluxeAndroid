// ov010
#include "Math/Math.hpp"

#define RIGHT_ANGLE 0x4000

// Looks for it in the table of sines, halving what is left each time.
s32 Math::arcSine(fx32 opposite, fx32 hypotenuse)
{
    s32 sign = opposite ^ hypotenuse;
    opposite = MATH_ABS(opposite);
    hypotenuse = MATH_ABS(hypotenuse);
    s32 angle;
    if (hypotenuse <= opposite) {
        angle = RIGHT_ANGLE;
    } else {
        fx32 target = opposite << 12;
        s32 low = 0;
        s32 high = RIGHT_ANGLE;
        for (s32 i = 12; i > 0; i--) {
            s32 middle = (high + low) >> 1;
            if (target < FX_Sin(middle) * hypotenuse)
                high = middle;
            else
                low = middle;
        }
        angle = low;
    }
    return sign < 0 ? -angle : angle;
}
