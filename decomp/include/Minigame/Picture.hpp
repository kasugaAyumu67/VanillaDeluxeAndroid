#pragma once

#include "Minigame/Display.hpp"
#include "Nitro/Fx.hpp"

// Pictures: one or several sprites around a point, as a list of GXOamAttr whose last one has PICTURE_END in attr3.
namespace Minigame {

#define PICTURE_END 0xFFFF
#define OWN_PALETTE (-1)                // for the arguments that replace something of the picture's: what it has itself
#define OWN_PRIORITY (-1)
#define OWN_MODE (-1)

// scaleX and scaleY are how far the picture's pixels are apart on the screen's, so FX32(0.5) is twice as large. mode: GXOamMode.
void drawPicture(s32 screen, const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority, fx32 scaleX, fx32 scaleY,
                 s32 rotation, s32 mode);
void drawBottomPicture(const GXOamAttr* picture, s32 x, s32 y);
void drawBottomPicture(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority);

inline void drawTopPicture(const GXOamAttr* picture, s32 x, s32 y)
{
    drawPicture(TOP_SCREEN, picture, x, y, OWN_PALETTE, OWN_PRIORITY, FX32(1), FX32(1), 0, OWN_MODE);
}

inline void drawTopPicture(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority)
{
    drawPicture(TOP_SCREEN, picture, x, y, palette, priority, FX32(1), FX32(1), 0, OWN_MODE);
}

// For the functions that take a matrix. scale: how far the picture's pixels are apart, as above.
inline void setRotation(MtxFx22* matrix, u16 angle, fx32 scale)
{
    fx32 cos = FX_Mul(FX_Cos(angle), scale);
    fx32 sin = FX_Mul(FX_Sin(angle), scale);
    matrix->m[0][0] = cos;
    matrix->m[0][1] = sin;
    matrix->m[1][0] = -sin;
    matrix->m[1][1] = cos;
}

// Only the first sprite of a picture. The first returns what it wrote, NULL when nothing is to be seen.
GXOamAttr* drawSprite(s32 screen, const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, s32 rotation);
void drawSprite(s32 screen, const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix);

// The number of a matrix in the sprites' list, a new one if none is the same. -1: there are 32 already.
s32 addMatrix(GXOamAttr* sprites, s32* matrixCount, const MtxFx22* matrix);

}
