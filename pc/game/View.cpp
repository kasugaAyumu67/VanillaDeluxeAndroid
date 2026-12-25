#include "PC/View.hpp"

// What the wide screen needs to work out.

#ifdef __wasm__
// wasm has no x87: sin, cos and atan2 are the host's (libm imports), sqrt is an instruction.
extern "C" double sin(double);
extern "C" double cos(double);
extern "C" double atan2(double, double);
static inline double sine(double x) { return sin(x); }
static inline double cosine(double x) { return cos(x); }
static inline double root(double x) { return __builtin_sqrt(x); }

static inline double angleOf(double y, double x) { return atan2(y, x); }
#else
static inline double sine(double x) { asm("fsin" : "+t"(x)); return x; }
static inline double cosine(double x) { asm("fcos" : "+t"(x)); return x; }
static inline double root(double x) { asm("fsqrt" : "+t"(x)); return x; }

static inline double angleOf(double y, double x)
{
    double result;
    asm("fpatan" : "=t"(result) : "0"(x), "u"(y) : "st(1)");
    return result;
}
#endif

// How much further than on the DS the world map's camera sees to each side, at the farthest ground that is on the screen: its
// upper edge.
fx32 PC_mapCameraMargin(const Vec3* eye, const Vec3* target, fx32 halfFov)
{
    double wider = PC_value(PC_MAP_ASPECT) / 4096.0 - 4.0 / 3;
    if (wider < 0.001)
        return 0;
    double height = (eye->y - target->y) / 4096.0;
    double x = (eye->x - target->x) / 4096.0;
    double z = (eye->z - target->z) / 4096.0;
    double across = root(x * x + z * z);
    double distance = root(across * across + height * height);
    double half = halfFov / 4096.0 * 3.14159265358979 / 180;
    double upper = angleOf(height, across) - half;          // below the horizon
    double depth = upper > 0.05 ? height / sine(upper) * cosine(half) : distance * 8;
    if (depth < 0)
        depth = 0;
    if (depth > distance * 8)
        depth = distance * 8;
    return (fx32)(depth * sine(half) / cosine(half) * wider * 4096);
}
