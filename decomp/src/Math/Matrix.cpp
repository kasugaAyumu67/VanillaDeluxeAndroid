#include "Math/Matrix.hpp"

const MtxFx43 kIdentity43 = { { { FX32(1), 0 }, { 0, FX32(1), 0 }, { 0, 0, FX32(1) }, { 0 } } };

namespace MTX {

void setRotationZ(MtxFx43& m, s16 angle)
{
    MTX_RotZ43_(&m, FX_Sin(angle), FX_Cos(angle));
}

void setRotationY(MtxFx43& m, s16 angle)
{
    MTX_RotY43_(&m, FX_Sin(angle), FX_Cos(angle));
}

void setRotationX(MtxFx43& m, s16 angle)
{
    MTX_RotX43_(&m, FX_Sin(angle), FX_Cos(angle));
}

void setRotation(MtxFx43& m, s16 x, s16 y, s16 z)
{
    MtxFx43 turn;
    if (y != 0)
        setRotationY(m, y);
    else
        m = kIdentity43;
    if (x != 0) {
        setRotationX(turn, x);
        MTX_Concat43(&turn, &m, &m);
    }
    if (z != 0) {
        setRotationZ(turn, z);
        MTX_Concat43(&turn, &m, &m);
    }
}

void setTranslation(MtxFx43& m, fx32 x, fx32 y, fx32 z)
{
    m.m[0][0] = 0x1000;
    m.m[0][1] = 0;
    m.m[0][2] = 0;
    m.m[1][0] = 0;
    m.m[1][1] = 0x1000;
    m.m[1][2] = 0;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = 0x1000;
    m.m[3][0] = x;
    m.m[3][1] = y;
    m.m[3][2] = z;
}

void rotateZ(MtxFx43& m, s16 angle)
{
    MtxFx43 turn;
    setRotationZ(turn, angle);
    MTX_Concat43(&turn, &m, &m);
}

void rotateY(MtxFx43& m, s16 angle)
{
    MtxFx43 turn;
    setRotationY(turn, angle);
    MTX_Concat43(&turn, &m, &m);
}

void rotateX(MtxFx43& m, s16 angle)
{
    MtxFx43 turn;
    setRotationX(turn, angle);
    MTX_Concat43(&turn, &m, &m);
}

void rotate(MtxFx43& m, s16 x, s16 y, s16 z)
{
    MtxFx43 turn;
    if (y != 0) {
        setRotationY(turn, y);
        MTX_Concat43(&turn, &m, &m);
    }
    if (x != 0) {
        setRotationX(turn, x);
        MTX_Concat43(&turn, &m, &m);
    }
    if (z != 0) {
        setRotationZ(turn, z);
        MTX_Concat43(&turn, &m, &m);
    }
}

void rotateReversed(MtxFx43& m, s16 x, s16 y, s16 z)
{
    MtxFx43 turn;
    if (z != 0) {
        setRotationZ(turn, z);
        MTX_Concat43(&turn, &m, &m);
    }
    if (y != 0) {
        setRotationY(turn, y);
        MTX_Concat43(&turn, &m, &m);
    }
    if (x != 0) {
        setRotationX(turn, x);
        MTX_Concat43(&turn, &m, &m);
    }
}

void scale(MtxFx43& m, fx32 x, fx32 y, fx32 z)
{
    MtxFx43 size;
    MTX_Scale43_(&size, x, y, z);
    MTX_Concat43(&size, &m, &m);
}

void translate(MtxFx43& m, fx32 x, fx32 y, fx32 z)
{
    MtxFx43 move;
    setTranslation(move, x, y, z);
    MTX_Concat43(&move, &m, &m);
}

}
