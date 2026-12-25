// ov129
#include "Graphics/SpriteList.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Games/BobombTrampoline.hpp"

namespace Minigame {

static GXOamAttr blackBobomb1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 0, 0)
};

static GXOamAttr blackBobomb0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 2, 0)
};

static GXOamAttr pinkBobomb1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 0, 1)
};

static GXOamAttr pinkBobomb0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 2, 1)
};

static GXOamAttr bobombShadow[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 256, 0)
};

static GXOamAttr meltingBobomb11[] = {
    LAST_SPRITE(-8, -8, SPRITE_32X16, 136, 0)
};

static GXOamAttr meltingBobomb9[] = {
    LAST_SPRITE(-12, -8, SPRITE_32X16, 200, 0)
};

static GXOamAttr meltingBobomb10[] = {
    LAST_SPRITE(-12, -8, SPRITE_32X16, 200, 2)
};

static GXOamAttr meltingBobomb7[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X32, 132, 0)
};

static GXOamAttr meltingBobomb12[] = {
    LAST_SPRITE(-8, -8, SPRITE_32X16, 136, 2)
};

static GXOamAttr meltingBobomb16[] = {
    LAST_SPRITE(32, -8, SPRITE_8X8, 273, 0)
};

static GXOamAttr meltingBobomb8[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X32, 132, 2)
};

static GXOamAttr meltingBobomb5[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X32, 128, 0)
};

static GXOamAttr meltingBobomb6[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X32, 128, 2)
};

static GXOamAttr meltingBobomb15[] = {
    LAST_SPRITE(-4, -1, SPRITE_16X8, 172, 0)
};

static GXOamAttr meltingBobomb13[] = {
    SPRITE(-7, -1, SPRITE_16X8, 140, 0),
    LAST_SPRITE(9, -1, SPRITE_8X8, 142, 0)
};

static GXOamAttr meltingBobomb14[] = {
    SPRITE(-7, -1, SPRITE_16X8, 140, 2),
    LAST_SPRITE(9, -1, SPRITE_8X8, 142, 2)
};

static GXOamAttr lavaBlast0[] = {
    SPRITE(-8, -4, SPRITE_8X16 | SPRITE_FLIP_H, 321, 3),
    LAST_SPRITE(0, -4, SPRITE_8X16, 321, 3)
};

static GXOamAttr lavaBlast1[] = {
    SPRITE(-16, -14, SPRITE_16X32 | SPRITE_FLIP_H, 366, 3),
    LAST_SPRITE(0, -14, SPRITE_16X32, 366, 3)
};

static GXOamAttr lavaBlast5[] = {
    SPRITE(-26, 15, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 322, 3),
    SPRITE(-26, -19, SPRITE_16X16 | SPRITE_FLIP_H, 322, 3),
    SPRITE(10, 15, SPRITE_16X16 | SPRITE_FLIP_V, 322, 3),
    LAST_SPRITE(10, -19, SPRITE_16X16, 322, 3)
};

static GXOamAttr lavaBlast6[] = {
    SPRITE(-28, 28, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 354, 3),
    SPRITE(-28, -20, SPRITE_8X8 | SPRITE_FLIP_H, 354, 3),
    SPRITE(20, 28, SPRITE_8X8 | SPRITE_FLIP_V, 354, 3),
    LAST_SPRITE(20, -20, SPRITE_8X8, 354, 3)
};

static GXOamAttr meltingBobomb3[] = {
    SPRITE(-12, -2, SPRITE_8X8, 325, 0),
    SPRITE(-10, 0, SPRITE_8X8, 325, 0),
    SPRITE(3, -1, SPRITE_8X8, 325, 0),
    SPRITE(-8, -21, SPRITE_16X16, 0, 0),
    SPRITE(-8, -5, SPRITE_16X8, 64, 0),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 200, 0)
};

static GXOamAttr meltingBobomb4[] = {
    SPRITE(-12, -2, SPRITE_8X8, 325, 2),
    SPRITE(-10, 0, SPRITE_8X8, 325, 2),
    SPRITE(3, -1, SPRITE_8X8, 325, 2),
    SPRITE(-8, -21, SPRITE_16X16, 0, 2),
    SPRITE(-8, -5, SPRITE_16X8, 64, 2),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 200, 2)
};

static GXOamAttr meltingBobomb0[] = {
    SPRITE(8, -12, SPRITE_8X8, 325, 3),
    SPRITE(-15, -12, SPRITE_8X8, 325, 3),
    SPRITE(-4, 3, SPRITE_8X8, 325, 3),
    SPRITE(6, -5, SPRITE_8X8, 326, 3),
    SPRITE(-7, -1, SPRITE_8X8, 326, 3),
    SPRITE(-16, 0, SPRITE_8X8, 325, 3),
    SPRITE(4, 0, SPRITE_8X8, 324, 3),
    SPRITE(-8, -24, SPRITE_16X32, 0, 0),
    LAST_SPRITE(-10, -8, SPRITE_8X8, 324, 3)
};

static GXOamAttr lavaBlast3[] = {
    SPRITE(-32, 4, SPRITE_32X32 | SPRITE_FLIP_H, 384, 3),
    SPRITE(-32, -28, SPRITE_32X32 | SPRITE_FLIP_H, 362, 3),
    SPRITE(0, 4, SPRITE_32X32, 384, 3),
    SPRITE(0, -28, SPRITE_32X32, 362, 3),
    SPRITE(-48, -28, SPRITE_8X8, 325, 3),
    SPRITE(-8, 44, SPRITE_8X8, 325, 3),
    SPRITE(16, 20, SPRITE_8X8, 325, 3),
    SPRITE(40, -12, SPRITE_8X8, 325, 3),
    LAST_SPRITE(8, -36, SPRITE_8X8, 325, 3)
};

static GXOamAttr meltingBobomb2[] = {
    SPRITE(-11, -1, SPRITE_8X8, 325, 0),
    SPRITE(2, -2, SPRITE_8X8, 326, 0),
    SPRITE(-13, -2, SPRITE_8X8, 326, 0),
    SPRITE(-8, -22, SPRITE_16X16, 0, 0),
    SPRITE(-8, -6, SPRITE_16X8, 64, 0),
    SPRITE(11, -15, SPRITE_8X8, 325, 0),
    SPRITE(-3, 7, SPRITE_8X8, 325, 0),
    SPRITE(15, 5, SPRITE_8X8, 326, 0),
    SPRITE(-17, 6, SPRITE_8X8, 326, 0),
    SPRITE(-24, -10, SPRITE_8X8, 325, 0),
    SPRITE(3, -4, SPRITE_8X8, 324, 0),
    LAST_SPRITE(-17, -8, SPRITE_32X16, 192, 0)
};

static GXOamAttr meltingBobomb1[] = {
    SPRITE(-10, 4, SPRITE_8X8 | SPRITE_FLIP_H, 326, 3),
    SPRITE(-5, 1, SPRITE_8X8, 326, 3),
    SPRITE(-6, 4, SPRITE_8X8, 326, 3),
    SPRITE(0, 2, SPRITE_8X8, 325, 3),
    SPRITE(2, 2, SPRITE_8X8, 326, 3),
    SPRITE(13, -18, SPRITE_8X8, 325, 3),
    SPRITE(-21, -16, SPRITE_8X8, 325, 3),
    SPRITE(-4, -5, SPRITE_8X8, 325, 3),
    SPRITE(12, -11, SPRITE_8X8, 326, 3),
    SPRITE(-7, -1, SPRITE_8X8, 326, 3),
    SPRITE(-21, -3, SPRITE_8X8, 325, 3),
    SPRITE(14, -3, SPRITE_8X8, 324, 3),
    SPRITE(-8, -23, SPRITE_16X32, 0, 0),
    LAST_SPRITE(-14, -12, SPRITE_8X8, 324, 3)
};

static GXOamAttr lavaBlast4[] = {
    SPRITE(-18, 13, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 356, 3),
    SPRITE(-26, 13, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 358, 3),
    SPRITE(-18, 5, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 420, 3),
    SPRITE(-26, 5, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 422, 3),
    SPRITE(2, 13, SPRITE_16X16 | SPRITE_FLIP_V, 356, 3),
    SPRITE(18, 13, SPRITE_8X16 | SPRITE_FLIP_V, 358, 3),
    SPRITE(2, 5, SPRITE_16X8 | SPRITE_FLIP_V, 420, 3),
    SPRITE(18, 5, SPRITE_8X8 | SPRITE_FLIP_V, 422, 3),
    SPRITE(-18, -19, SPRITE_16X16 | SPRITE_FLIP_H, 356, 3),
    SPRITE(-26, -19, SPRITE_8X16 | SPRITE_FLIP_H, 358, 3),
    SPRITE(-18, -3, SPRITE_16X8 | SPRITE_FLIP_H, 420, 3),
    SPRITE(-26, -3, SPRITE_8X8 | SPRITE_FLIP_H, 422, 3),
    SPRITE(2, -19, SPRITE_16X16, 356, 3),
    SPRITE(18, -19, SPRITE_8X16, 358, 3),
    SPRITE(2, -3, SPRITE_16X8, 420, 3),
    LAST_SPRITE(18, -3, SPRITE_8X8, 422, 3)
};

static GXOamAttr lavaBlast2[] = {
    SPRITE(-16, -20, SPRITE_16X32 | SPRITE_FLIP_H, 327, 3),
    SPRITE(-24, -20, SPRITE_8X32 | SPRITE_FLIP_H, 329, 3),
    SPRITE(-16, 12, SPRITE_16X16 | SPRITE_FLIP_H, 455, 3),
    SPRITE(-24, 12, SPRITE_8X16 | SPRITE_FLIP_H, 457, 3),
    SPRITE(0, -20, SPRITE_16X32, 327, 3),
    SPRITE(16, -20, SPRITE_8X32, 329, 3),
    SPRITE(0, 12, SPRITE_16X16, 455, 3),
    SPRITE(16, 12, SPRITE_8X16, 457, 3),
    SPRITE(-8, 36, SPRITE_8X8, 326, 3),
    SPRITE(-32, 12, SPRITE_8X8, 326, 3),
    SPRITE(-24, -28, SPRITE_8X8, 326, 3),
    SPRITE(16, 12, SPRITE_8X8, 326, 3),
    SPRITE(-32, -12, SPRITE_8X8, 325, 3),
    SPRITE(0, 28, SPRITE_8X8, 325, 3),
    SPRITE(32, -4, SPRITE_8X8, 325, 3),
    SPRITE(16, -28, SPRITE_8X8, 325, 3),
    SPRITE(-24, 20, SPRITE_8X8, 324, 3),
    SPRITE(24, -4, SPRITE_8X8, 324, 3),
    LAST_SPRITE(8, -28, SPRITE_8X8, 324, 3)
};

static GXOamAttr trampolineShadow[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_ROTATED, 280, 6)
};

static GXOamAttr greenTrampoline[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_ROTATED, 273, 3)
};

static GXOamAttr redTrampoline[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_ROTATED, 280, 3)
};

GXOamAttr* BobombTrampoline::bombShadowPicture = bobombShadow;
GXOamAttr* BobombTrampoline::trampolinePictures[HALF_COUNT] = { redTrampoline, greenTrampoline };
GXOamAttr* BobombTrampoline::trampolineShadowPicture = trampolineShadow;

// Standing in two steps, with a burning fuse, flashing, about to blow up and the blast; then a Bob-omb that sinks into the
// metal, black and glowing in turn (the last one is empty), and its blast there.
const GXOamAttr* const BobombTrampoline::bombPictures[BOMB_PICTURE_COUNT] = {
    pinkBobomb0, pinkBobomb1, blackBobomb0, blackBobomb1, litPinkBobombPicture0, litPinkBobombPicture1,
    litBlackBobombPicture0, litBlackBobombPicture1, litGoldBobombPicture0, litGoldBobombPicture1,
    flashingPinkBobombPicture0, flashingPinkBobombPicture1, flashingBlackBobombPicture0,
    flashingBlackBobombPicture1, flashingGoldBobombPicture0, flashingGoldBobombPicture1, swollenPinkBobombPicture,
    swollenBlackBobombPicture, swollenGoldBobombPicture, bobombBlastPicture0, bobombBlastPicture1,
    bobombBlastPicture2, bobombBlastPicture3, bobombBlastPicture4, meltingBobomb0, meltingBobomb1, meltingBobomb2,
    meltingBobomb3, meltingBobomb4, meltingBobomb5, meltingBobomb6, meltingBobomb7, meltingBobomb8, meltingBobomb9,
    meltingBobomb10, meltingBobomb11, meltingBobomb12, meltingBobomb13, meltingBobomb14, meltingBobomb15,
    meltingBobomb16, lavaBlast0, lavaBlast1, lavaBlast2, lavaBlast3, lavaBlast4, lavaBlast5, lavaBlast6
};

}
