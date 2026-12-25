#include "Nitro/Cp.hpp"
#include "Nitro/GxInternal.hpp"

#define REG_MTX_LOAD_4x4 G3_COMMAND(0x04000458)
#define REG_MTX_LOAD_4x3 G3_COMMAND(0x0400045C)

static inline void sendZeros(volatile u32& to, s32 count)
{
    for (s32 i = 0; i < count; i++)
        to = 0;
}

// The divider still has the mode that FX_InvAsync and FX_Div leave.
static inline void divideOneAsync(fx32 denominator)
{
    CP_SetDivNumerator64((u64)FX32(1) << 32);
    CP_SetDivDenominator64((u32)denominator);
}

static inline fx64c scaleFx64c(fx64c value, fx32 scaleW)
{
    return scaleW != FX32(1) ? value * scaleW / FX32(1) : value;
}

void G3i_LookAt_(const VecFx32* position, const VecFx32* up, const VecFx32* target, s32 draw, MtxFx43* out)
{
    VecFx32 back;                       // the camera's axes
    VecFx32 right;
    VecFx32 cameraUp;
    back.x = position->x - target->x;
    back.y = position->y - target->y;
    back.z = position->z - target->z;
    VEC_Normalize(&back, &back);
    VEC_CrossProduct(up, &back, &right);
    VEC_Normalize(&right, &right);
    VEC_CrossProduct(&back, &right, &cameraUp);
    if (draw) {
        G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
        REG_MTX_LOAD_4x3 = right.x;
        REG_MTX_LOAD_4x3 = cameraUp.x;
        REG_MTX_LOAD_4x3 = back.x;
        REG_MTX_LOAD_4x3 = right.y;
        REG_MTX_LOAD_4x3 = cameraUp.y;
        REG_MTX_LOAD_4x3 = back.y;
        REG_MTX_LOAD_4x3 = right.z;
        REG_MTX_LOAD_4x3 = cameraUp.z;
        REG_MTX_LOAD_4x3 = back.z;
    }
    fx32 x = -VEC_DotProduct(position, &right);
    fx32 y = -VEC_DotProduct(position, &cameraUp);
    fx32 z = -VEC_DotProduct(position, &back);
    if (draw) {
        REG_MTX_LOAD_4x3 = x;
        REG_MTX_LOAD_4x3 = y;
        REG_MTX_LOAD_4x3 = z;
    }
    if (out != NULL) {
        out->m[0][0] = right.x;
        out->m[0][1] = cameraUp.x;
        out->m[0][2] = back.x;
        out->m[1][0] = right.y;
        out->m[1][1] = cameraUp.y;
        out->m[1][2] = back.y;
        out->m[2][0] = right.z;
        out->m[2][1] = cameraUp.z;
        out->m[2][2] = back.z;
        out->m[3][0] = x;
        out->m[3][1] = y;
        out->m[3][2] = z;
    }
}

// The divider works on the next number while the last one is sent.
void G3i_OrthoW_(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 near, fx32 far, fx32 scaleW, s32 draw, MtxFx44* out)
{
    FX_InvAsync(right - left);
    if (draw)
        G3_MtxMode(GX_MTXMODE_PROJECTION);
    if (out != NULL) {
        out->m[0][1] = 0;
        out->m[0][2] = 0;
        out->m[0][3] = 0;
        out->m[1][0] = 0;
        out->m[1][2] = 0;
        out->m[1][3] = 0;
        out->m[2][0] = 0;
        out->m[2][1] = 0;
        out->m[2][3] = 0;
        out->m[3][3] = scaleW;
    }

    fx64c inverseX = FX_GetDivResultFx64c();
    divideOneAsync(top - bottom);
    inverseX = scaleFx64c(inverseX, scaleW);
    fx32 scale = FX_MulFx64c(FX32(2), inverseX);
    if (draw) {
        REG_MTX_LOAD_4x4 = scale;
        sendZeros(REG_MTX_LOAD_4x4, 4);
    }
    if (out != NULL)
        out->m[0][0] = scale;

    fx64c inverseY = FX_GetDivResultFx64c();
    divideOneAsync(near - far);
    inverseY = scaleFx64c(inverseY, scaleW);
    scale = FX_MulFx64c(FX32(2), inverseY);
    if (draw) {
        REG_MTX_LOAD_4x4 = scale;
        sendZeros(REG_MTX_LOAD_4x4, 4);
    }
    if (out != NULL)
        out->m[1][1] = scale;

    fx64c inverseZ = scaleFx64c(FX_GetDivResultFx64c(), scaleW);
    scale = FX_MulFx64c(FX32(2), inverseZ);
    if (draw) {
        REG_MTX_LOAD_4x4 = scale;
        sendZeros(REG_MTX_LOAD_4x4, 1);
    }
    if (out != NULL)
        out->m[2][2] = scale;

    fx32 x = FX_MulFx64c(-(right + left), inverseX);
    fx32 y = FX_MulFx64c(-(top + bottom), inverseY);
    fx32 z = FX_MulFx64c(far + near, inverseZ);
    if (draw) {
        REG_MTX_LOAD_4x4 = x;
        REG_MTX_LOAD_4x4 = y;
        REG_MTX_LOAD_4x4 = z;
        REG_MTX_LOAD_4x4 = scaleW;
    }
    if (out != NULL) {
        out->m[3][0] = x;
        out->m[3][1] = y;
        out->m[3][2] = z;
    }
}

void G3i_PerspectiveW_(fx32 fovySin, fx32 fovyCos, fx32 aspect, fx32 near, fx32 far, fx32 scaleW, s32 draw, MtxFx44* out)
{
    fx32 scaleY = FX_Div(fovyCos, fovySin);
    if (scaleW != FX32(1))
        scaleY = scaleY * scaleW / FX32(1);
    CP_SetDivNumerator64((u64)(u32)scaleY << 32);
    CP_SetDivDenominator64((u32)aspect);
    if (draw)
        G3_MtxMode(GX_MTXMODE_PROJECTION);
    if (out != NULL) {
        out->m[0][1] = 0;
        out->m[0][2] = 0;
        out->m[0][3] = 0;
        out->m[1][0] = 0;
        out->m[1][2] = 0;
        out->m[1][3] = 0;
        out->m[2][0] = 0;
        out->m[2][1] = 0;
        out->m[2][3] = -scaleW;
        out->m[3][0] = 0;
        out->m[3][1] = 0;
        out->m[3][3] = 0;
    }

    fx32 scaleX = FX_GetDivResult();
    divideOneAsync(near - far);
    if (draw) {
        REG_MTX_LOAD_4x4 = scaleX;
        sendZeros(REG_MTX_LOAD_4x4, 4);
        REG_MTX_LOAD_4x4 = scaleY;
        sendZeros(REG_MTX_LOAD_4x4, 4);
    }
    if (out != NULL) {
        out->m[0][0] = scaleX;
        out->m[1][1] = scaleY;
    }

    fx64c inverseZ = scaleFx64c(FX_GetDivResultFx64c(), scaleW);
    fx32 scaleZ = FX_MulFx64c(far + near, inverseZ);
    fx32 z = FX_MulFx64c(FX_Mul(2 * near, far), inverseZ);
    if (draw) {
        REG_MTX_LOAD_4x4 = scaleZ;
        REG_MTX_LOAD_4x4 = -scaleW;
        sendZeros(REG_MTX_LOAD_4x4, 2);
        REG_MTX_LOAD_4x4 = z;
        sendZeros(REG_MTX_LOAD_4x4, 1);
    }
    if (out != NULL) {
        out->m[2][2] = scaleZ;
        out->m[3][2] = z;
    }
}
