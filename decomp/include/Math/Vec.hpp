#pragma once

#include "Nitro/Fx.hpp"

struct VecFx32Pair {        // the x and y of a VecFx32
    fx32 x;
    fx32 y;
};

struct FxRect {             // a box around a point
    fx32 x;                 // from something's position to its middle
    fx32 y;
    fx32 halfWidth;
    fx32 halfHeight;
};
CHECK_SIZEOF(FxRect, 0x10);

struct Vec2s {
    s16 x;
    s16 y;
};

void subtract(Vec2s* out, const Vec2s* a, const Vec2s* b);

// The game's vectors have a virtual destructor, so the numbers start at 4.
class Vec2 : public VecFx32Pair {
public:
    Vec2() {}
    Vec2(fx32 x_, fx32 y_) { x = x_; y = y_; }
    virtual ~Vec2() {}

    operator const VecFx32&() const { return *(const VecFx32*)&x; }     // only x and y are read

    Vec2 add(const VecFx32& b);
    Vec2 sub(const VecFx32& b);
    Vec2 mul(fx32 factor);
    Vec2 div(fx32 divisor);
    Vec2& operator*=(fx32 factor);
    bool operator==(const VecFx32& b) const;
    bool operator!=(const VecFx32& b) const;
    void operator-=(const Vec2& b) { x -= b.x; y -= b.y; }

    fx32 length() const;
    fx32 distance(const VecFx32& b) const;
    fx64 magnitudeSquared() const;
    fx32 crossLength(const VecFx32& b);
    Vec2 normalize();
    bool normalizeSafe();       // false for a zero vector
    void applyRot(s16 angle);
};
CHECK_SIZEOF(Vec2, 0xC);

Vec2 rotate(const Vec2& v, s16 angle);
Vec2 rotate(fx32 x, fx32 y, s16 angle);

class Vec3 : public VecFx32 {
public:
    Vec3() {}
    Vec3(fx32 x_, fx32 y_, fx32 z_) { x = x_; y = y_; z = z_; }
    Vec3(const VecFx32& v) { x = v.x; y = v.y; z = v.z; }
    virtual ~Vec3() {}

    static Vec3 add(const Vec3& a, const VecFx32& b);
    static Vec3 sub(const Vec3& a, const VecFx32& b);
    static Vec3 mul(const Vec3& a, fx32 factor);
    Vec3& operator*=(fx32 factor);
    bool operator==(const VecFx32& b) const;
    bool operator!=(const VecFx32& b) const;
    void operator+=(const VecFx32& b) { VEC_Add(this, &b, this); }
    void operator-=(const Vec3& b) { VEC_Subtract(this, &b, this); }

    fx32 length() const { return VEC_Mag(this); }
    fx32 distance(const VecFx32& b) const;
    Vec3 cross(const VecFx32& b) const;
    Vec3 cross(const VecFx32& a, const VecFx32& b);     // becomes a x b
    Vec3 normalize();
    bool normalizeSafe();       // false for a zero vector

    // Turn the vector around one axis.
    void applyRotXY(s16 angle);
    void applyRotXZ(s16 angle);
    void applyRotYZ(s16 angle);
};
CHECK_SIZEOF(Vec3, 0x10);

// Vec3's function only touches x and y.
inline void Vec2::applyRot(s16 angle) { ((Vec3*)this)->applyRotXY(angle); }

// Three angles.
class Vec3s : public VecFx16 {
public:
    Vec3s() {}
    Vec3s(s16 x_, s16 y_, s16 z_) { x = x_; y = y_; z = z_; }
    Vec3s(const Vec3s& v) { x = v.x; y = v.y; z = v.z; }
    Vec3s& operator=(const Vec3s& v) { x = v.x; y = v.y; z = v.z; return *this; }
    virtual ~Vec3s() {}
};
CHECK_SIZEOF(Vec3s, 0xC);

extern const Vec3 zeroVec3;
extern const Vec2 zeroVec2;
extern const Vec3s zeroVec3s;
extern const Vec2s zeroVec2s;
extern const Vec2s oneVec2s;            // (1, 1)
