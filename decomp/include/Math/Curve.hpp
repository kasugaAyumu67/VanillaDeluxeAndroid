#pragma once

#include "Math/Vec.hpp"

// Smooth curves along a row of points: uniform quadratic B-splines. They bend towards the points without touching them, and
// go through the middle between each two.
namespace Curve {

// Each point's share, by how far along its piece of the curve something is: 1 is 1 << 32.
fx64 parabolaLeft(fx32 value);
fx64 parabolaDown(fx32 value);
fx64 parabolaRight(fx32 value);
fx32 combineProduct(fx32 x1, fx32 x2, fx32 x3, fx64 a, fx64 b, fx64 c);

// The piece of three points, count points of it with step between them. Returns where the next piece goes.
Vec2* samplePoints(const Vec2* pt1, const Vec2* pt2, const Vec2* pt3, Vec2* out, u32 count, fx32 step);

// The whole curve, each piece with count points, and its last point. Returns the end of the points.
Vec2* bendPoints(const Vec2* start, const Vec2* end, Vec2* out, u32 count, fx32 step);

}
