#pragma once

#include "Minigame/Picture.hpp"

// ov127: how the games draw sprites and pictures (Minigame/Picture.hpp): only while there is a current game.
// OnLower and OnUpper: x and y are the screen's own.
// OnBoth: the two screens are one tall picture with the gap between them (screenGap). y is the lower screen's; what is seen on
// the upper one has y from -192 - screenGap to -screenGap - 1.
namespace Minigame {

enum ScreenSide {                       // not Display.hpp's Screen, which counts the other way round
    ON_BOTH = -1,
    ON_LOWER = 0,
    ON_UPPER = 1
};

void drawPictureOn(const GXOamAttr* picture, s32 x, s32 y, s32 side, s32 priority);
void drawSpriteOn(const GXOamAttr* sprite, s32 x, s32 y, s32 side, s32 priority);
void drawSpriteOn(const GXOamAttr* sprite, s32 x, s32 y, s32 side, s32 priority, const MtxFx22* matrix);

void drawPictureOnLower(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority);
void drawSpriteOnLower(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix);
void drawSpriteOnLower(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix);

void drawPictureOnUpper(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority);
GXOamAttr* drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, u16 rotation);
void drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix);
void drawSpriteOnUpper(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix);

void drawPictureOnBoth(const GXOamAttr* picture, s32 x, s32 y, s32 palette, s32 priority);
GXOamAttr* drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, fx32 scale, u16 rotation);
void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, s32 priority, const MtxFx22* matrix);
void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, s32 palette, const MtxFx22* matrix);
void drawSpriteOnBoth(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix);

// A picture on the lower screen whose sprites are each turned and scaled around their own middle. Its tiles are those of a
// screen without 3D: with 3D on both screens they are 0x200 further ahead.
void drawEachSprite(const GXOamAttr* picture, s32 x, s32 y, const MtxFx22* matrix);
void drawPictureSprite(const GXOamAttr* sprite, s32 x, s32 y, const MtxFx22* matrix);      // one of them

#define MAX_COPIED_SPRITES 16

// Copies a picture and adds tileOffset to its tiles; the number of its sprites.
s32 copyPicture(const GXOamAttr* picture, GXOamAttr* out, s32 tileOffset);

}
