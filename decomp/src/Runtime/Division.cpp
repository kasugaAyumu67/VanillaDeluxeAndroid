#include "Types.hpp"

// Division, which the processor has no instruction for. The library's own has the loops of 32 steps written out.

// What the 32-bit functions return in two registers: the quotient in the low half and the remainder in the high one.
static inline u64 packResult(u32 quotient, u32 remainder)
{
    return (u64)remainder << 32 | quotient;
}

static inline s32 countLeadingZeros(u32 value)
{
    return __builtin_clz(value);
}

static inline s32 countLeadingZeros(u64 value)
{
    u32 high = value >> 32;
    return high != 0 ? __builtin_clz(high) : 32 + __builtin_clz((u32)value);
}

// Long division in binary. The remainder stays in dividend. The divisor isn't 0.
template <class T>
static inline T divide(T& dividend, T divisor)
{
    T quotient = 0;
    if (dividend < divisor)
        return quotient;
    s32 shift = countLeadingZeros(divisor) - countLeadingZeros(dividend);
    divisor <<= shift;
    for (; shift >= 0; shift--) {
        quotient <<= 1;
        if (dividend >= divisor) {
            dividend -= divisor;
            quotient |= 1;
        }
        divisor >>= 1;
    }
    return quotient;
}

extern "C" {
u64 _ull_div(u64 a, u64 b);
u64 _ll_udiv(u64 a, u64 b) __attribute__((alias("_ull_div")));
u64 _ull_mod(u64 a, u64 b);
s64 _ll_mod(s64 a, s64 b);
s64 _ll_div(s64 a, s64 b);
u64 _s32_div_f(s32 a, s32 b);
u64 _u32_div_f(u32 a, u32 b);
u64 _u32_div_not_0_f(u32 a, u32 b);
}

// A division by zero gives the dividend back everywhere, a remainder of the 32-bit functions is then 0.

u64 _ull_div(u64 a, u64 b)
{
    return b == 0 ? a : divide(a, b);
}

u64 _ull_mod(u64 a, u64 b)
{
    if (b != 0)
        divide(a, b);
    return a;
}

static inline bool isWord(s64 value)
{
    return value == (s32)value;
}

s64 _ll_mod(s64 a, s64 b)
{
    if (b == 0)
        return a;
    u64 rest = a < 0 ? -a : a;
    divide<u64>(rest, b < 0 ? -b : b);
    return a < 0 ? -rest : rest;
}

s64 _ll_div(s64 a, s64 b)
{
    if (b == 0)
        return a;
    if (isWord(a) && isWord(b))
        return (s32)_s32_div_f(a, b);       // -0x80000000 / -1 is too much for this, and wrong
    u64 rest = a < 0 ? -a : a;
    u64 quotient = divide<u64>(rest, b < 0 ? -b : b);
    return (a ^ b) < 0 ? -quotient : quotient;
}

// Rounds towards zero; the remainder has the sign of a.
u64 _s32_div_f(s32 a, s32 b)
{
    if (b == 0)
        return packResult(a, 0);
    u32 rest = a < 0 ? -a : a;
    u32 quotient = divide<u32>(rest, b < 0 ? -b : b);
    return packResult((a ^ b) < 0 ? -quotient : quotient, a < 0 ? -rest : rest);
}

u64 _u32_div_f(u32 a, u32 b)
{
    if (b == 0)
        return packResult(a, 0);
    return _u32_div_not_0_f(a, b);
}

// For callers that know that b isn't 0. What it does with 0 is only what comes out of the library's steps.
u64 _u32_div_not_0_f(u32 a, u32 b)
{
    if (b == 0)
        return packResult(0, a);
    u32 quotient = divide(a, b);
    return packResult(quotient, a);
}
