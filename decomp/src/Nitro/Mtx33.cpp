#include "Nitro/Fx.hpp"
#include "Nitro/Mi.hpp"

void MTX_Identity33(MtxFx33* m)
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
}

void MTX_Copy33To43_(const MtxFx33* m, MtxFx43* out)
{
    for (s32 row = 0; row < 3; row++) {
        for (s32 column = 0; column < 3; column++)
            out->m[row][column] = m->m[row][column];
    }
    out->m[3][0] = 0;
    out->m[3][1] = 0;
    out->m[3][2] = 0;
}

void MTX_RotX33_(MtxFx33* m, fx32 sin, fx32 cos)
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
}

void MTX_RotY33_(MtxFx33* m, fx32 sin, fx32 cos)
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
}

void MTX_RotZ33_(MtxFx33* m, fx32 sin, fx32 cos)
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
}

void MTX_MultVec33(const VecFx32* v, const MtxFx33* m, VecFx32* out)
{
    fx32 x = v->x;
    fx32 y = v->y;
    fx32 z = v->z;
    out->x = MTXi_RowTimesColumn(x, y, z, m->m, 0);
    out->y = MTXi_RowTimesColumn(x, y, z, m->m, 1);
    out->z = MTXi_RowTimesColumn(x, y, z, m->m, 2);
}

void MTX_Concat33(const MtxFx33* a, const MtxFx33* b, MtxFx33* out)
{
    MtxFx33 temporary;
    MtxFx33* to = out == b ? &temporary : out;
    for (s32 row = 0; row < 3; row++)
        MTXi_ConcatRow(a->m[row], b->m, to->m[row]);
    if (to == &temporary)
        *out = temporary;
}

void MTX_RotAxis33(MtxFx33* m, const VecFx32* axis, fx32 sin, fx32 cos)
{
    fx32 x = axis->x;
    fx32 y = axis->y;
    fx32 z = axis->z;
    fx32 rest = FX32(1) - cos;
    fx32 sinX = FX_MulDown(sin, x);
    fx32 sinY = FX_MulDown(sin, y);
    fx32 sinZ = FX_MulDown(sin, z);
    fx32 xy = (fx32)((fx64)rest * x * y >> 24);
    fx32 xz = (fx32)((fx64)rest * x * z >> 24);
    fx32 yz = (fx32)((fx64)rest * y * z >> 24);
    m->m[0][0] = (fx32)((fx64)x * x * rest >> 24) + cos;
    m->m[0][1] = xy + sinZ;
    m->m[0][2] = xz - sinY;
    m->m[1][0] = xy - sinZ;
    m->m[1][1] = (fx32)((fx64)y * y * rest >> 24) + cos;
    m->m[1][2] = yz + sinX;
    m->m[2][0] = xz + sinY;
    m->m[2][1] = yz - sinX;
    m->m[2][2] = (fx32)((fx64)z * z * rest >> 24) + cos;
}

void MTX_ScaleApply33(const MtxFx33* m, MtxFx33* out, fx32 x, fx32 y, fx32 z)
{
    for (s32 column = 0; column < 3; column++)
        out->m[0][column] = FX_MulDown(x, m->m[0][column]);
    for (s32 column = 0; column < 3; column++)
        out->m[1][column] = FX_MulDown(y, m->m[1][column]);
    for (s32 column = 0; column < 3; column++)
        out->m[2][column] = FX_MulDown(z, m->m[2][column]);
}
