#include "Math/Math.hpp"

u32 Math::frameCounter;
u32 Math::unusedCounter;

namespace Math {

s16 atan2(fx32 y, fx32 x)
{
    s32 angle;
    if (y == 0)
        angle = x >= 0 ? 0 : 0x8000;
    else if (x == 0)
        angle = y >= 0 ? 0x4000 : 0xC000;
    else if (y >= 0) {
        if (x >= 0) {
            if (x >= y)
                angle = atan2Table[FX_Div(y, x) >> 2];
            else
                angle = 0x4000 - atan2Table[FX_Div(x, y) >> 2];
        } else if (-x < y)
            angle = 0x4000 + atan2Table[FX_Div(-x, y) >> 2];
        else
            angle = 0x8000 - atan2Table[FX_Div(y, -x) >> 2];
    } else if (x < 0.0f) {      // the only float in here: a slip in the original
        if (x <= y)
            angle = 0x8000 + atan2Table[FX_Div(-y, -x) >> 2];
        else
            angle = 0xC000 - atan2Table[FX_Div(-x, -y) >> 2];
    } else if (x < -y)
        angle = 0xC000 + atan2Table[FX_Div(x, -y) >> 2];
    else
        angle = -atan2Table[FX_Div(-y, x) >> 2];
    return angle;
}

void resetCounters()
{
    frameCounter = 0;
    unusedCounter = 0;
}

s16 angleXZ(const Vec3& from, const Vec3& to)
{
    return atan2(to.x - from.x, to.z - from.z);
}

bool lerp(Vec2& value, const Vec2& target, fx32 step)
{
    if (step != 0) {
        Vec2 left = value.sub(target);
        fx32 length = left.length();
        if (length == 0 || length <= step) {
            value = target;
            return true;
        }
        value -= left.mul(FX_Div(step, length));
    } else if (value == target)
        return true;
    return false;
}

bool lerp(Vec3& value, const Vec3& target, fx32 step)
{
    if (step != 0) {
        Vec3 left = Vec3::sub(value, target);
        fx32 length = left.length();
        if (length == 0 || length <= step) {
            value = target;
            return true;
        }
        value -= Vec3::mul(left, FX_Div(step, length));
    } else if (value == target)
        return true;
    return false;
}

void lerp(Vec2& value, const Vec2& target, fx32 factor, fx32 max)
{
    Vec2 step;
    if (value != target) {
        step = value.sub(target).mul(factor);
        if (step.length() > max) {
            step.normalize();
            step *= max;
        }
        value -= step;
    }
}

fx32 lerp(Vec2& value, const Vec2& target, fx32 factor, fx32 max, fx32 min)
{
    Vec2 step;
    if (value != target) {
        step = value.sub(target);
        fx32 length = step.length();
        if (length < min)
            value = target;
        else {
            length = FX_Mul(length, factor);
            step *= factor;
            if (length != 0) {
                if (length > max)
                    step *= FX_Div(max, length);
                else if (length < min)
                    step *= FX_Div(min, length);
                value -= step;
            } else
                value = target;
        }
    }
    return value.distance(target);
}

fx32 lerp(Vec3& value, const Vec3& target, fx32 factor, fx32 max, fx32 min)
{
    Vec3 step;
    if (value != target) {
        step = Vec3::sub(value, target);
        fx32 length = step.length();
        if (length < min)
            value = target;
        else {
            length = FX_Mul(length, factor);
            step *= factor;
            if (length != 0) {
                if (length > max)
                    step *= FX_Div(max, length);
                else if (length < min)
                    step *= FX_Div(min, length);
                value -= step;
            } else
                value = target;
        }
    }
    return value.distance(target);
}

}

void subtract(Vec2s* out, const Vec2s* a, const Vec2s* b)
{
    s16 x = a->x - b->x, y = a->y - b->y;
    out->x = x;
    out->y = y;
}
