#include "Nitro/GxInternal.hpp"

void G3_MultMtx33(const MtxFx33* m)
{
    REG_GXFIFO = G3OP_MTX_MULT_3x3;
    MI_Copy36B(m, (void*)&REG_GXFIFO);
}

void G3_MultMtx43(const MtxFx43* m)
{
    REG_GXFIFO = G3OP_MTX_MULT_4x3;
    GX_SendFifo48B(m, &REG_GXFIFO);
}

void G3_LoadMtx43(const MtxFx43* m)
{
    REG_GXFIFO = G3OP_MTX_LOAD_4x3;
    GX_SendFifo48B(m, &REG_GXFIFO);
}

void G3_RotZ(fx32 sin, fx32 cos)
{
    volatile u32& value = G3_COMMAND(0x04000468);          // multiplies with a 3x3 matrix
    value = cos;
    value = sin;
    value = 0;
    value = -sin;
    value = cos;
    value = 0;
    value = 0;
    value = 0;
    value = FX32(1);
}

// Three words at a time: the FIFO's addresses are all the same.
void GX_SendFifo48B(const void* from, volatile u32* to)
{
    const VecFx32* rows = (const VecFx32*)from;
    for (s32 i = 0; i < 4; i++) {
        VecFx32 row = rows[i];
        to[0] = row.x;
        to[1] = row.y;
        to[2] = row.z;
    }
}
