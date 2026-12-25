// ov127
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/GameScene.hpp"

namespace Minigame {

#define TILE_MASK 0x3FF                 // in GXOamAttr::attr2
#define TILES_BEFORE_3D 0x200           // a screen's own sprite tiles start here; with 3D on both screens they start at 0

// How far down the upper screen begins.
static inline s32 toUpper(s32 y)
{
    return y + GX_LCD_HEIGHT + screenGap;
}

void drawSpriteOn(const GXOamAttr* sprite, s32 x, s32 y, s32 side, s32 priority, const MtxFx22* matrix)
{
    if (side == ON_BOTH)
        drawSpriteOnBoth(sprite, x, y, OWN_PALETTE, priority, matrix);
    else if (side == ON_LOWER)
        drawSpriteOnLower(sprite, x, y, OWN_PALETTE, priority, matrix);
    else
        drawSpriteOnUpper(sprite, x, y, OWN_PALETTE, priority, matrix);
}

void drawPictureOn(const GXOamAttr* picture, s32 x, s32 y, s32 side, s32 priority)
{
    if (side == ON_BOTH)
        drawPictureOnBoth(picture, x, y, OWN_PALETTE, priority);
    else if (side == ON_LOWER)
        drawPictureOnLower(picture, x, y, OWN_PALETTE, priority);
    else
        drawPictureOnUpper(picture, x, y, OWN_PALETTE, priority);
}

void drawSpriteOn(const GXOamAttr* sprite, s32 x, s32 y, s32 side, s32 priority)
{
    if (side == ON_BOTH)
        drawSpriteOnBoth(sprite, x, y, OWN_PALETTE, priority, NULL);
    else if (side == ON_LOWER)
        drawSpriteOnLower(sprite, x, y, OWN_PALETTE, priority, NULL);
    else
        drawSpriteOnUpper(sprite, x, y, OWN_PALETTE, priority, NULL);
}

void drawEachSprite(const GXOamAttr* picture, s32 x, s32 y, const MtxFx22* matrix)
{
    do {
        drawPictureSprite(picture, x, y, matrix);
    } while ((picture++)->attr3 != PICTURE_END);
}

void drawPictureSprite(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix)
{
    GXOamAttr copy = *sprite;
    if (currentGame != NULL && currentGame->get3DMode() == GameScene::DOUBLE_3D)
        copy.attr2 = (copy.attr2 & ~TILE_MASK) | (((sprite->attr2 & TILE_MASK) - TILES_BEFORE_3D) & TILE_MASK);
    drawSpriteOn(&copy, x, y, ON_LOWER, OWN_PRIORITY, matrix);
}

s32 copyPicture(const GXOamAttr* picture, GXOamAttr* out, s32 tileOffset)
{
    s32 count = 1;
    for (s32 i = 0; i < MAX_COPIED_SPRITES; i++) {
        out[i] = picture[i];
        out[i].attr2 = (out[i].attr2 & ~TILE_MASK) | ((tileOffset + (picture[i].attr2 & TILE_MASK)) & TILE_MASK);
        if (picture[i].attr3 == PICTURE_END)
            break;
        if (i == MAX_COPIED_SPRITES - 1) {
            out[i].attr3 = PICTURE_END;
            break;
        }
        count++;
    }
    return count;
}

// ---------------------------------------------------------------- the lower screen

void drawPictureOnLower(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority)
{
    if (currentGame != NULL)
        drawBottomPicture(picture, x, y, palette, priority);
}

void drawSpriteOnLower(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix)
{
    if (currentGame != NULL)
        drawSprite(BOTTOM_SCREEN, sprite, x, y, palette, priority, matrix);
}

void drawSpriteOnLower(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix)
{
    if (currentGame != NULL)
        drawSprite(BOTTOM_SCREEN, sprite, x, y, OWN_PALETTE, OWN_PRIORITY, matrix);
}

// ---------------------------------------------------------------- the upper screen

void drawPictureOnUpper(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority)
{
    if (currentGame != NULL)
        drawTopPicture(picture, x, y, palette, priority);
}

GXOamAttr* drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, u16 rotation)
{
    if (currentGame == NULL)
        return NULL;
    return drawSprite(TOP_SCREEN, sprite, x, y, palette, priority, scale, rotation);
}

void drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix)
{
    if (currentGame != NULL)
        drawSprite(TOP_SCREEN, sprite, x, y, palette, priority, matrix);
}

void drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix)
{
    if (currentGame != NULL)
        drawSprite(TOP_SCREEN, sprite, x, y, OWN_PALETTE, OWN_PRIORITY, matrix);
}

// ---------------------------------------------------------------- both as one

void drawPictureOnBoth(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority)
{
    if (currentGame == NULL)
        return;
    drawTopPicture(picture, x, toUpper(y), palette, priority);
    drawBottomPicture(picture, x, y, palette, priority);
}

GXOamAttr* drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, u16 rotation)
{
    if (currentGame == NULL)
        return NULL;
    if (y >= -GX_LCD_HEIGHT - 64 - screenGap && y < -screenGap)
        return drawSprite(TOP_SCREEN, sprite, x, toUpper(y), palette, priority, scale, rotation);
    if (y >= -64 && y < GX_LCD_HEIGHT)
        return drawSprite(BOTTOM_SCREEN, sprite, x, y, palette, priority, scale, rotation);
    return NULL;
}

void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix)
{
    if (currentGame == NULL)
        return;
    drawSprite(TOP_SCREEN, sprite, x, toUpper(y), palette, priority, matrix);
    drawSprite(BOTTOM_SCREEN, sprite, x, y, palette, priority, matrix);
}

void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, const MtxFx22* matrix)
{
    if (currentGame == NULL)
        return;
    drawSprite(TOP_SCREEN, sprite, x, toUpper(y), palette, OWN_PRIORITY, matrix);
    drawSprite(BOTTOM_SCREEN, sprite, x, y, palette, OWN_PRIORITY, matrix);
}

void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix)
{
    if (currentGame == NULL)
        return;
    drawSprite(TOP_SCREEN, sprite, x, toUpper(y), OWN_PALETTE, OWN_PRIORITY, matrix);
    drawSprite(BOTTOM_SCREEN, sprite, x, y, OWN_PALETTE, OWN_PRIORITY, matrix);
}

}
