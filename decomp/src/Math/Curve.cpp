// ov010
#include "Math/Curve.hpp"

fx32 Curve::combineProduct(fx32 x1, fx32 x2, fx32 x3, fx64 a, fx64 b, fx64 c)
{
    fx64 half = 0x80000000LL;
    fx32 y1 = (a * x1 + half) >> 32;
    fx32 y2 = (b * x2 + half) >> 32;
    fx32 y3 = (c * x3 + half) >> 32;
    return y1 + y2 + y3;
}

fx64 Curve::parabolaLeft(fx32 value)
{
    return (fx64)(value * value) << 7;
}

fx64 Curve::parabolaDown(fx32 value)
{
    return ((fx64)((FX32(1) - value) * value) << 8) + 0x80000000LL;
}

fx64 Curve::parabolaRight(fx32 value)
{
    fx32 rest = FX32(1) - value;
    return (fx64)(rest * rest) << 7;
}

Vec2* Curve::bendPoints(const Vec2* start, const Vec2* end, Vec2* out, u32 count, fx32 step)
{
    const Vec2* point = start;
    for (; point + 2 < end; point++)
        out = samplePoints(point, point + 1, point + 2, out, count, step);
    out->x = (point[0].x + point[1].x) >> 1;
    out->y = (point[0].y + point[1].y) >> 1;
    return out + 1;
}

Vec2* Curve::samplePoints(const Vec2* pt1, const Vec2* pt2, const Vec2* pt3, Vec2* out, u32 count, fx32 step)
{
    const Vec2* end = out + count;
    fx32 value = 0;
    do {
        fx64 a = parabolaRight(value);
        fx64 b = parabolaDown(value);
        fx64 c = parabolaLeft(value);
        out->x = combineProduct(pt1->x, pt2->x, pt3->x, a, b, c);
        out->y = combineProduct(pt1->y, pt2->y, pt3->y, a, b, c);
        out++;
        value += step;
    } while (out < end);
    return out;
}
