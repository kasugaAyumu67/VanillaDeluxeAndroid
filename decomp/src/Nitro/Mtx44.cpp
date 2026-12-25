#include "Nitro/Fx.hpp"

void MTX_Identity44_(MtxFx44* m)
{
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 4; column++)
            m->m[row][column] = row == column ? FX32(1) : 0;
    }
}

void MTX_Copy44To43_(const MtxFx44* m, MtxFx43* out)
{
    for (s32 row = 0; row < 4; row++) {
        out->m[row][0] = m->m[row][0];
        out->m[row][1] = m->m[row][1];
        out->m[row][2] = m->m[row][2];
    }
}

void MTX_Concat44(const MtxFx44* a, const MtxFx44* b, MtxFx44* out)
{
    MtxFx44 temporary;
    MtxFx44* to = out == b ? &temporary : out;
    for (s32 row = 0; row < 4; row++) {
        fx32 x = a->m[row][0];
        fx32 y = a->m[row][1];
        fx32 z = a->m[row][2];
        fx32 w = a->m[row][3];
        for (s32 column = 0; column < 4; column++) {
            to->m[row][column] = (fx32)(((fx64)x * b->m[0][column] + (fx64)y * b->m[1][column]
                                         + (fx64)z * b->m[2][column] + (fx64)w * b->m[3][column]) >> 12);
        }
    }
    if (to == &temporary)
        *out = temporary;
}
