// ov130
#include "Minigame/Picture.hpp"

namespace Minigame {

#define MATRIX_COUNT 32
#define NO_MATRIX (-1)
#define ATTR01_FLIP_X 0x10000000        // without a matrix
#define ATTR01_FLIP_Y 0x20000000

static inline bool isLast(const GXOamAttr* sprite)
{
    return sprite->attr3 == PICTURE_END;
}

static inline s32 signedX(const GXOamAttr* sprite)
{
    s32 x = sprite->x;
    return x >= 256 ? x - 512 : x;
}

static inline bool isOnScreen(s32 x, s32 y, s32 width, s32 height)
{
    return x + width >= 0 && x <= GX_LCD_WIDTH && y + height >= 0 && y <= GX_LCD_HEIGHT;
}

// matrix: its number, or NO_MATRIX.
static inline void setSprite(GXOamAttr* to, const GXOamAttr* from, s32 x, s32 y, s32 palette, s32 priority, s32 mode, s32 matrix)
{
    u32 attr01 = (from->attr01 & SPRITE_SIZE_MASK) | (y & 0xFF) | mode << 10 | from->mosaic << 12 | (x & 0x1FF) << 16;
    if (mode != GX_OAM_MODE_BITMAPOBJ)
        attr01 |= from->colorMode << 13;
    if (matrix == NO_MATRIX) {
        attr01 |= from->attr01 & (ATTR01_FLIP_X | ATTR01_FLIP_Y);
    } else {
        bool isDouble = from->effect != GX_OAM_EFFECT_AFFINE;
        attr01 |= matrix << 25 | (isDouble ? GX_OAM_EFFECT_AFFINE_DOUBLE : GX_OAM_EFFECT_AFFINE) << 8;
    }
    to->attr01 = attr01;
    to->attr2 = from->tile | priority << 10 | palette << 12;
}

static inline fx32 scaled(fx16 value, fx32 scale)
{
    return (value * scale + 0x800) >> 12;
}

static inline void setMatrix(MtxFx22& matrix, const GXOamAttr* sprite, s32 rotation, fx32 scaleX, fx32 scaleY)
{
    matrix.m[0][0] = scaled(FX_CosIdx(rotation), scaleX);
    matrix.m[0][1] = scaled(FX_SinIdx(rotation), scaleX);
    matrix.m[1][0] = -scaled(FX_SinIdx(rotation), scaleY);
    matrix.m[1][1] = scaled(FX_CosIdx(rotation), scaleY);
    if (sprite->attr01 & ATTR01_FLIP_X) {
        matrix.m[0][0] = -matrix.m[0][0];
        matrix.m[0][1] = -matrix.m[0][1];
    }
    if (sprite->attr01 & ATTR01_FLIP_Y) {
        matrix.m[1][0] = -matrix.m[1][0];
        matrix.m[1][1] = -matrix.m[1][1];
    }
}

s32 addMatrix(GXOamAttr* sprites, s32* matrixCount, const MtxFx22* matrix)
{
    s32 count = *matrixCount;
    u16 xx = matrix->m[0][0] >> 4;
    u16 xy = matrix->m[0][1] >> 4;
    u16 yx = matrix->m[1][0] >> 4;
    u16 yy = matrix->m[1][1] >> 4;
    for (s32 i = 0; i < count; i += 4) {
        if (sprites[i].attr3 == xx && sprites[i + 1].attr3 == xy && sprites[i + 2].attr3 == yx && sprites[i + 3].attr3 == yy)
            return i >> 2;
    }
    if (count >= SPRITE_COUNT)
        return -1;
    sprites[count].attr3 = matrix->m[0][0] >> 4;
    sprites[count + 1].attr3 = matrix->m[0][1] >> 4;
    sprites[count + 2].attr3 = matrix->m[1][0] >> 4;
    sprites[count + 3].attr3 = matrix->m[1][1] >> 4;
    s32 index = *matrixCount;
    *matrixCount = index + 4;
    return index >> 2;
}

void drawPicture(s32 screen, const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority, fx32 scaleX, fx32 scaleY,
                 s32 rotation, s32 mode)
{
    s32* spriteCount;
    s32* matrixCount;
    GXOamAttr* to;
    if (screen == TOP_SCREEN) {
        spriteCount = &topSpriteCount;
        matrixCount = &topMatrixCount;
        to = &topSprites[topSpriteCount];
    } else {
        spriteCount = &bottomSpriteCount;
        matrixCount = &bottomMatrixCount;
        to = &bottomSprites[bottomSpriteCount];
    }
    bool transformed = scaleX != FX32(1) || scaleY != FX32(1) || rotation != 0;
    for (const GXOamAttr* sprite = picture;; sprite++) {
        if (*spriteCount >= SPRITE_COUNT)
            return;
        s32 left = signedX(sprite);
        s32 top = (s8)sprite->y;
        s32 width = getSpriteWidth(sprite->shape, sprite->size);
        s32 height = getSpriteHeight(sprite->shape, sprite->size);
        if (transformed) {
            fx32 middleX = (left + (width >> 1)) << 12;
            fx32 middleY = (top + (height >> 1)) << 12;
            s32 halfWidth = width >> 1;
            s32 halfHeight = height >> 1;
            if (scaleX != FX32(1))
                middleX = FX_Div(middleX, scaleX);
            if (scaleY != FX32(1))
                middleY = FX_Div(middleY, scaleY);
            if (rotation != 0) {
                fx32 sin = FX_Sin(rotation);
                fx32 cos = FX_Cos(rotation);
                left = ((FX_Mul(cos, middleX) - FX_Mul(sin, middleY)) >> 12) - halfWidth;
                top = ((FX_Mul(cos, middleY) + FX_Mul(sin, middleX)) >> 12) - halfHeight;
            } else {
                left = (middleX >> 12) - halfWidth;
                top = (middleY >> 12) - halfHeight;
            }
            if (sprite->effect != GX_OAM_EFFECT_AFFINE) {
                width <<= 1;
                left -= halfWidth;
                height <<= 1;
                top -= halfHeight;
            }
        }
        left += x;
        top += y;
        if (rotation != 0 && width < height)
            width = height;
        if (isOnScreen(left, top, width, rotation != 0 ? width : height)) {
            s32 spritePalette = palette == OWN_PALETTE ? sprite->palette : palette;
            s32 spritePriority = priority == OWN_PRIORITY ? sprite->priority : priority;
            s32 spriteMode = mode > 0 ? mode : sprite->mode;
            s32 matrixID = NO_MATRIX;
            if (transformed) {
                MtxFx22 matrix;
                setMatrix(matrix, sprite, rotation, scaleX, scaleY);
                matrixID = addMatrix(to - *spriteCount, matrixCount, &matrix);
            }
            if (!transformed || matrixID != -1) {
                setSprite(to, sprite, left, top, spritePalette, spritePriority, spriteMode, matrixID);
                to++;
                (*spriteCount)++;
            }
        }
        if (isLast(sprite))
            return;
    }
}

void drawBottomPicture(const GXOamAttr* picture, s32 x, s32 y)
{
    drawPicture(BOTTOM_SCREEN, picture, x, y, OWN_PALETTE, OWN_PRIORITY, FX32(1), FX32(1), 0, OWN_MODE);
}

void drawBottomPicture(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority)
{
    drawPicture(BOTTOM_SCREEN, picture, x, y, palette, priority, FX32(1), FX32(1), 0, OWN_MODE);
}

GXOamAttr* drawSprite(s32 screen, const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, s32 rotation)
{
    s32* spriteCount;
    s32* matrixCount;
    GXOamAttr* to;
    if (screen == TOP_SCREEN) {
        spriteCount = &topSpriteCount;
        if (*spriteCount >= SPRITE_COUNT)
            return NULL;
        matrixCount = &topMatrixCount;
        to = &topSprites[*spriteCount];
    } else {
        spriteCount = &bottomSpriteCount;
        if (*spriteCount >= SPRITE_COUNT)
            return NULL;
        matrixCount = &bottomMatrixCount;
        to = &bottomSprites[*spriteCount];
    }
    bool transformed = scale != FX32(1) || rotation != 0;
    s32 left = signedX(sprite);
    s32 top = (s8)sprite->y;
    s32 width = getSpriteWidth(sprite->shape, sprite->size);
    s32 height = getSpriteHeight(sprite->shape, sprite->size);
    if (rotation != 0) {
        fx32 sin = FX_Sin(rotation);
        fx32 cos = FX_Cos(rotation);
        s32 middleX = left + (width >> 1);
        s32 middleY = top + (height >> 1);
        left = ((middleX * cos - middleY * sin) >> 12) - (width >> 1);
        top = ((middleY * cos + middleX * sin) >> 12) - (height >> 1);
    }
    if (transformed && sprite->effect != GX_OAM_EFFECT_AFFINE) {
        left -= width >> 1;
        top -= height >> 1;
        width <<= 1;
        height <<= 1;
    }
    left += x;
    top += y;
    if (rotation != 0) {
        if (width < height)
            width = height;
        height = width;
    }
    if (!isOnScreen(left, top, width, height))
        return NULL;
    if (palette == OWN_PALETTE)
        palette = sprite->palette;
    if (priority == OWN_PRIORITY)
        priority = sprite->priority;
    s32 matrixID = NO_MATRIX;
    if (transformed) {
        MtxFx22 matrix;
        setMatrix(matrix, sprite, rotation, scale, scale);
        matrixID = addMatrix(to - *spriteCount, matrixCount, &matrix);
        if (matrixID == -1)
            return NULL;
    }
    setSprite(to, sprite, left, top, palette, priority, sprite->mode, matrixID);
    (*spriteCount)++;
    return to;
}

void drawSprite(s32 screen, const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix)
{
    s32* spriteCount;
    s32* matrixCount;
    GXOamAttr* to;
    if (screen == TOP_SCREEN) {
        spriteCount = &topSpriteCount;
        if (*spriteCount >= SPRITE_COUNT)
            return;
        matrixCount = &topMatrixCount;
        to = &topSprites[*spriteCount];
    } else {
        spriteCount = &bottomSpriteCount;
        if (*spriteCount >= SPRITE_COUNT)
            return;
        matrixCount = &bottomMatrixCount;
        to = &bottomSprites[*spriteCount];
    }
    s32 left = signedX(sprite) + x;
    s32 top = (s8)sprite->y + y;
    s32 width = getSpriteWidth(sprite->shape, sprite->size);
    s32 height = getSpriteHeight(sprite->shape, sprite->size);
    if (matrix != NULL && sprite->effect != GX_OAM_EFFECT_AFFINE) {
        left -= width >> 1;
        top -= height >> 1;
        width <<= 1;
        height <<= 1;
    }
    if (!isOnScreen(left, top, width, height))
        return;
    if (palette == OWN_PALETTE)
        palette = sprite->palette;
    if (priority == OWN_PRIORITY)
        priority = sprite->priority;
    s32 matrixID = NO_MATRIX;
    if (matrix != NULL) {
        matrixID = addMatrix(to - *spriteCount, matrixCount, matrix);
        if (matrixID == -1)
            return;
    }
    setSprite(to, sprite, left, top, palette, priority, sprite->mode, matrixID);
    (*spriteCount)++;
}

}
