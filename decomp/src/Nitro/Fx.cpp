#include "Nitro/Cp.hpp"
#include "Nitro/Fx.hpp"

const s16 FX_AtanTable_[129] = {
    0, 81, 163, 244, 326, 407, 489, 570, 651, 732, 813, 894, 975, 1056, 1136, 1217, 1297, 1377, 1457, 1537, 1617,
    1696, 1775, 1854, 1933, 2012, 2090, 2168, 2246, 2324, 2401, 2478, 2555, 2632, 2708, 2784, 2860, 2935, 3010,
    3085, 3159, 3233, 3307, 3380, 3453, 3526, 3599, 3670, 3742, 3813, 3884, 3955, 4025, 4095, 4164, 4233, 4302,
    4370, 4438, 4505, 4572, 4639, 4705, 4771, 4836, 4901, 4966, 5030, 5094, 5157, 5220, 5282, 5344, 5406, 5467,
    5528, 5589, 5649, 5708, 5768, 5826, 5885, 5943, 6000, 6058, 6114, 6171, 6227, 6282, 6337, 6392, 6446, 6500,
    6554, 6607, 6660, 6712, 6764, 6815, 6867, 6917, 6968, 7018, 7068, 7117, 7166, 7214, 7262, 7310, 7358, 7405,
    7451, 7498, 7544, 7589, 7635, 7679, 7724, 7768, 7812, 7856, 7899, 7942, 7984, 8026, 8068, 8110, 8151, 8192
};

#define ATAN_SHIFT 5                    // 0x20 from one entry of FX_AtanTable_ to the next

s32 FX_ModS32(s32 a, s32 b)
{
    CP_SetDiv32_32(a, b);
    CP_WaitDiv();
    return CP_GetDivRemainder32();
}

void FX_DivAsync(fx32 numerator, fx32 denominator)
{
    CP_SetDiv64_32((u64)(u32)numerator << 32, denominator);
}

fx32 FX_GetSqrtResult()
{
    CP_WaitSqrt();
    return (CP_GetSqrtResult32() + 0x200) >> 10;
}

void FX_SqrtAsync(fx32 value)
{
    if (value > 0)
        CP_SetSqrt64((u64)value << 32);
    else
        CP_SetSqrt64(0);
}

void FX_InvAsync(fx32 denominator)
{
    CP_SetDiv64_32((u64)FX32(1) << 32, denominator);
}

fx32 FX_GetDivResult()
{
    CP_WaitDiv();
    return (fx32)((fx64c)(CP_GetDivResult64() + 0x80000) >> 20);
}

fx64c FX_GetDivResultFx64c()
{
    CP_WaitDiv();
    return CP_GetDivResult64();
}

fx32 FX_InvSqrt(fx32 value)
{
    if (value <= 0)
        return 0;
    FX_InvAsync(value);
    FX_SqrtAsync(value);
    fx64c inverse = FX_GetDivResultFx64c();
    CP_WaitSqrt();
    // The root has 22 binary places here.
    return (fx32)((inverse * CP_GetSqrtResult32() + ((fx64)1 << 41)) >> 42);
}

fx32 FX_Sqrt(fx32 value)
{
    if (value <= 0)
        return 0;
    CP_SetSqrt64((u64)value << 32);
    return FX_GetSqrtResult();
}

fx32 FX_Inv(fx32 denominator)
{
    FX_InvAsync(denominator);
    return FX_GetDivResult();
}

fx64c FX_DivFx64c(fx32 numerator, fx32 denominator)
{
    FX_DivAsync(numerator, denominator);
    CP_WaitDiv();
    return CP_GetDivResult64();
}

fx32 FX_Div(fx32 numerator, fx32 denominator)
{
    FX_DivAsync(numerator, denominator);
    return FX_GetDivResult();
}

// The table covers an eighth of a circle: the angle is counted from the nearest axis, up or down.
u16 FX_Atan2Idx(fx32 y, fx32 x)
{
    fx32 opposite;
    fx32 adjacent;
    s32 axis;
    bool up;
    if (y > 0) {
        if (x > 0) {
            if (x > y) {
                opposite = y;
                adjacent = x;
                axis = 0;
                up = true;
            } else if (x < y) {
                opposite = x;
                adjacent = y;
                axis = 0x4000;
                up = false;
            } else
                return 0x2000;
        } else if (x < 0) {
            x = -x;
            if (x < y) {
                opposite = x;
                adjacent = y;
                axis = 0x4000;
                up = true;
            } else if (x > y) {
                opposite = y;
                adjacent = x;
                axis = 0x8000;
                up = false;
            } else
                return 0x6000;
        } else
            return 0x4000;
    } else if (y < 0) {
        y = -y;
        if (x < 0) {
            x = -x;
            if (x > y) {
                opposite = y;
                adjacent = x;
                axis = -0x8000;
                up = true;
            } else if (x < y) {
                opposite = x;
                adjacent = y;
                axis = -0x4000;
                up = false;
            } else
                return 0xA000;
        } else if (x > 0) {
            if (x < y) {
                opposite = x;
                adjacent = y;
                axis = -0x4000;
                up = true;
            } else if (x > y) {
                opposite = y;
                adjacent = x;
                axis = 0;
                up = false;
            } else
                return 0xE000;
        } else
            return 0xC000;
    } else
        return x >= 0 ? 0 : 0x8000;

    if (adjacent == 0)
        return 0;
    s16 angle = FX_AtanTable_[FX_Div(opposite, adjacent) >> ATAN_SHIFT];
    return up ? axis + angle : axis - angle;
}

void FX_Init()
{
}
