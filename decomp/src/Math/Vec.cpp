#include "Math/Math.hpp"

const Vec3 zeroVec3(0, 0, 0);
const Vec2 zeroVec2(0, 0);
const Vec3s zeroVec3s(0, 0, 0);
const Vec2s zeroVec2s = { 0, 0 };
const Vec2s oneVec2s = { 1, 1 };

void Vec3::applyRotXZ(s16 angle)
{
    fx32 sin = FX_Sin(angle), cos = FX_Cos(angle);
    fx32 newX = FX_Mul(cos, x) + FX_Mul(sin, z);
    fx32 newZ = FX_Mul(cos, z) - FX_Mul(sin, x);
    x = newX;
    z = newZ;
}

void Vec3::applyRotYZ(s16 angle)
{
    fx32 sin = FX_Sin(angle), cos = FX_Cos(angle);
    fx32 newY = FX_Mul(cos, y) - FX_Mul(sin, z);
    fx32 newZ = FX_Mul(sin, y) + FX_Mul(cos, z);
    y = newY;
    z = newZ;
}

bool Vec3::normalizeSafe()
{
    if (x == 0 && y == 0 && z == 0)
        return false;
    normalize();
    return true;
}

Vec3 Vec3::normalize()
{
    VEC_Normalize(this, this);
    return *this;
}

Vec3 Vec3::cross(const VecFx32& a, const VecFx32& b)
{
    VEC_CrossProduct(&a, &b, this);
    return *this;
}

Vec3 Vec3::cross(const VecFx32& b) const
{
    VecFx32 out;
    VEC_CrossProduct(this, &b, &out);
    return Vec3(out);
}

fx32 Vec3::distance(const VecFx32& b) const
{
    fx32 dx = x - b.x, dy = y - b.y, dz = z - b.z;
    return Math::sqrt64((fx64)dx * dx + (fx64)dy * dy + (fx64)dz * dz);
}

bool Vec3::operator!=(const VecFx32& b) const
{
    return x != b.x || y != b.y || z != b.z;
}

bool Vec3::operator==(const VecFx32& b) const
{
    return x == b.x && y == b.y && z == b.z;
}

Vec3& Vec3::operator*=(fx32 factor)
{
    x = FX_Mul(x, factor);
    y = FX_Mul(y, factor);
    z = FX_Mul(z, factor);
    return *this;
}

Vec3 Vec3::mul(const Vec3& a, fx32 factor)
{
    return Vec3(FX_Mul(a.x, factor), FX_Mul(a.y, factor), FX_Mul(a.z, factor));
}

Vec3 Vec3::sub(const Vec3& a, const VecFx32& b)
{
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vec3 Vec3::add(const Vec3& a, const VecFx32& b)
{
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

void Vec3::applyRotXY(s16 angle)
{
    fx32 sin = FX_Sin(angle), cos = FX_Cos(angle);
    fx32 newX = FX_Mul(cos, x) - FX_Mul(sin, y);
    fx32 newY = FX_Mul(sin, x) + FX_Mul(cos, y);
    x = newX;
    y = newY;
}

bool Vec2::normalizeSafe()
{
    if (x == 0 && y == 0)
        return false;
    normalize();
    return true;
}

Vec2 Vec2::normalize()
{
    fx32 len = length();
    x = FX_Div(x, len);
    y = FX_Div(y, len);
    return *this;
}

fx32 Vec2::crossLength(const VecFx32& b)
{
    return FX_Mul(x, b.y) - FX_Mul(y, b.x);
}

fx64 Vec2::magnitudeSquared() const
{
    return ((fx64)x * x + (fx64)y * y) >> 12;
}

fx32 Vec2::distance(const VecFx32& b) const
{
    fx32 dx = x - b.x, dy = y - b.y;
    return Math::sqrt64((fx64)dx * dx + (fx64)dy * dy);
}

fx32 Vec2::length() const
{
    return Math::sqrt64((fx64)x * x + (fx64)y * y);
}

bool Vec2::operator!=(const VecFx32& b) const
{
    return x != b.x || y != b.y;
}

bool Vec2::operator==(const VecFx32& b) const
{
    return x == b.x && y == b.y;
}

static inline fx32 divideByZero(fx32 a)     // the biggest number of the same sign
{
    return a > 0 ? 0x7FFFFFFF : a < 0 ? -0x7FFFFFFF - 1 : 0;
}

Vec2 Vec2::div(fx32 divisor)
{
    fx32 newX, newY;
    if (divisor == 0) {
        newX = divideByZero(x);
        newY = divideByZero(y);
    } else {
        newX = FX_Div(x, divisor);
        newY = FX_Div(y, divisor);
    }
    return Vec2(newX, newY);
}

Vec2& Vec2::operator*=(fx32 factor)
{
    x = FX_Mul(x, factor);
    y = FX_Mul(y, factor);
    return *this;
}

Vec2 Vec2::mul(fx32 factor)
{
    return Vec2(FX_Mul(x, factor), FX_Mul(y, factor));
}

Vec2 Vec2::sub(const VecFx32& b)
{
    return Vec2(x - b.x, y - b.y);
}

Vec2 Vec2::add(const VecFx32& b)
{
    return Vec2(x + b.x, y + b.y);
}

#define REG_SQRTCNT (*(volatile u16*)0x040002B0)
#define REG_SQRT_RESULT (*(volatile u32*)0x040002B4)
#define REG_SQRT_PARAM ((volatile u32*)0x040002B8)

// Two more bits than the hardware's root would have, to round it.
s32 Math::sqrt64(s64 value)
{
    REG_SQRTCNT = 1;
    u64 param = (u64)value << 2;
    REG_SQRT_PARAM[0] = (u32)param;
    REG_SQRT_PARAM[1] = (u32)(param >> 32);
    while (REG_SQRTCNT & 0x8000) {
    }
    return (s32)(REG_SQRT_RESULT + 1) >> 1;
}
