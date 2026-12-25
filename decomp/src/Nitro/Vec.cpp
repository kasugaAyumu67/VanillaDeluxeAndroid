#include "Nitro/Cp.hpp"
#include "Nitro/Fx.hpp"

// Starts both parts of 1 / length: 2^56 / squared, and the root of 4 * squared.
static inline void startInverseLength(fx64 squared)
{
    CP_SetDiv64_64((u64)1 << 56, squared);
    CP_SetSqrt64(squared * 4);
}

// The two multiplied: 1 / length with 45 binary places more than the length has.
static inline s64 getInverseLength()
{
    CP_WaitSqrt();
    s32 root = CP_GetSqrtResult32();
    CP_WaitDiv();
    return CP_GetDivResult64() * root;
}

static inline fx32 timesInverseLength(s64 inverseLength, fx32 value)
{
    return (fx32)((inverseLength * value + ((s64)1 << 44)) >> 45);
}

void VEC_Fx16Normalize(const VecFx16* v, VecFx16* out)
{
    startInverseLength((fx64)(v->x * v->x) + v->y * v->y + v->z * v->z);
    s64 inverseLength = getInverseLength();
    out->x = timesInverseLength(inverseLength, v->x);
    out->y = timesInverseLength(inverseLength, v->y);
    out->z = timesInverseLength(inverseLength, v->z);
}

void VEC_Normalize(const VecFx32* v, VecFx32* out)
{
    startInverseLength((fx64)v->x * v->x + (fx64)v->y * v->y + (fx64)v->z * v->z);
    s64 inverseLength = getInverseLength();
    out->x = timesInverseLength(inverseLength, v->x);
    out->y = timesInverseLength(inverseLength, v->y);
    out->z = timesInverseLength(inverseLength, v->z);
}

fx32 VEC_Mag(const VecFx32* v)
{
    fx64 squared = (fx64)v->x * v->x + (fx64)v->y * v->y + (fx64)v->z * v->z;
    CP_SetSqrt64(squared * 4);
    CP_WaitSqrt();
    return ((fx32)CP_GetSqrtResult32() + 1) >> 1;
}

void VEC_Fx16CrossProduct(const VecFx16* a, const VecFx16* b, VecFx16* out)
{
    fx32 x = (a->y * b->z - a->z * b->y + 0x800) >> 12;
    fx32 y = (a->z * b->x - a->x * b->z + 0x800) >> 12;
    fx32 z = (a->x * b->y - a->y * b->x + 0x800) >> 12;
    out->x = x;
    out->y = y;
    out->z = z;
}

void VEC_CrossProduct(const VecFx32* a, const VecFx32* b, VecFx32* out)
{
    fx32 x = (fx32)(((fx64)a->y * b->z - (fx64)a->z * b->y + 0x800) >> 12);
    fx32 y = (fx32)(((fx64)a->z * b->x - (fx64)a->x * b->z + 0x800) >> 12);
    fx32 z = (fx32)(((fx64)a->x * b->y - (fx64)a->y * b->x + 0x800) >> 12);
    out->x = x;
    out->y = y;
    out->z = z;
}

fx32 VEC_Fx16DotProduct(const VecFx16* a, const VecFx16* b)
{
    fx32 xy = a->x * b->x + a->y * b->y;
    fx32 z = a->z * b->z + 0x800;
    return (fx32)(((fx64)xy + z) >> 12);
}

fx32 VEC_DotProduct(const VecFx32* a, const VecFx32* b)
{
    return (fx32)(((fx64)a->x * b->x + (fx64)a->y * b->y + (fx64)a->z * b->z + 0x800) >> 12);
}

void VEC_Subtract(const VecFx32* a, const VecFx32* b, VecFx32* out)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void VEC_Add(const VecFx32* a, const VecFx32* b, VecFx32* out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}
