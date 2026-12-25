#pragma once

// The parts of the DS SDK's fixed-point library the game's code uses.
#include "Types.hpp"

#define FX32(x) ((fx32)((x) * 4096))
#define FX16(x) ((fx16)((x) * 4096))

typedef s64 fx64c;      // 32.32 fixed point: what the hardware's divider gives

struct VecFx32 {
    fx32 x;
    fx32 y;
    fx32 z;
};

struct VecFx16 {
    fx16 x;
    fx16 y;
    fx16 z;
};

struct MtxFx22 {
    fx32 m[2][2];
};

struct MtxFx33 {
    fx32 m[3][3];
};

struct MtxFx43 {
    fx32 m[4][3];
};

struct MtxFx44 {
    fx32 m[4][4];
};

extern "C" {
void FX_Init();
extern const s16 FX_SinCosTable_[4096 * 2];     // sine and cosine in turns, 4096 steps to a full circle

extern const s16 FX_AtanTable_[129];         // angles of the slopes 0 to 1

fx32 FX_Div(fx32 numerator, fx32 denominator);
void FX_DivAsync(fx32 numerator, fx32 denominator);         // the hardware works it out while the program goes on
fx32 FX_GetDivResult();
fx64c FX_GetDivResultFx64c();
fx32 FX_Inv(fx32 denominator);
void FX_InvAsync(fx32 denominator);
fx64c FX_DivFx64c(fx32 numerator, fx32 denominator);
s32 FX_ModS32(s32 a, s32 b);                // whole numbers
fx32 FX_Sqrt(fx32 value);                   // 0 for what has no root; FX_InvSqrt the same
void FX_SqrtAsync(fx32 value);
fx32 FX_GetSqrtResult();
fx32 FX_InvSqrt(fx32 value);
u16 FX_Atan2Idx(fx32 y, fx32 x);
fx32 VEC_Mag(const VecFx32* v);
void VEC_Add(const VecFx32* a, const VecFx32* b, VecFx32* out);
void VEC_Subtract(const VecFx32* a, const VecFx32* b, VecFx32* out);
void VEC_Normalize(const VecFx32* v, VecFx32* out);
void VEC_CrossProduct(const VecFx32* a, const VecFx32* b, VecFx32* out);
fx32 VEC_DotProduct(const VecFx32* a, const VecFx32* b);
void VEC_Fx16Normalize(const VecFx16* v, VecFx16* out);
void VEC_Fx16CrossProduct(const VecFx16* a, const VecFx16* b, VecFx16* out);
fx32 VEC_Fx16DotProduct(const VecFx16* a, const VecFx16* b);
void MTX_Copy33To43_(const MtxFx33* m, MtxFx43* out);       // without a translation
void MTX_Copy43To44_(const MtxFx43* m, MtxFx44* out);
void MTX_Copy44To43_(const MtxFx44* m, MtxFx43* out);
void MTX_Concat33(const MtxFx33* a, const MtxFx33* b, MtxFx33* out);
void MTX_Concat43(const MtxFx43* a, const MtxFx43* b, MtxFx43* out);
void MTX_Concat44(const MtxFx44* a, const MtxFx44* b, MtxFx44* out);
void MTX_Identity22_(MtxFx22* m);
void MTX_Identity33(MtxFx33* m);
void MTX_Identity43_(MtxFx43* m);
void MTX_Identity44_(MtxFx44* m);
s32 MTX_Inverse43(const MtxFx43* m, MtxFx43* out);          // -1: it has none
void MTX_MultVec33(const VecFx32* v, const MtxFx33* m, VecFx32* out);
void MTX_MultVec43(const VecFx32* v, const MtxFx43* m, VecFx32* out);
void MTX_RotX33_(MtxFx33* m, fx32 sin, fx32 cos);
void MTX_RotY33_(MtxFx33* m, fx32 sin, fx32 cos);
void MTX_RotZ33_(MtxFx33* m, fx32 sin, fx32 cos);
void MTX_RotX43_(MtxFx43* m, fx32 sin, fx32 cos);
void MTX_RotY43_(MtxFx43* m, fx32 sin, fx32 cos);
void MTX_RotZ43_(MtxFx43* m, fx32 sin, fx32 cos);
void MTX_RotAxis33(MtxFx33* m, const VecFx32* axis, fx32 sin, fx32 cos);
void MTX_RotAxis43(MtxFx43* m, const VecFx32* axis, fx32 sin, fx32 cos);
void MTX_Scale43_(MtxFx43* m, fx32 x, fx32 y, fx32 z);
void MTX_ScaleApply33(const MtxFx33* m, MtxFx33* out, fx32 x, fx32 y, fx32 z);
void MTX_ScaleApply43(const MtxFx43* m, MtxFx43* out, fx32 x, fx32 y, fx32 z);
}

inline fx32 FX_Mul(fx32 a, fx32 b)
{
    return (fx32)(((fx64)a * b + 0x800) >> 12);
}

// Times what the divider gave.
inline fx32 FX_MulFx64c(fx32 a, fx64c b)
{
    return (fx32)((b * a + 0x80000000LL) >> 32);
}

// The library's own functions often don't round.
inline fx32 FX_MulDown(fx32 a, fx32 b)
{
    return (fx32)((fx64)a * b >> 12);
}

// Matrices stand to the right of vectors, which are rows. Nothing here is rounded.
inline fx32 MTXi_RowTimesColumn(fx32 x, fx32 y, fx32 z, const fx32 (*m)[3], s32 column)
{
    return (fx32)(((fx64)x * m[0][column] + (fx64)y * m[1][column] + (fx64)z * m[2][column]) >> 12);
}

inline void MTXi_ConcatRow(const fx32* row, const fx32 (*m)[3], fx32* out)
{
    fx32 x = row[0];
    fx32 y = row[1];
    fx32 z = row[2];
    out[0] = MTXi_RowTimesColumn(x, y, z, m, 0);
    out[1] = MTXi_RowTimesColumn(x, y, z, m, 1);
    out[2] = MTXi_RowTimesColumn(x, y, z, m, 2);
}

// Angles are 16 bits to a full circle.
inline fx16 FX_Sin(s16 angle)
{
    return FX_SinCosTable_[((u16)angle >> 4) * 2];
}

inline fx16 FX_Cos(s16 angle)
{
    return FX_SinCosTable_[((u16)angle >> 4) * 2 + 1];
}

// The same without a cast: the angle has to be 0 to 0xFFFF.
inline fx16 FX_SinIdx(s32 angle) { return FX_SinCosTable_[(angle >> 4) * 2]; }
inline fx16 FX_CosIdx(s32 angle) { return FX_SinCosTable_[(angle >> 4) * 2 + 1]; }
