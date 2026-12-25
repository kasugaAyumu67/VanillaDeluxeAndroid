// ov130
#include "Minigame/Quaternion.hpp"

namespace Minigame {

const Quaternion identityQuaternion = { 0, 0, 0, FX32(1) };

void setRotationBetween(Quaternion* out, const Vec3& from, const Vec3& to)
{
    Vec3 axis = to;
    Vec3 start = from;
    if (!axis.normalizeSafe() || !start.normalizeSafe()) {
        *out = identityQuaternion;
        return;
    }
    fx32 root = FX_Sqrt((VEC_DotProduct(&start, &axis) + FX32(1)) * 2);     // twice the cosine of half the angle
    VecFx32 end = axis;
    axis = axis.cross(start, end);
    if (MATH_ABS(root) > 4) {
        fx32 factor = FX_Div(FX32(1), root);
        out->x = FX_Mul(axis.x, factor);
        out->y = FX_Mul(axis.y, factor);
        out->z = FX_Mul(axis.z, factor);
        out->w = root >> 1;
    } else {
        *out = identityQuaternion;
    }
}

void lerp(const Quaternion* a, const Quaternion* b, fx32 t, Quaternion* out)
{
    fx32 rest = FX32(1) - t;
    out->x = FX_Mul(a->x, rest) + FX_Mul(b->x, t);
    out->y = FX_Mul(a->y, rest) + FX_Mul(b->y, t);
    out->z = FX_Mul(a->z, rest) + FX_Mul(b->z, t);
    out->w = FX_Mul(a->w, rest) + FX_Mul(b->w, t);
}

void multiply(const Quaternion* a, const Quaternion* b, Quaternion* out)
{
    Quaternion q = *a;
    Quaternion r = *b;
    out->x = FX_Mul(q.w, r.x) + FX_Mul(q.x, r.w) + FX_Mul(q.y, r.z) - FX_Mul(q.z, r.y);
    out->y = FX_Mul(q.w, r.y) + FX_Mul(q.y, r.w) + FX_Mul(q.z, r.x) - FX_Mul(q.x, r.z);
    out->z = FX_Mul(q.w, r.z) + FX_Mul(q.z, r.w) + FX_Mul(q.x, r.y) - FX_Mul(q.y, r.x);
    out->w = FX_Mul(q.w, r.w) - FX_Mul(q.x, r.x) - FX_Mul(q.y, r.y) - FX_Mul(q.z, r.z);
}

void toMatrix(const Quaternion* quaternion, MtxFx43* matrix)
{
    toMatrix(quaternion, (MtxFx33*)matrix);
    matrix->m[3][0] = 0;
    matrix->m[3][1] = 0;
    matrix->m[3][2] = 0;
}

void toMatrix(const Quaternion* quaternion, MtxFx33* matrix)
{
    fx32 x = quaternion->x;
    fx32 y = quaternion->y;
    fx32 z = quaternion->z;
    fx32 w = quaternion->w;
    fx32 xx = FX_Mul(x, x);
    fx32 xy = FX_Mul(x, y);
    fx32 xz = FX_Mul(x, z);
    fx32 yy = FX_Mul(y, y);
    fx32 yz = FX_Mul(z, y);
    fx32 zz = FX_Mul(z, z);
    fx32 wx = FX_Mul(w, x);
    fx32 wy = FX_Mul(w, y);
    fx32 wz = FX_Mul(w, z);
    matrix->m[0][0] = FX32(1) - (yy + zz) * 2;
    matrix->m[0][1] = (xy + wz) * 2;
    matrix->m[0][2] = (xz - wy) * 2;
    matrix->m[1][0] = (xy - wz) * 2;
    matrix->m[1][1] = FX32(1) - (xx + zz) * 2;
    matrix->m[1][2] = (yz + wx) * 2;
    matrix->m[2][0] = (wy + xz) * 2;
    matrix->m[2][1] = (yz - wx) * 2;
    matrix->m[2][2] = FX32(1) - (xx + yy) * 2;
}

void Quaternion::normalize()
{
    fx32 factor = FX_InvSqrt(((s64)x * x + (s64)y * y + (s64)z * z + (s64)w * w) >> 12);
    x = FX_Mul(factor, x);
    y = FX_Mul(factor, y);
    z = FX_Mul(factor, z);
    w = FX_Mul(factor, w);
}

}
