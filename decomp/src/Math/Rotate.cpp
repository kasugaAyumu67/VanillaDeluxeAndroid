#include "Math/Vec.hpp"
#include "Math/Matrix.hpp"

void MTX::getRotation(const MtxFx43& m, MtxFx33& rotation)
{
    for (s32 i = 0; i < 9; i++)
        rotation.m[0][i] = m.m[0][i];
}

Vec2 rotate(const Vec2& v, s16 angle)
{
    return rotate(v.x, v.y, angle);
}

Vec2 rotate(fx32 x, fx32 y, s16 angle)
{
    s16 sin = FX_Sin(angle), cos = FX_Cos(angle);
    return Vec2(FX_Mul(x, cos) - FX_Mul(y, sin), FX_Mul(x, sin) + FX_Mul(y, cos));
}
