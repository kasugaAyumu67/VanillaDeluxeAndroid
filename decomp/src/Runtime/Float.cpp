#include "Types.hpp"

// Comparisons of floating-point numbers and conversions from whole ones, which the compiler makes calls for. The numbers are
// passed as the bits they are made of, from the highest: sign, exponent (8 bits in a float, 11 in a double) and fraction (23 or
// 52, without the leading one). With all bits of the exponent set, a fraction of 0 is infinity and any other "not a number".
//
// The library also has _fcmpeq, _fcmple, _fcmpge, _dcmpeq, _dcmple and _dcmpge, which give their result in the processor's flags.
// That can't be said in C++.

const u32 FLOAT_SIGN = 0x80000000;
const u32 FLOAT_INFINITY = 0x7F800000;
const s32 FLOAT_FRACTION_BITS = 23;
const s32 FLOAT_EXPONENT_BIAS = 127;

const u64 DOUBLE_SIGN = 0x8000000000000000ULL;
const u64 DOUBLE_INFINITY = 0x7FF0000000000000ULL;

enum Order { ORDER_EQUAL, ORDER_LESS, ORDER_GREATER, ORDER_NONE };     // the last: one of them isn't a number

static inline bool isNaN(u32 number)
{
    return (number & ~FLOAT_SIGN) > FLOAT_INFINITY;
}

static inline bool isNaN(u64 number)
{
    return (number & ~DOUBLE_SIGN) > DOUBLE_INFINITY;
}

// Without their sign, the bits of numbers have the order of the numbers. So do these with it, and both zeros are 0.
static inline s32 getOrdinal(u32 number)
{
    return (number & FLOAT_SIGN) != 0 ? -(s32)(number & ~FLOAT_SIGN) : (s32)number;
}

static inline s64 getOrdinal(u64 number)
{
    return (number & DOUBLE_SIGN) != 0 ? -(s64)(number & ~DOUBLE_SIGN) : (s64)number;
}

template <class T>
static inline Order compare(T a, T b)
{
    if (isNaN(a) || isNaN(b))
        return ORDER_NONE;
    if (getOrdinal(a) == getOrdinal(b))
        return ORDER_EQUAL;
    return getOrdinal(a) < getOrdinal(b) ? ORDER_LESS : ORDER_GREATER;
}

extern "C" {
// a and b compared: an Order. The second is for comparisons where a NaN is an error, but does nothing about one.
s32 _f_cmp(u32 a, u32 b) { return compare(a, b); }
s32 _f_cmpe(u32 a, u32 b) { return compare(a, b); }

// a != b, a == b, a < b, a <= b, a > b, a >= b. Only the first is true for a NaN.
BOOL _f_fne(u32 a, u32 b) { return compare(a, b) != ORDER_EQUAL; }
BOOL _f_feq(u32 a, u32 b) { return compare(a, b) == ORDER_EQUAL; }
BOOL _f_flt(u32 a, u32 b) { return compare(a, b) == ORDER_LESS; }
BOOL _f_fle(u32 a, u32 b) { return compare(a, b) <= ORDER_LESS; }
BOOL _f_fgt(u32 a, u32 b) { return compare(a, b) == ORDER_GREATER; }
BOOL _f_fge(u32 a, u32 b)
{
    Order order = compare(a, b);
    return order == ORDER_GREATER || order == ORDER_EQUAL;
}

// Whether there is no order between them, or one.
BOOL _f_fun(u32 a, u32 b) { return isNaN(a) || isNaN(b); }
BOOL _f_for(u32 a, u32 b) { return !isNaN(a) && !isNaN(b); }

// The same for doubles.
s32 _d_cmp(u64 a, u64 b) { return compare(a, b); }
s32 _d_cmpe(u64 a, u64 b) { return compare(a, b); }
BOOL _d_fne(u64 a, u64 b) { return compare(a, b) != ORDER_EQUAL; }
BOOL _d_feq(u64 a, u64 b) { return compare(a, b) == ORDER_EQUAL; }
BOOL _d_flt(u64 a, u64 b) { return compare(a, b) == ORDER_LESS; }
BOOL _d_fle(u64 a, u64 b) { return compare(a, b) <= ORDER_LESS; }
BOOL _d_fgt(u64 a, u64 b) { return compare(a, b) == ORDER_GREATER; }
BOOL _d_fge(u64 a, u64 b)
{
    Order order = compare(a, b);
    return order == ORDER_GREATER || order == ORDER_EQUAL;
}
BOOL _d_fun(u64 a, u64 b) { return isNaN(a) || isNaN(b); }
BOOL _d_for(u64 a, u64 b) { return !isNaN(a) && !isNaN(b); }

u32 _f_utof(u32 value);
u32 _f_itof(s32 value);
void _fp_init();
u32 __ieee_status(u32 clear, u32 set);
u32 __fp_status(u32 clear, u32 set);
}

// The bits of a whole number as a float. What doesn't fit in the fraction is rounded to the nearest, a half to the even one.
static inline u32 makeFloat(u32 sign, u32 magnitude)
{
    if (magnitude == 0)
        return 0;
    s32 shift = __builtin_clz(magnitude);
    u32 exponent = FLOAT_EXPONENT_BIAS + 31 - shift;
    u32 mantissa = magnitude << shift;                  // its leading one is bit 31
    u32 lost = mantissa & 0xFF;
    u32 fraction = (mantissa & 0x7FFFFFFF) >> 8;
    u32 result = sign | exponent << FLOAT_FRACTION_BITS | fraction;
    if (lost > 0x80 || (lost == 0x80 && (result & 1) != 0))
        result++;                                       // a fraction that is full goes on in the exponent, as it should
    return result;
}

u32 _f_utof(u32 value)
{
    return makeFloat(0, value);
}

u32 _f_itof(s32 value)
{
    return value < 0 ? makeFloat(FLOAT_SIGN, -value) : makeFloat(0, value);
}

// There is no hardware for floating-point numbers to set up, and its state never changes.

void _fp_init()
{
}

u32 __ieee_status(u32 clear, u32 set)
{
    return 0;
}

u32 __fp_status(u32 clear, u32 set)
{
    return 0x40000000;
}
