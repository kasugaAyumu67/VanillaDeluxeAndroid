#pragma once

// The hardware that divides and takes square roots (the CP library of the DS SDK).
#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"

#define REG_DIVCNT GX_REG16(0x04000280)
#define REG_DIV_NUMER GX_REG32(0x04000290)
#define REG_DIV_NUMER_H GX_REG32(0x04000294)
#define REG_DIV_DENOM_L GX_REG32(0x04000298)
#define REG_DIV_DENOM_H GX_REG32(0x0400029C)
#define REG_DIV_RESULT GX_REG32(0x040002A0)
#define REG_DIV_RESULT_H GX_REG32(0x040002A4)
#define REG_DIVREM_RESULT GX_REG32(0x040002A8)
#define REG_SQRTCNT GX_REG16(0x040002B0)
#define REG_SQRT_RESULT GX_REG32(0x040002B4)
#define REG_SQRT_PARAM_L GX_REG32(0x040002B8)
#define REG_SQRT_PARAM_H GX_REG32(0x040002BC)

#define CP_DIV_32_32 0              // bits of the numerator and the denominator
#define CP_DIV_64_32 1
#define CP_DIV_64_64 2
#define CP_DIV_MODE_MASK 3
#define CP_DIV_BUSY 0x8000
#define CP_SQRT_64 1
#define CP_SQRT_MODE_MASK 1
#define CP_SQRT_BUSY 0x8000

extern "C" {
void CP_SaveContext(CPContext* context);            // for an interrupt or another thread
void CP_RestoreContext(const CPContext* context);
}

inline void CP_SetDiv32_32(u32 numerator, u32 denominator)
{
    REG_DIVCNT = CP_DIV_32_32;
    REG_DIV_NUMER = numerator;
    REG_DIV_DENOM_L = denominator;
    REG_DIV_DENOM_H = 0;
}

inline void CP_SetDivNumerator64(u64 numerator)
{
    REG_DIV_NUMER = (u32)numerator;
    REG_DIV_NUMER_H = (u32)(numerator >> 32);
}

inline void CP_SetDivDenominator64(u64 denominator)
{
    REG_DIV_DENOM_L = (u32)denominator;
    REG_DIV_DENOM_H = (u32)(denominator >> 32);
}

inline void CP_SetDiv64_32(u64 numerator, u32 denominator)
{
    REG_DIVCNT = CP_DIV_64_32;
    CP_SetDivNumerator64(numerator);
    CP_SetDivDenominator64(denominator);
}

inline void CP_SetDiv64_64(u64 numerator, u64 denominator)
{
    REG_DIVCNT = CP_DIV_64_64;
    CP_SetDivNumerator64(numerator);
    CP_SetDivDenominator64(denominator);
}

inline void CP_SetSqrt64(u64 value)
{
    REG_SQRTCNT = CP_SQRT_64;
    REG_SQRT_PARAM_L = (u32)value;
    REG_SQRT_PARAM_H = (u32)(value >> 32);
}

inline void CP_WaitDiv()
{
    while (REG_DIVCNT & CP_DIV_BUSY) {
    }
}

inline void CP_WaitSqrt()
{
    while (REG_SQRTCNT & CP_SQRT_BUSY) {
    }
}

inline u64 CP_GetDivResult64()
{
    u32 low = REG_DIV_RESULT;
    return (u64)REG_DIV_RESULT_H << 32 | low;
}

inline u32 CP_GetSqrtResult32() { return REG_SQRT_RESULT; }
inline u32 CP_GetDivResult32() { return REG_DIV_RESULT; }
inline u32 CP_GetDivRemainder32() { return REG_DIVREM_RESULT; }
