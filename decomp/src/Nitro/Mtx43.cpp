#include "Nitro/Fx.hpp"
#include "Nitro/Mi.hpp"

void MTX_Identity43_(MtxFx43* m)
{
    m->m[0][0] = FX32(1);
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = FX32(1);
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = FX32(1);
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_Copy43To44_(const MtxFx43* m, MtxFx44* out)
{
    for (s32 row = 0; row < 4; row++) {
        fx32 x = m->m[row][0];
        fx32 y = m->m[row][1];
        fx32 z = m->m[row][2];
        out->m[row][0] = x;
        out->m[row][1] = y;
        out->m[row][2] = z;
        out->m[row][3] = row < 3 ? 0 : FX32(1);
    }
}

void MTX_Scale43_(MtxFx43* m, fx32 x, fx32 y, fx32 z)
{
    m->m[0][0] = x;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = y;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = z;
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_RotX43_(MtxFx43* m, fx32 sin, fx32 cos)
{
    m->m[0][0] = FX32(1);
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = cos;
    m->m[1][2] = sin;
    m->m[2][0] = 0;
    m->m[2][1] = -sin;
    m->m[2][2] = cos;
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_RotY43_(MtxFx43* m, fx32 sin, fx32 cos)
{
    m->m[0][0] = cos;
    m->m[0][1] = 0;
    m->m[0][2] = -sin;
    m->m[1][0] = 0;
    m->m[1][1] = FX32(1);
    m->m[1][2] = 0;
    m->m[2][0] = sin;
    m->m[2][1] = 0;
    m->m[2][2] = cos;
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_RotZ43_(MtxFx43* m, fx32 sin, fx32 cos)
{
    m->m[0][0] = cos;
    m->m[0][1] = sin;
    m->m[0][2] = 0;
    m->m[1][0] = -sin;
    m->m[1][1] = cos;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = FX32(1);
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_MultVec43(const VecFx32* v, const MtxFx43* m, VecFx32* out)
{
    fx32 x = v->x;
    fx32 y = v->y;
    fx32 z = v->z;
    out->x = MTXi_RowTimesColumn(x, y, z, m->m, 0) + m->m[3][0];
    out->y = MTXi_RowTimesColumn(x, y, z, m->m, 1) + m->m[3][1];
    out->z = MTXi_RowTimesColumn(x, y, z, m->m, 2) + m->m[3][2];
}

void MTX_Concat43(const MtxFx43* a, const MtxFx43* b, MtxFx43* out)
{
    MtxFx43 temporary;
    MtxFx43* to = out == b ? &temporary : out;
    for (s32 row = 0; row < 4; row++)
        MTXi_ConcatRow(a->m[row], b->m, to->m[row]);
    for (s32 column = 0; column < 3; column++)
        to->m[3][column] += b->m[3][column];
    if (to == &temporary)
        *out = temporary;
}

// a * d - b * c, what is left of a matrix without a row and a column
static inline fx64 minorOf(const MtxFx43* m, s32 row1, s32 row2, s32 column1, s32 column2)
{
    return (fx64)m->m[row1][column1] * m->m[row2][column2] - (fx64)m->m[row1][column2] * m->m[row2][column1];
}

s32 MTX_Inverse43(const MtxFx43* m, MtxFx43* out)
{
    MtxFx43 temporary;
    MtxFx43* to = out == m ? &temporary : out;

    fx32 minor00 = (fx32)((minorOf(m, 1, 2, 1, 2) + 0x800) >> 12);
    fx32 minor01 = (fx32)((minorOf(m, 1, 2, 0, 2) + 0x800) >> 12);
    fx32 minor02 = (fx32)((minorOf(m, 1, 2, 0, 1) + 0x800) >> 12);
    fx32 determinant = (fx32)(((fx64)m->m[0][0] * minor00 - (fx64)m->m[0][1] * minor01
                               + (fx64)m->m[0][2] * minor02 + 0x800) >> 12);
    if (determinant == 0)
        return -1;
    FX_InvAsync(determinant);

    fx32 minor10 = (fx32)(minorOf(m, 0, 2, 1, 2) >> 12);
    fx32 minor11 = (fx32)(minorOf(m, 0, 2, 0, 2) >> 12);
    fx32 minor12 = (fx32)(minorOf(m, 0, 2, 0, 1) >> 12);
    fx32 minor20 = (fx32)(minorOf(m, 0, 1, 1, 2) >> 12);
    fx32 minor21 = (fx32)(minorOf(m, 0, 1, 0, 2) >> 12);
    fx32 minor22 = (fx32)(minorOf(m, 0, 1, 0, 1) >> 12);
    fx32 inverse = FX_GetDivResult();
    to->m[0][0] = FX_MulDown(inverse, minor00);
    to->m[0][1] = -FX_MulDown(inverse, minor10);
    to->m[0][2] = FX_MulDown(inverse, minor20);
    to->m[1][0] = -FX_MulDown(inverse, minor01);
    to->m[1][1] = FX_MulDown(inverse, minor11);
    to->m[1][2] = -FX_MulDown(inverse, minor21);
    to->m[2][0] = FX_MulDown(inverse, minor02);
    to->m[2][1] = -FX_MulDown(inverse, minor12);
    to->m[2][2] = FX_MulDown(inverse, minor22);
    for (s32 column = 0; column < 3; column++)
        to->m[3][column] = -MTXi_RowTimesColumn(m->m[3][0], m->m[3][1], m->m[3][2], to->m, column);
    if (to == &temporary)
        MI_Copy48B(&temporary, out);
    return 0;
}

void MTX_RotAxis43(MtxFx43* m, const VecFx32* axis, fx32 sin, fx32 cos)
{
    MTX_RotAxis33((MtxFx33*)m, axis, sin, cos);
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void MTX_ScaleApply43(const MtxFx43* m, MtxFx43* out, fx32 x, fx32 y, fx32 z)
{
    MTX_ScaleApply33((const MtxFx33*)m, (MtxFx33*)out, x, y, z);
    out->m[3][0] = m->m[3][0];
    out->m[3][1] = m->m[3][1];
    out->m[3][2] = m->m[3][2];
}
