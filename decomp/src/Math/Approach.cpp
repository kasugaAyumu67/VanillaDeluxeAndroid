#include "Math/Math.hpp"

namespace Math {

template <class T> T tick(T& timer)
{
    if (timer != 0)
        timer--;
    return timer;
}

template s32 tick(s32& timer);
template u16 tick(u16& timer);
template s16 tick(s16& timer);
template u8 tick(u8& timer);
template s8 tick(s8& timer);

template <> bool stepFx(s16& value, s16 target, s16 step)
{
    if (step != 0) {
        if ((s16)(value - target) > 0)
            step = -step;
        value += step;
        if (step * (s16)(value - target) >= 0) {
            value = target;
            return true;
        }
    } else if (value == target)
        return true;
    return false;
}

template <> bool stepFx(s32& value, s32 target, s32 step)
{
    if (step != 0) {
        if (value > target)
            step = -step;
        value += step;
        if ((s64)step * (value - target) >= 0) {
            value = target;
            return true;
        }
    } else if (value == target)
        return true;
    return false;
}

template <> bool step(s32& value, s32 target, s32 step)
{
    if (step != 0) {
        if (value > target)
            step = -step;
        value += step;
        if ((s64)step * (value - target) >= 0) {
            value = target;
            return true;
        }
    } else if (value == target)
        return true;
    return false;
}

template <> bool step(s16& value, s16 target, s16 step)
{
    if (step != 0) {
        if (value > target)
            step = -step;
        value += step;
        if (step * (value - target) >= 0) {
            value = target;
            return true;
        }
    } else if (value == target)
        return true;
    return false;
}

template <> bool step(u8& value, u8 target, u8 step)
{
    if (step != 0) {
        s16 move = step;
        if (value > target)
            move = -move;
        s16 next = value + move;
        if (move * (next - target) >= 0) {
            value = target;
            return true;
        }
        value = next;
    } else if (value == target)
        return true;
    return false;
}

void lerp(s16& value, s16 target, s16 divisor, s16 max)
{
    s16 step = (s16)(target - value) / divisor;
    if (step > max)
        value += max;
    else if (step < -max)
        value -= max;
    else
        value += step;
}

s32 lerp(s16& value, s16 target, s16 divisor, s16 max, s16 min)
{
    s16 left = target - value;
    if (value != target) {
        s16 step = left / divisor;
        if (step > min || step < -min) {
            if (step > max)
                step = max;
            else if (step < -max)
                step = -max;
            value += step;
        } else if (left >= 0) {
            value += min;
            if ((s16)(target - value) <= 0)
                value = target;
        } else {
            value -= min;
            if ((s16)(target - value) >= 0)
                value = target;
        }
    }
    return target - value;
}

bool inRange(s32 value, s32 a, s32 b)
{
    if (a < b)
        return value >= a && value <= b;
    return value >= b && value <= a;
}

s32 distance(s16 a, s16 b)
{
    s16 d = a - b;
    return d < 0 ? -d : d;
}

void lerpFx32(fx32& value, fx32 target, fx32 factor, fx32 max)
{
    if (value == target)
        return;
    fx32 step = FX_Mul(target - value, factor);
    if (step > max)
        step = max;
    else if (step < -max)
        step = -max;
    value += step;
}

fx32 lerpFx32(fx32& value, fx32 target, fx32 factor, fx32 max, fx32 min)
{
    if (value != target) {
        fx32 step = FX_Mul(target - value, factor);
        if (step >= min || step <= -min) {
            if (step > max)
                step = max;
            if (step < -max)
                step = -max;
            value += step;
        } else if (step > 0) {
            if (step < min) {
                value += min;
                if (value > target)
                    value = target;
            }
        } else if (step > -min) {
            value -= min;
            if (value < target)
                value = target;
        }
    }
    fx32 left = target - value;
    return left < 0 ? -left : left;
}

}
