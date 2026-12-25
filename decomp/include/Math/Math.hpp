#pragma once

#include "Math/Vec.hpp"

#define MATH_ABS(x) ((x) < 0 ? -(x) : (x))
#define MATH_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MATH_MAX(a, b) ((a) > (b) ? (a) : (b))

namespace Math {

inline fx32 atLeast(fx32 value, fx32 min) { return value < min ? min : value; }
inline fx32 atMost(fx32 value, fx32 max) { return value > max ? max : value; }

extern u32 frameCounter;
extern u32 unusedCounter;
extern const u16 atan2Table[1025];      // angles of the slopes 0 to 1

void resetCounters();

// Count a timer down to 0; returns what is left.
template <class T> T tick(T& timer);

// Move a value towards a target by a fixed step. True once it is there.
template <class T> bool step(T& value, T target, T step);
// The same for angles: the short way around for s16.
template <class T> bool stepFx(T& value, T target, T step);

// Move a value towards a target by a part of what is left: 1/divisor of it, or factor times it, at most max.
// With min, the step is at least min and never goes past the target; what is left comes back.
void lerp(s16& value, s16 target, s16 divisor, s16 max);
s32 lerp(s16& value, s16 target, s16 divisor, s16 max, s16 min);
void lerpFx32(fx32& value, fx32 target, fx32 factor, fx32 max);
fx32 lerpFx32(fx32& value, fx32 target, fx32 factor, fx32 max, fx32 min);
void lerp(Vec2& value, const Vec2& target, fx32 factor, fx32 max);
fx32 lerp(Vec2& value, const Vec2& target, fx32 factor, fx32 max, fx32 min);
fx32 lerp(Vec3& value, const Vec3& target, fx32 factor, fx32 max, fx32 min);

// Move a point straight towards a target. True once it is there.
bool lerp(Vec2& value, const Vec2& target, fx32 step);
bool lerp(Vec3& value, const Vec3& target, fx32 step);

bool inRange(s32 value, s32 a, s32 b);
s32 distance(s16 a, s16 b);             // between two angles, the short way around
s16 atan2(fx32 y, fx32 x);
s32 arcSine(fx32 opposite, fx32 hypotenuse);     // the angle whose sine is their quotient
s16 angleXZ(const Vec3& from, const Vec3& to);
s32 sqrt64(s64 value);

}
