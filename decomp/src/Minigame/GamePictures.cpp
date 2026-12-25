// ov127
#include "Graphics/SpriteList.hpp"
#include "Minigame/GamePictures.hpp"

namespace Minigame {

static GXOamAttr card25[] = {
    SPRITE(-4, -8, SPRITE_8X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 287, 0),
    LAST_SPRITE(-4, -24, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 415, 0)
};

static GXOamAttr card2[] = {
    SPRITE(-4, -24, SPRITE_8X32, 287, 0),
    LAST_SPRITE(-4, 8, SPRITE_8X16, 415, 0)
};

static GXOamAttr card1[] = {
    SPRITE(-8, -24, SPRITE_16X32, 4, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 132, 0)
};

static GXOamAttr card0[] = {
    SPRITE(-16, -24, SPRITE_32X32, 0, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 128, 0)
};

static GXOamAttr card23[] = {
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 0, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 128, 0)
};

static GXOamAttr card24[] = {
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 4, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 132, 0)
};

static GXOamAttr card43[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 30, 2),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card37[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 144, 2),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card26[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 6, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card36[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 140, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card35[] = {
    SPRITE(-7, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 138, 1),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card38[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 146, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card44[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 269, 1),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card39[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 150, 2),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card29[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 16, 2),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card30[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 18, 1),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card40[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 152, 1),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card28[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 12, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card27[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 10, 2),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card45[] = {
    SPRITE(-7, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 158, 1),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card31[] = {
    SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 22, 1),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card32[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 24, 1),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card41[] = {
    SPRITE(-7, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 156, 1),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card22[] = {
    SPRITE(-9, -16, SPRITE_16X32, 158, 1),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card21[] = {
    SPRITE(-16, -16, SPRITE_32X32, 269, 1),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card20[] = {
    SPRITE(-8, -16, SPRITE_16X32, 30, 2),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card19[] = {
    SPRITE(-16, -16, SPRITE_32X32, 265, 2),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card15[] = {
    SPRITE(-16, -16, SPRITE_32X32, 146, 2),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card16[] = {
    SPRITE(-8, -16, SPRITE_16X32, 150, 2),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card33[] = {
    SPRITE(-7, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 28, 1),
    SPRITE(-8, -8, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 278, 0),
    LAST_SPRITE(-8, -24, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 406, 0)
};

static GXOamAttr card17[] = {
    SPRITE(-16, -16, SPRITE_32X32, 152, 1),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card14[] = {
    SPRITE(-8, -16, SPRITE_16X32, 144, 2),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card13[] = {
    SPRITE(-16, -16, SPRITE_32X32, 140, 2),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card12[] = {
    SPRITE(-9, -16, SPRITE_16X32, 138, 1),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card11[] = {
    SPRITE(-17, -16, SPRITE_32X32, 134, 1),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card10[] = {
    SPRITE(-9, -16, SPRITE_16X32, 28, 1),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card9[] = {
    SPRITE(-16, -16, SPRITE_32X32, 24, 1),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card8[] = {
    SPRITE(-8, -16, SPRITE_16X32, 22, 1),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card7[] = {
    SPRITE(-16, -16, SPRITE_32X32, 18, 1),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card6[] = {
    SPRITE(-8, -16, SPRITE_16X32, 16, 2),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card5[] = {
    SPRITE(-16, -16, SPRITE_32X32, 12, 2),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card4[] = {
    SPRITE(-8, -16, SPRITE_16X32, 10, 2),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card3[] = {
    SPRITE(-16, -16, SPRITE_32X32, 6, 2),
    SPRITE(-16, -24, SPRITE_32X32, 274, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 402, 0)
};

static GXOamAttr card18[] = {
    SPRITE(-9, -16, SPRITE_16X32, 156, 1),
    SPRITE(-8, -24, SPRITE_16X32, 278, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 406, 0)
};

static GXOamAttr card34[] = {
    SPRITE(-15, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 134, 1),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

static GXOamAttr card42[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 265, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 274, 0),
    LAST_SPRITE(-16, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 402, 0)
};

GXOamAttr* cardPictures[46] = {
    card0, card1, card2, card3, card4, card5, card6, card7, card8, card9, card10, card11, card12, card13, card14,
    card15, card16, card17, card18, card19, card20, card21, card22, card23, card24, card25, card26, card27, card28,
    card29, card30, card31, card32, card33, card34, card35, card36, card37, card38, card39, card40, card41, card42,
    card43, card44, card45
};

static GXOamAttr bet0[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 280, 1)
};

static GXOamAttr bet1[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 280, 0)
};

static GXOamAttr bet2[] = {
    SPRITE(-24, -24, SPRITE_32X32, 344, 0),
    SPRITE(8, -24, SPRITE_16X32, 348, 0),
    SPRITE(-24, 8, SPRITE_32X16, 472, 0),
    LAST_SPRITE(8, 8, SPRITE_16X16, 476, 0)
};

GXOamAttr* betPictures[3] = {
    bet0, bet1, bet2
};

static GXOamAttr exclamationSprites[] = {
    SPRITE(-4, -12, SPRITE_8X16, 429, 0),
    LAST_SPRITE(-4, 4, SPRITE_8X8, 493, 0)
};

GXOamAttr* exclamationPicture = exclamationSprites;

static GXOamAttr smallRoller0[] = {
    SPRITE(-16, -4, SPRITE_16X8 | SPRITE_FLIP_V, 296, 0),
    SPRITE(0, -4, SPRITE_16X8 | SPRITE_FLIP_V, 297, 0),
    LAST_SPRITE(16, -4, SPRITE_8X8, 270, 0)
};

static GXOamAttr smallRoller1[] = {
    SPRITE(-16, -4, SPRITE_16X8 | SPRITE_FLIP_V, 293, 0),
    SPRITE(0, -4, SPRITE_16X8 | SPRITE_FLIP_V, 294, 0),
    LAST_SPRITE(16, -4, SPRITE_8X8, 270, 0)
};

static GXOamAttr smallRoller2[] = {
    SPRITE(-16, -4, SPRITE_16X8 | SPRITE_FLIP_V, 290, 0),
    SPRITE(0, -4, SPRITE_16X8 | SPRITE_FLIP_V, 291, 0),
    LAST_SPRITE(16, -4, SPRITE_8X8, 270, 0)
};

static GXOamAttr smallRoller3[] = {
    SPRITE(-16, -4, SPRITE_16X8 | SPRITE_FLIP_V, 299, 0),
    SPRITE(0, -4, SPRITE_16X8 | SPRITE_FLIP_V, 300, 0),
    LAST_SPRITE(16, -4, SPRITE_8X8, 270, 0)
};

GXOamAttr* smallRollerPictures[4] = {
    smallRoller0, smallRoller1, smallRoller2, smallRoller3
};

static GXOamAttr largeRoller0[] = {
    SPRITE(-16, -16, SPRITE_16X16, 267, 0),
    SPRITE(-16, 0, SPRITE_16X8, 331, 0),
    SPRITE(0, -16, SPRITE_8X16, 268, 0),
    SPRITE(0, 0, SPRITE_8X8, 332, 0),
    SPRITE(8, -16, SPRITE_8X16, 269, 0),
    SPRITE(8, 0, SPRITE_8X8, 333, 0),
    SPRITE(16, -8, SPRITE_8X16, 302, 0),
    LAST_SPRITE(16, -16, SPRITE_8X8, 330, 0)
};

static GXOamAttr largeRoller1[] = {
    SPRITE(-16, -16, SPRITE_16X16, 264, 0),
    SPRITE(0, -16, SPRITE_8X16, 265, 0),
    SPRITE(8, -16, SPRITE_8X16, 266, 0),
    SPRITE(-16, 0, SPRITE_16X8, 331, 0),
    SPRITE(0, 0, SPRITE_16X8, 332, 0),
    SPRITE(16, 0, SPRITE_8X8, 334, 0),
    SPRITE(16, -8, SPRITE_8X8, 302, 0),
    LAST_SPRITE(16, -16, SPRITE_8X8, 330, 0)
};

static GXOamAttr largeRoller2[] = {
    SPRITE(-16, -16, SPRITE_16X16, 261, 0),
    SPRITE(0, -16, SPRITE_16X16, 262, 0),
    SPRITE(-16, 0, SPRITE_16X8, 331, 0),
    SPRITE(0, 0, SPRITE_16X8, 332, 0),
    SPRITE(16, 0, SPRITE_8X8, 334, 0),
    SPRITE(16, -8, SPRITE_8X8, 302, 0),
    LAST_SPRITE(16, -16, SPRITE_8X8, 330, 0)
};

static GXOamAttr largeRoller3[] = {
    SPRITE(-16, -16, SPRITE_16X16, 258, 0),
    SPRITE(0, -16, SPRITE_16X16, 259, 0),
    SPRITE(-16, 0, SPRITE_16X8, 331, 0),
    SPRITE(0, 0, SPRITE_16X8, 332, 0),
    SPRITE(16, 0, SPRITE_8X8, 334, 0),
    SPRITE(16, -8, SPRITE_8X8, 302, 0),
    LAST_SPRITE(16, -16, SPRITE_8X8, 330, 0)
};

GXOamAttr* largeRollerPictures[4] = {
    largeRoller0, largeRoller1, largeRoller2, largeRoller3
};

GXOamAttr flashingGoldBobombPicture1[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 12, 2)
};

GXOamAttr flashingGoldBobombPicture0[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 16, 2)
};

GXOamAttr flashingBlackBobombPicture1[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 12, 0)
};

GXOamAttr flashingBlackBobombPicture0[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 16, 0)
};

GXOamAttr flashingPinkBobombPicture1[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 12, 1)
};

GXOamAttr flashingPinkBobombPicture0[] = {
    LAST_SPRITE(-16, -20, SPRITE_32X32, 16, 1)
};

GXOamAttr swollenGoldBobombPicture[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 2)
};

GXOamAttr swollenPinkBobombPicture[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 1)
};

GXOamAttr swollenBlackBobombPicture[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 0)
};

GXOamAttr bobombBlastPicture2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 91, 5)
};

GXOamAttr bobombBlastPicture0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 222, 5)
};

GXOamAttr bobombBlastPicture1[] = {
    SPRITE(-16, -16, SPRITE_16X16, 220, 5),
    SPRITE(0, -16, SPRITE_16X16 | SPRITE_FLIP_H, 220, 5),
    SPRITE(-16, 0, SPRITE_16X16 | SPRITE_FLIP_V, 220, 5),
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 220, 5)
};

GXOamAttr bobombBlastPicture3[] = {
    SPRITE(-20, -17, SPRITE_8X16, 207, 5),
    SPRITE(-4, -19, SPRITE_8X8, 154, 5),
    SPRITE(3, -18, SPRITE_16X8, 29, 5),
    SPRITE(14, -5, SPRITE_8X8, 186, 5),
    SPRITE(-18, -19, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 250, 5),
    SPRITE(13, -11, SPRITE_8X8, 219, 5),
    SPRITE(-23, -6, SPRITE_8X8 | SPRITE_FLIP_H, 219, 5),
    SPRITE(12, 5, SPRITE_8X16 | SPRITE_FLIP_H, 400, 5),
    SPRITE(2, 13, SPRITE_16X8, 250, 5),
    SPRITE(-7, 19, SPRITE_8X8, 154, 5),
    SPRITE(-9, 16, SPRITE_8X8 | SPRITE_FLIP_V, 218, 5),
    SPRITE(-19, 7, SPRITE_8X16, 400, 5),
    LAST_SPRITE(-21, 1, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 186, 5)
};

GXOamAttr bobombBlastPicture4[] = {
    SPRITE(-19, -29, SPRITE_8X8, 218, 5),
    SPRITE(4, -30, SPRITE_8X8, 61, 5),
    SPRITE(12, -28, SPRITE_8X8, 219, 5),
    SPRITE(13, 11, SPRITE_8X8, 368, 5),
    SPRITE(-15, 17, SPRITE_8X8, 61, 5),
    SPRITE(17, 6, SPRITE_8X8 | SPRITE_FLIP_V, 219, 5),
    SPRITE(-27, -13, SPRITE_8X8, 218, 5),
    SPRITE(21, -9, SPRITE_8X8, 219, 5),
    SPRITE(-29, 2, SPRITE_8X8, 368, 5),
    SPRITE(-11, -31, SPRITE_8X8, 61, 5),
    SPRITE(20, -19, SPRITE_8X8 | SPRITE_FLIP_H, 218, 5),
    SPRITE(-2, 15, SPRITE_8X8 | SPRITE_FLIP_V, 218, 5),
    LAST_SPRITE(-24, 10, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 218, 5)
};

GXOamAttr blackBobombPicture1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 0, 0)
};

GXOamAttr blackBobombPicture0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 2, 0)
};

GXOamAttr pinkBobombPicture1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 0, 1)
};

GXOamAttr pinkBobombPicture0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 2, 1)
};

GXOamAttr litGoldBobombPicture1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 6, 2)
};

GXOamAttr litGoldBobombPicture0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 4, 2)
};

GXOamAttr litBlackBobombPicture1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 6, 0)
};

GXOamAttr litBlackBobombPicture0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 4, 0)
};

GXOamAttr litPinkBobombPicture1[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 6, 1)
};

GXOamAttr litPinkBobombPicture0[] = {
    LAST_SPRITE(-8, -20, SPRITE_16X32, 4, 1)
};

static GXOamAttr blast2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 320, 5)
};

static GXOamAttr blast0[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16, 256, 5)
};

static GXOamAttr blast1[] = {
    SPRITE(-16, -16, SPRITE_16X16, 258, 5),
    SPRITE(-16, 0, SPRITE_16X16 | SPRITE_FLIP_V, 258, 5),
    SPRITE(0, -16, SPRITE_16X16 | SPRITE_FLIP_H, 258, 5),
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 258, 5)
};

static GXOamAttr blast3[] = {
    SPRITE(-21, -17, SPRITE_8X16, 260, 5),
    SPRITE(-20, 7, SPRITE_8X16, 324, 5),
    SPRITE(-5, -19, SPRITE_8X8, 261, 5),
    SPRITE(2, -18, SPRITE_16X8, 262, 5),
    SPRITE(13, -5, SPRITE_8X8, 293, 5),
    SPRITE(1, 13, SPRITE_16X8, 357, 5),
    SPRITE(-22, 1, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 293, 5),
    SPRITE(-8, 19, SPRITE_8X8, 261, 5),
    SPRITE(-10, 16, SPRITE_8X8 | SPRITE_FLIP_V, 325, 5),
    SPRITE(-19, -19, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 357, 5),
    SPRITE(12, -11, SPRITE_8X8, 326, 5),
    SPRITE(11, 5, SPRITE_8X16 | SPRITE_FLIP_H, 324, 5),
    LAST_SPRITE(-24, -6, SPRITE_8X8 | SPRITE_FLIP_H, 326, 5)
};

static GXOamAttr blast4[] = {
    SPRITE(-19, -21, SPRITE_8X8, 325, 5),
    SPRITE(4, -22, SPRITE_8X8, 294, 5),
    SPRITE(12, -20, SPRITE_8X8, 326, 5),
    SPRITE(13, 19, SPRITE_8X8, 359, 5),
    SPRITE(-15, 25, SPRITE_8X8, 294, 5),
    SPRITE(17, 14, SPRITE_8X8 | SPRITE_FLIP_V, 326, 5),
    SPRITE(-27, -5, SPRITE_8X8, 325, 5),
    SPRITE(21, -1, SPRITE_8X8, 326, 5),
    SPRITE(-29, 10, SPRITE_8X8, 359, 5),
    SPRITE(-11, -23, SPRITE_8X8, 294, 5),
    SPRITE(20, -11, SPRITE_8X8 | SPRITE_FLIP_H, 325, 5),
    SPRITE(-2, 23, SPRITE_8X8 | SPRITE_FLIP_V, 325, 5),
    LAST_SPRITE(-24, 18, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 325, 5)
};

GXOamAttr* blastPictures[5] = {
    blast0, blast1, blast2, blast3, blast4
};

static GXOamAttr handValue4[] = {
    SPRITE(-32, -8, SPRITE_32X16, 256, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 260, 0)
};

static GXOamAttr handValue5[] = {
    SPRITE(-32, -8, SPRITE_32X16, 320, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 324, 0)
};

static GXOamAttr handValue3[] = {
    SPRITE(-32, -8, SPRITE_32X16, 192, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 196, 0)
};

static GXOamAttr handValue1[] = {
    SPRITE(-32, -8, SPRITE_32X16, 64, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 68, 0)
};

static GXOamAttr handValue2[] = {
    SPRITE(-32, -8, SPRITE_32X16, 128, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 132, 0)
};

static GXOamAttr handValue0[] = {
    SPRITE(-32, -8, SPRITE_32X16, 0, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 4, 0)
};

GXOamAttr* handValuePictures[6] = {
    handValue0, handValue1, handValue2, handValue3, handValue4, handValue5
};

static GXOamAttr handValuePanelSprites[] = {
    SPRITE(-36, -52, SPRITE_64X64, 8, 0),
    SPRITE(28, -52, SPRITE_8X32, 16, 0),
    SPRITE(28, -20, SPRITE_8X32, 144, 0),
    SPRITE(-36, 12, SPRITE_64X32, 264, 0),
    SPRITE(28, 12, SPRITE_8X32, 272, 0),
    SPRITE(-36, 44, SPRITE_32X8, 392, 0),
    SPRITE(-4, 44, SPRITE_32X8, 396, 0),
    LAST_SPRITE(28, 44, SPRITE_8X8, 400, 0)
};

GXOamAttr* handValuePanelPicture = handValuePanelSprites;

static GXOamAttr drawButton0[] = {
    SPRITE(-64, -8, SPRITE_32X16, 448, 0),
    SPRITE(-32, -8, SPRITE_32X16, 452, 0),
    SPRITE(0, -8, SPRITE_32X16, 456, 0),
    SPRITE(32, -8, SPRITE_32X16, 460, 0),
    SPRITE(-72, -16, SPRITE_8X32, 262, 0),
    SPRITE(64, -16, SPRITE_8X32, 264, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-48, -16, SPRITE_8X32, 263, 0),
    SPRITE(48, -16, SPRITE_8X32, 263, 0),
    SPRITE(-56, -16, SPRITE_8X32, 263, 0),
    SPRITE(56, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-64, -16, SPRITE_8X32, 263, 0)
};

static GXOamAttr drawButton1[] = {
    SPRITE(-64, -8, SPRITE_32X16, 384, 0),
    SPRITE(-32, -8, SPRITE_32X16, 388, 0),
    SPRITE(0, -8, SPRITE_32X16, 392, 0),
    SPRITE(32, -8, SPRITE_32X16, 396, 0),
    SPRITE(-72, -16, SPRITE_8X32, 262, 0),
    SPRITE(64, -16, SPRITE_8X32, 264, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-48, -16, SPRITE_8X32, 263, 0),
    SPRITE(48, -16, SPRITE_8X32, 263, 0),
    SPRITE(-56, -16, SPRITE_8X32, 263, 0),
    SPRITE(56, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-64, -16, SPRITE_8X32, 263, 0)
};

GXOamAttr* drawButtonPictures[2] = {
    drawButton0, drawButton1
};

static GXOamAttr smallDrawButton0[] = {
    SPRITE(-32, -8, SPRITE_32X16, 452, 0),
    SPRITE(0, -8, SPRITE_32X16, 456, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};

static GXOamAttr smallDrawButton1[] = {
    SPRITE(-32, -8, SPRITE_32X16, 388, 0),
    SPRITE(0, -8, SPRITE_32X16, 392, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};

GXOamAttr* smallDrawButtonPictures[2] = {
    smallDrawButton0, smallDrawButton1
};

static GXOamAttr smoke0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 457, 1)
};

static GXOamAttr smoke4[] = {
    SPRITE(-8, -8, SPRITE_8X8, 495, 1),
    LAST_SPRITE(-3, 0, SPRITE_8X8, 495, 1)
};

static GXOamAttr smoke1[] = {
    SPRITE(-8, -18, SPRITE_16X16, 267, 1),
    SPRITE(-16, -5, SPRITE_16X16 | SPRITE_FLIP_H, 267, 1),
    SPRITE(-2, -5, SPRITE_16X16 | SPRITE_FLIP_V, 267, 1),
    SPRITE(-11, -10, SPRITE_8X8, 494, 1),
    LAST_SPRITE(1, -9, SPRITE_8X8, 494, 1)
};

static GXOamAttr smoke2[] = {
    SPRITE(-12, -11, SPRITE_8X8, 494, 1),
    SPRITE(-6, 0, SPRITE_8X8, 495, 1),
    SPRITE(-3, -9, SPRITE_8X8, 494, 1),
    SPRITE(1, 0, SPRITE_8X8, 494, 1),
    SPRITE(-15, -1, SPRITE_8X8, 494, 1),
    SPRITE(-7, 5, SPRITE_8X8, 494, 1),
    SPRITE(2, -7, SPRITE_8X8, 494, 1),
    SPRITE(-11, -6, SPRITE_8X8, 495, 1),
    LAST_SPRITE(-6, -13, SPRITE_8X8, 495, 1)
};

static GXOamAttr smoke3[] = {
    SPRITE(-11, -9, SPRITE_8X8, 495, 1),
    SPRITE(-4, -15, SPRITE_8X8, 495, 1),
    SPRITE(-6, 0, SPRITE_8X8, 495, 1),
    SPRITE(2, -3, SPRITE_8X8, 495, 1),
    LAST_SPRITE(2, -11, SPRITE_8X8, 495, 1)
};

GXOamAttr* smokePictures[5] = {
    smoke0, smoke1, smoke2, smoke3, smoke4
};

static GXOamAttr gateTop0[] = {
    SPRITE(-8, -5, SPRITE_8X8, 28, 3),
    SPRITE(-16, -5, SPRITE_8X8, 28, 3),
    SPRITE(-24, -5, SPRITE_8X8, 28, 3),
    SPRITE(0, -5, SPRITE_8X8, 28, 3),
    SPRITE(8, -5, SPRITE_8X8, 28, 3),
    LAST_SPRITE(16, -5, SPRITE_8X8, 28, 3)
};

static GXOamAttr gateTop1[] = {
    SPRITE(-25, -8, SPRITE_16X8, 151, 3),
    SPRITE(-9, -8, SPRITE_8X8, 153, 3),
    SPRITE(9, -8, SPRITE_16X8 | SPRITE_FLIP_H, 151, 3),
    LAST_SPRITE(1, -8, SPRITE_8X8 | SPRITE_FLIP_H, 153, 3)
};

static GXOamAttr gateTop2[] = {
    SPRITE(-28, -16, SPRITE_8X16, 26, 3),
    SPRITE(20, -16, SPRITE_8X16, 26, 3),
    SPRITE(-16, -8, SPRITE_16X8, 204, 0),
    LAST_SPRITE(0, -8, SPRITE_16X8, 205, 0)
};

static GXOamAttr gateTop3[] = {
    SPRITE(24, -8, SPRITE_16X8, 151, 3),
    SPRITE(40, -8, SPRITE_8X8, 153, 3),
    SPRITE(-40, -8, SPRITE_16X8 | SPRITE_FLIP_H, 151, 3),
    SPRITE(-48, -8, SPRITE_8X8 | SPRITE_FLIP_H, 153, 3),
    SPRITE(-16, -8, SPRITE_16X8, 236, 0),
    LAST_SPRITE(0, -8, SPRITE_16X8, 237, 0)
};

static GXOamAttr gateTop4[] = {
    SPRITE(-32, -5, SPRITE_8X8, 28, 3),
    SPRITE(-40, -5, SPRITE_8X8, 28, 3),
    SPRITE(-48, -5, SPRITE_8X8, 28, 3),
    SPRITE(24, -5, SPRITE_8X8, 28, 3),
    SPRITE(32, -5, SPRITE_8X8, 28, 3),
    LAST_SPRITE(40, -5, SPRITE_8X8, 28, 3)
};

GXOamAttr* gateTopPictures[5] = {
    gateTop0, gateTop1, gateTop2, gateTop3, gateTop4
};

static GXOamAttr gate1[] = {
    SPRITE(-24, -12, SPRITE_16X32, 23, 3),
    LAST_SPRITE(8, -12, SPRITE_16X32 | SPRITE_FLIP_H, 23, 3)
};

static GXOamAttr gate0[] = {
    SPRITE(-24, -12, SPRITE_16X16, 20, 3),
    SPRITE(-8, -12, SPRITE_8X16, 22, 3),
    SPRITE(-24, 4, SPRITE_16X8, 84, 3),
    SPRITE(-8, 4, SPRITE_8X8, 86, 3),
    SPRITE(8, -12, SPRITE_16X16 | SPRITE_FLIP_H, 20, 3),
    SPRITE(0, -12, SPRITE_8X16 | SPRITE_FLIP_H, 22, 3),
    SPRITE(8, 4, SPRITE_16X8 | SPRITE_FLIP_H, 84, 3),
    LAST_SPRITE(0, 4, SPRITE_8X8 | SPRITE_FLIP_H, 86, 3)
};

static GXOamAttr gate2[] = {
    SPRITE(-27, -12, SPRITE_8X32, 31, 3),
    SPRITE(19, -12, SPRITE_8X32, 31, 3),
    SPRITE(-27, 20, SPRITE_8X8, 122, 3),
    LAST_SPRITE(19, 20, SPRITE_8X8, 122, 3)
};

static GXOamAttr gate3[] = {
    SPRITE(23, -12, SPRITE_16X32, 23, 3),
    SPRITE(39, -12, SPRITE_8X32, 25, 3),
    SPRITE(-39, -12, SPRITE_16X32 | SPRITE_FLIP_H, 23, 3),
    LAST_SPRITE(-47, -12, SPRITE_8X32 | SPRITE_FLIP_H, 25, 3)
};

static GXOamAttr gate4[] = {
    SPRITE(24, -12, SPRITE_16X16, 20, 3),
    SPRITE(40, -12, SPRITE_8X16, 22, 3),
    SPRITE(24, 4, SPRITE_16X8, 84, 3),
    SPRITE(40, 4, SPRITE_8X8, 86, 3),
    SPRITE(-40, -12, SPRITE_16X16 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-48, -12, SPRITE_8X16 | SPRITE_FLIP_H, 22, 3),
    SPRITE(-40, 4, SPRITE_16X8 | SPRITE_FLIP_H, 84, 3),
    LAST_SPRITE(-48, 4, SPRITE_8X8 | SPRITE_FLIP_H, 86, 3)
};

GXOamAttr* gatePictures[5] = {
    gate0, gate1, gate2, gate3, gate4
};

static GXOamAttr missed0[] = {
    SPRITE(24, -8, SPRITE_16X16, 24, 0),
    SPRITE(-40, -8, SPRITE_32X16, 0, 0),
    LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};

static GXOamAttr missed1[] = {
    SPRITE(24, -8, SPRITE_16X16, 26, 0),
    SPRITE(-40, -8, SPRITE_32X16, 0, 0),
    LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};

static GXOamAttr missed2[] = {
    SPRITE(24, -8, SPRITE_16X16, 28, 0),
    SPRITE(-40, -8, SPRITE_32X16, 0, 0),
    LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};

GXOamAttr* missedPictures[3] = {
    missed0, missed1, missed2
};

static GXOamAttr upArrowSprites[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 30, 0)
};

GXOamAttr* upArrowPicture = upArrowSprites;

static GXOamAttr trampolineMissed0[] = {
    SPRITE(-80, -8, SPRITE_32X16, 2, 0),
    SPRITE(-48, -8, SPRITE_32X16, 6, 0),
    LAST_SPRITE(-16, -8, SPRITE_16X16, 0, 0)
};

static GXOamAttr trampolineMissed1[] = {
    SPRITE(-16, -8, SPRITE_16X16, 64, 0),
    SPRITE(-80, -8, SPRITE_32X16, 2, 0),
    LAST_SPRITE(-48, -8, SPRITE_32X16, 6, 0)
};

static GXOamAttr trampolineMissed2[] = {
    SPRITE(-16, -8, SPRITE_16X16, 68, 0),
    SPRITE(-80, -8, SPRITE_32X16, 2, 0),
    LAST_SPRITE(-48, -8, SPRITE_32X16, 6, 0)
};

GXOamAttr* trampolineMissedPictures[3] = {
    trampolineMissed0, trampolineMissed1, trampolineMissed2
};

static GXOamAttr trampolineMarioSprites[] = {
    SPRITE(-15, -12, SPRITE_16X16, 73, 2),
    SPRITE(1, -12, SPRITE_8X16, 75, 2),
    SPRITE(-15, 4, SPRITE_16X8, 70, 2),
    LAST_SPRITE(1, 4, SPRITE_8X8, 72, 2)
};

GXOamAttr* trampolineMarioPicture = trampolineMarioSprites;

static GXOamAttr starIcon0[] = {
    SPRITE(-8, -9, SPRITE_16X16, 466, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 258, 0)
};

static GXOamAttr starIcon1[] = {
    SPRITE(-8, -9, SPRITE_16X16, 466, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 258, 2)
};

static GXOamAttr starIcon2[] = {
    SPRITE(-8, -9, SPRITE_16X16, 466, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 258, 1)
};

GXOamAttr* starIconPictures[3] = {
    starIcon0, starIcon1, starIcon2
};

static GXOamAttr marioIcon0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 194, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 0)
};

static GXOamAttr marioIcon1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 194, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 2)
};

static GXOamAttr marioIcon2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 194, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 1)
};

GXOamAttr* marioIconPictures[3] = {
    marioIcon0, marioIcon1, marioIcon2
};

static GXOamAttr turns0[] = {
    SPRITE(-64, -8, SPRITE_32X16, 128, 0),
    SPRITE(-32, -8, SPRITE_32X16, 132, 0),
    SPRITE(0, -8, SPRITE_32X16, 136, 0),
    LAST_SPRITE(32, -8, SPRITE_32X16, 140, 0)
};

static GXOamAttr turns1[] = {
    SPRITE(-64, -8, SPRITE_32X16, 192, 0),
    SPRITE(-32, -8, SPRITE_32X16, 196, 0),
    SPRITE(0, -8, SPRITE_32X16, 200, 0),
    LAST_SPRITE(32, -8, SPRITE_32X16, 204, 0)
};

GXOamAttr* turnsPictures[2] = {
    turns0, turns1
};

static GXOamAttr luigiIcon0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 196, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 0)
};

static GXOamAttr luigiIcon1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 196, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 2)
};

static GXOamAttr luigiIcon2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 196, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 1)
};

GXOamAttr* luigiIconPictures[3] = {
    luigiIcon0, luigiIcon1, luigiIcon2
};

static GXOamAttr spotlightSprites[] = {
    SPRITE(-64, -64, SPRITE_64X64, 24, 0),
    SPRITE(0, -64, SPRITE_64X64 | SPRITE_FLIP_H, 24, 0),
    SPRITE(-64, 0, SPRITE_64X64 | SPRITE_FLIP_V, 24, 0),
    LAST_SPRITE(0, 0, SPRITE_64X64 | SPRITE_FLIP_H | SPRITE_FLIP_V, 24, 0)
};

GXOamAttr* spotlightPicture = spotlightSprites;

static GXOamAttr flowerIcon0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 192, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 0)
};

static GXOamAttr flowerIcon1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 192, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 2)
};

static GXOamAttr flowerIcon2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 192, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 1)
};

GXOamAttr* flowerIconPictures[3] = {
    flowerIcon0, flowerIcon1, flowerIcon2
};

static GXOamAttr mushroomIcon0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 468, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 0)
};

static GXOamAttr mushroomIcon1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 468, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 2)
};

static GXOamAttr mushroomIcon2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 468, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 1)
};

GXOamAttr* mushroomIconPictures[3] = {
    mushroomIcon0, mushroomIcon1, mushroomIcon2
};

static GXOamAttr cloudIcon0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 470, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 0)
};

static GXOamAttr cloudIcon1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 470, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 2)
};

static GXOamAttr cloudIcon2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 470, 1),
    LAST_SPRITE(-16, -8, SPRITE_32X16, 290, 1)
};

GXOamAttr* cloudIconPictures[3] = {
    cloudIcon0, cloudIcon1, cloudIcon2
};

static GXOamAttr toad3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 136, 0)
};

static GXOamAttr toad6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 128, 0)
};

static GXOamAttr toad1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 0)
};

static GXOamAttr toad2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 132, 0)
};

static GXOamAttr toad4[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 128, 0)
};

static GXOamAttr toad5[] = {
    LAST_SPRITE(-16, -14, SPRITE_32X32, 0, 0)
};

static GXOamAttr toad0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 0)
};

static GXOamAttr toad20[] = {
    LAST_SPRITE(-20, -16, SPRITE_32X32 | SPRITE_FLIP_H, 132, 0)
};

static GXOamAttr toad13[] = {
    LAST_SPRITE(-16, -18, SPRITE_32X32, 0, 0)
};

static GXOamAttr toad18[] = {
    LAST_SPRITE(-10, -16, SPRITE_32X32, 132, 0)
};

static GXOamAttr toad10[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 136, 0)
};

static GXOamAttr toad9[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 132, 0)
};

static GXOamAttr toad8[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 8, 0)
};

static GXOamAttr toad7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 4, 0)
};

static GXOamAttr toad11[] = {
    SPRITE(-16, -16, SPRITE_32X16, 12, 0),
    SPRITE(-16, 0, SPRITE_32X8, 76, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X8, 108, 0)
};

static GXOamAttr toad12[] = {
    SPRITE(-16, 7, SPRITE_32X8, 108, 0),
    SPRITE(-17, -17, SPRITE_32X16, 0, 0),
    LAST_SPRITE(-17, -1, SPRITE_32X8, 64, 0)
};

static GXOamAttr toad19[] = {
    SPRITE(-17, -16, SPRITE_32X16 | SPRITE_FLIP_H, 128, 0),
    SPRITE(-17, 0, SPRITE_32X8 | SPRITE_FLIP_H, 192, 0),
    LAST_SPRITE(-4, 8, SPRITE_16X8 | SPRITE_FLIP_H, 228, 0)
};

static GXOamAttr toad15[] = {
    SPRITE(-16, -16, SPRITE_32X16, 140, 0),
    SPRITE(-16, 0, SPRITE_32X8, 204, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X8, 236, 0)
};

static GXOamAttr toad17[] = {
    SPRITE(-13, -16, SPRITE_32X16, 128, 0),
    SPRITE(-13, 0, SPRITE_32X8, 192, 0),
    LAST_SPRITE(-10, 8, SPRITE_16X8, 228, 0)
};

static GXOamAttr toad14[] = {
    SPRITE(-15, -17, SPRITE_32X16, 0, 0),
    SPRITE(-15, -1, SPRITE_32X8, 64, 0),
    SPRITE(-8, 6, SPRITE_16X8, 237, 0),
    LAST_SPRITE(8, 7, SPRITE_8X8, 239, 0)
};

static GXOamAttr toad16[] = {
    SPRITE(-16, -15, SPRITE_32X16, 0, 0),
    SPRITE(-16, 1, SPRITE_32X8, 64, 0),
    SPRITE(-8, 9, SPRITE_8X8, 109, 0),
    LAST_SPRITE(0, 9, SPRITE_8X8, 238, 0)
};

GXOamAttr* toadPictures[21] = {
    toad0, toad1, toad2, toad3, toad4, toad5, toad6, toad7, toad8, toad9, toad10, toad11, toad12, toad13, toad14,
    toad15, toad16, toad17, toad18, toad19, toad20
};

static GXOamAttr toadCloud0[] = {
    SPRITE(-23, -16, SPRITE_16X16, 270, 5),
    SPRITE(-12, -12, SPRITE_16X16, 272, 5),
    SPRITE(4, -12, SPRITE_8X16, 274, 5),
    SPRITE(-12, 4, SPRITE_16X8, 336, 5),
    SPRITE(4, 4, SPRITE_8X8, 338, 5),
    SPRITE(-4, -23, SPRITE_16X16, 268, 5),
    SPRITE(1, -17, SPRITE_16X16, 272, 5),
    SPRITE(17, -17, SPRITE_8X16, 274, 5),
    SPRITE(1, -1, SPRITE_16X8, 336, 5),
    SPRITE(17, -1, SPRITE_8X8, 338, 5),
    LAST_SPRITE(-14, -19, SPRITE_16X16, 270, 5)
};

static GXOamAttr toadCloud1[] = {
    SPRITE(-8, -13, SPRITE_16X16, 270, 5),
    SPRITE(-24, -22, SPRITE_16X16, 268, 5),
    SPRITE(1, -23, SPRITE_8X8, 332, 5),
    SPRITE(7, -19, SPRITE_16X16, 270, 5),
    SPRITE(-13, -28, SPRITE_16X16 | SPRITE_FLIP_V, 268, 5),
    SPRITE(-15, -25, SPRITE_16X16, 272, 5),
    SPRITE(1, -25, SPRITE_8X16, 274, 5),
    SPRITE(-15, -9, SPRITE_16X8, 336, 5),
    LAST_SPRITE(1, -9, SPRITE_8X8, 338, 5)
};

static GXOamAttr toadCloud2[] = {
    SPRITE(-7, -18, SPRITE_16X16, 268, 5),
    SPRITE(-22, -26, SPRITE_8X8, 332, 5),
    SPRITE(2, -31, SPRITE_8X8, 333, 5),
    SPRITE(9, -27, SPRITE_16X16, 268, 5),
    LAST_SPRITE(-10, -32, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 333, 5)
};

static GXOamAttr toadCloud3[] = {
    SPRITE(-2, -15, SPRITE_8X8, 332, 5),
    SPRITE(-21, -27, SPRITE_8X8, 333, 5),
    SPRITE(4, -31, SPRITE_8X8, 334, 5),
    SPRITE(12, -22, SPRITE_8X8, 333, 5),
    LAST_SPRITE(-10, -33, SPRITE_8X8, 334, 5)
};

GXOamAttr* toadCloudPictures[4] = {
    toadCloud0, toadCloud1, toadCloud2, toadCloud3
};

static GXOamAttr panelFront0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 0, 1)
};

static GXOamAttr panelFront2[] = {
    LAST_SPRITE(-4, -16, SPRITE_8X32, 6, 1)
};

static GXOamAttr panelFront1[] = {
    SPRITE(-8, -16, SPRITE_16X32, 4, 1),
    LAST_SPRITE(5, -16, SPRITE_8X32, 6, 1)
};

GXOamAttr* panelFrontPictures[3] = {
    panelFront0, panelFront1, panelFront2
};

static GXOamAttr panelBack0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 7, 1)
};

static GXOamAttr panelBack2[] = {
    LAST_SPRITE(-4, -16, SPRITE_8X32, 6, 1)
};

static GXOamAttr panelBack1[] = {
    SPRITE(-8, -16, SPRITE_16X32, 11, 1),
    LAST_SPRITE(5, -16, SPRITE_8X32, 6, 1)
};

GXOamAttr* panelBackPictures[3] = {
    panelBack0, panelBack1, panelBack2
};

static GXOamAttr turnCount3[] = {
    SPRITE(-8, -16, SPRITE_16X16, 18, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64, 28, 0)
};

static GXOamAttr turnCount4[] = {
    SPRITE(-8, -16, SPRITE_16X16, 20, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64, 28, 0)
};

static GXOamAttr turnCount2[] = {
    SPRITE(-8, -16, SPRITE_16X16, 16, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64, 28, 0)
};

static GXOamAttr turnCount0[] = {
    SPRITE(-8, -16, SPRITE_16X16, 13, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64, 28, 0)
};

static GXOamAttr turnCount1[] = {
    SPRITE(-4, -16, SPRITE_8X16, 15, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64, 28, 0)
};

GXOamAttr* turnCountPictures[5] = {
    turnCount0, turnCount1, turnCount2, turnCount3, turnCount4
};

static GXOamAttr wigglerFaceSprites[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 0, 0)
};

GXOamAttr* wigglerFacePicture = wigglerFaceSprites;

static GXOamAttr wigglerBlinkSprites[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 24, 0)
};

GXOamAttr* wigglerBlinkPicture = wigglerBlinkSprites;

static GXOamAttr wigglerFrownSprites[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 256, 0)
};

GXOamAttr* wigglerFrownPicture = wigglerFrownSprites;

static GXOamAttr wigglerAngry2[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 20, 5)
};

static GXOamAttr wigglerAngry1[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 20, 4)
};

static GXOamAttr wigglerAngry0[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 20, 0)
};

GXOamAttr* wigglerAngryPictures[3] = {
    wigglerAngry0, wigglerAngry1, wigglerAngry2
};

static GXOamAttr wigglerFuriousSprites[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64, 6, 1)
};

GXOamAttr* wigglerFuriousPicture = wigglerFuriousSprites;

static GXOamAttr wigglerBody11[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 5)
};

static GXOamAttr wigglerBody10[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 4)
};

static GXOamAttr wigglerBody9[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 0)
};

static GXOamAttr wigglerBody8[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 16, 5)
};

static GXOamAttr wigglerBody7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 16, 4)
};

static GXOamAttr wigglerBody6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 16, 0)
};

static GXOamAttr wigglerBody5[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 140, 5)
};

static GXOamAttr wigglerBody4[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 140, 4)
};

static GXOamAttr wigglerBody3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 140, 0)
};

static GXOamAttr wigglerBody2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 12, 5)
};

static GXOamAttr wigglerBody1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 12, 4)
};

static GXOamAttr wigglerBody0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 12, 0)
};

GXOamAttr* wigglerBodyPictures[12] = {
    wigglerBody0, wigglerBody1, wigglerBody2, wigglerBody3, wigglerBody4, wigglerBody5, wigglerBody6, wigglerBody7,
    wigglerBody8, wigglerBody9, wigglerBody10, wigglerBody11
};

static GXOamAttr wigglerSteam0[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 330, 3)
};

static GXOamAttr wigglerSteam1[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 266, 3)
};

GXOamAttr* wigglerSteamPictures[2] = {
    wigglerSteam0, wigglerSteam1
};

static GXOamAttr wigglerDrop2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 30, 3)
};

static GXOamAttr wigglerDrop1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 94, 3)
};

static GXOamAttr wigglerDrop0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 260, 3)
};

GXOamAttr* wigglerDropPictures[3] = {
    wigglerDrop0, wigglerDrop1, wigglerDrop2
};

static GXOamAttr wigglerOpenMouth0[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X64, 270, 0)
};

static GXOamAttr wigglerOpenMouth1[] = {
    LAST_SPRITE(-16, -24, SPRITE_32X64, 274, 1)
};

GXOamAttr* wigglerOpenMouthPictures[2] = {
    wigglerOpenMouth0, wigglerOpenMouth1
};

static GXOamAttr lakitu4[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 212, 1)
};

static GXOamAttr lakitu3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 84, 1)
};

static GXOamAttr lakitu2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 84, 1)
};

static GXOamAttr lakitu1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 144, 1)
};

static GXOamAttr lakitu0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 144, 1)
};

GXOamAttr* lakituPictures[5] = {
    lakitu0, lakitu1, lakitu2, lakitu3, lakitu4
};

static GXOamAttr marioHeadSprites[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 19, 4)
};

GXOamAttr* marioHeadPicture = marioHeadSprites;

static GXOamAttr downArrowsSprites[] = {
    SPRITE(-12, -20, SPRITE_16X32, 23, 0),
    SPRITE(4, -20, SPRITE_8X32, 25, 0),
    SPRITE(-12, 12, SPRITE_16X8, 26, 0),
    LAST_SPRITE(4, 12, SPRITE_8X8, 28, 0)
};

GXOamAttr* downArrowsPicture = downArrowsSprites;

static GXOamAttr brickPiece0[] = {
    SPRITE(-20, 4, SPRITE_8X8, 339, 4),
    SPRITE(-21, -5, SPRITE_8X8, 338, 4),
    SPRITE(8, -15, SPRITE_8X8, 338, 4),
    SPRITE(4, 11, SPRITE_8X8, 339, 4),
    SPRITE(-9, 7, SPRITE_8X8, 339, 4),
    SPRITE(-17, -11, SPRITE_8X8, 371, 4),
    SPRITE(7, 5, SPRITE_8X8, 338, 4),
    SPRITE(-17, 11, SPRITE_8X8, 338, 4),
    SPRITE(-21, -19, SPRITE_8X8, 338, 4),
    SPRITE(-2, -26, SPRITE_8X8, 338, 4),
    SPRITE(15, -8, SPRITE_8X8, 338, 4),
    SPRITE(4, -4, SPRITE_8X8, 339, 4),
    SPRITE(-4, -2, SPRITE_8X8, 371, 4),
    SPRITE(-10, -5, SPRITE_8X8, 339, 4),
    SPRITE(-14, -1, SPRITE_8X8, 371, 4),
    SPRITE(-3, 5, SPRITE_8X8, 339, 4),
    SPRITE(-8, -14, SPRITE_8X8, 339, 4),
    LAST_SPRITE(0, -11, SPRITE_8X8, 371, 4)
};

static GXOamAttr brickPiece1[] = {
    SPRITE(-21, 5, SPRITE_8X8, 338, 4),
    SPRITE(-3, -16, SPRITE_8X8, 339, 4),
    SPRITE(-11, 15, SPRITE_8X8, 338, 4),
    SPRITE(6, 6, SPRITE_8X8, 371, 4),
    SPRITE(-12, 3, SPRITE_8X8, 339, 4),
    SPRITE(7, 15, SPRITE_8X8, 338, 4),
    SPRITE(-16, 10, SPRITE_8X8, 338, 4),
    SPRITE(-23, -24, SPRITE_8X8, 338, 4),
    SPRITE(1, -26, SPRITE_8X8, 338, 4),
    SPRITE(16, -4, SPRITE_8X8, 338, 4),
    SPRITE(9, -5, SPRITE_8X8, 339, 4),
    SPRITE(-4, -3, SPRITE_8X8, 371, 4),
    SPRITE(-18, -14, SPRITE_8X8, 339, 4),
    SPRITE(-21, -3, SPRITE_8X8, 371, 4),
    SPRITE(-3, 10, SPRITE_8X8, 339, 4),
    SPRITE(-10, -22, SPRITE_8X8, 339, 4),
    LAST_SPRITE(5, -14, SPRITE_8X8, 371, 4)
};

static GXOamAttr brickPiece2[] = {
    SPRITE(-4, 0, SPRITE_8X8, 370, 4),
    SPRITE(20, -16, SPRITE_8X8, 370, 4),
    SPRITE(-8, -24, SPRITE_8X8, 370, 4),
    SPRITE(-1, 12, SPRITE_8X8, 338, 4),
    SPRITE(0, -9, SPRITE_8X8, 338, 4),
    SPRITE(-18, 8, SPRITE_8X8, 339, 4),
    SPRITE(11, 17, SPRITE_8X8, 338, 4),
    SPRITE(-30, -1, SPRITE_8X8, 338, 4),
    SPRITE(-17, -12, SPRITE_8X8, 338, 4),
    SPRITE(9, -16, SPRITE_8X8, 338, 4),
    SPRITE(14, 3, SPRITE_8X8, 338, 4),
    LAST_SPRITE(-12, -4, SPRITE_8X8, 339, 4)
};

static GXOamAttr brickPiece3[] = {
    SPRITE(12, -12, SPRITE_8X8, 338, 4),
    SPRITE(-26, -9, SPRITE_8X8, 370, 4),
    SPRITE(14, 6, SPRITE_8X8, 370, 4),
    SPRITE(-8, -29, SPRITE_8X8, 370, 4),
    SPRITE(-24, 13, SPRITE_8X8, 370, 4),
    SPRITE(-4, -12, SPRITE_8X8, 370, 4),
    SPRITE(-29, 3, SPRITE_8X8, 338, 4),
    SPRITE(-4, 12, SPRITE_8X8, 338, 4),
    SPRITE(-16, 19, SPRITE_8X8, 338, 4),
    SPRITE(-15, -7, SPRITE_8X8, 338, 4),
    SPRITE(5, 1, SPRITE_8X8, 338, 4),
    LAST_SPRITE(10, 19, SPRITE_8X8, 338, 4)
};

static GXOamAttr brickPiece4[] = {
    SPRITE(11, 16, SPRITE_8X8, 370, 4),
    SPRITE(-13, 16, SPRITE_8X8, 370, 4),
    SPRITE(-17, 6, SPRITE_8X8, 370, 4),
    SPRITE(11, 3, SPRITE_8X8, 370, 4),
    SPRITE(-8, 0, SPRITE_8X8, 370, 4),
    SPRITE(1, -10, SPRITE_8X8, 370, 4),
    SPRITE(-10, -20, SPRITE_8X8, 370, 4),
    LAST_SPRITE(6, 9, SPRITE_8X8, 338, 4)
};

static GXOamAttr brickPiece5[] = {
    SPRITE(-4, -11, SPRITE_8X8, 370, 4),
    SPRITE(12, 12, SPRITE_8X8, 370, 4),
    SPRITE(-10, 7, SPRITE_8X8, 370, 4),
    SPRITE(-21, -6, SPRITE_8X8, 370, 4),
    LAST_SPRITE(4, -3, SPRITE_8X8, 370, 4)
};

GXOamAttr* brickPiecePictures[6] = {
    brickPiece0, brickPiece1, brickPiece2, brickPiece3, brickPiece4, brickPiece5
};

static GXOamAttr bag0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 404, 2)
};

static GXOamAttr bag1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 400, 2)
};

GXOamAttr* bagPictures[2] = {
    bag0, bag1
};

static GXOamAttr coin5[] = {
    LAST_SPRITE(-9, -16, SPRITE_16X32 | SPRITE_FLIP_H, 392, 3)
};

static GXOamAttr coin4[] = {
    LAST_SPRITE(-4, -16, SPRITE_8X32 | SPRITE_FLIP_H, 394, 3)
};

static GXOamAttr coin3[] = {
    LAST_SPRITE(-4, -16, SPRITE_8X32, 395, 3)
};

static GXOamAttr coin2[] = {
    LAST_SPRITE(-4, -16, SPRITE_8X32, 394, 3)
};

static GXOamAttr coin1[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 392, 3)
};

static GXOamAttr coin0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 388, 3)
};

GXOamAttr* coinPictures[6] = {
    coin0, coin1, coin2, coin3, coin4, coin5
};

static GXOamAttr brickBlockSprites[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 384, 4)
};

GXOamAttr* brickBlockPicture = brickBlockSprites;

static GXOamAttr wario13[] = {
    LAST_SPRITE(-32, -4, SPRITE_64X32, 265, 1)
};

static GXOamAttr wario14[] = {
    LAST_SPRITE(-33, -4, SPRITE_64X32, 265, 1)
};

static GXOamAttr wario12[] = {
    SPRITE(-32, -16, SPRITE_16X8, 273, 1),
    LAST_SPRITE(-32, -8, SPRITE_64X32, 256, 1)
};

static GXOamAttr wario5[] = {
    SPRITE(-13, -2, SPRITE_16X16, 214, 1),
    SPRITE(-13, -24, SPRITE_32X32, 8, 0),
    SPRITE(13, 11, SPRITE_16X16, 414, 1),
    SPRITE(-22, 10, SPRITE_32X16, 410, 1),
    SPRITE(-7, -8, SPRITE_32X32, 132, 1),
    LAST_SPRITE(8, -29, SPRITE_16X32, 154, 1)
};

static GXOamAttr wario6[] = {
    SPRITE(-12, -2, SPRITE_16X16, 214, 1),
    SPRITE(-13, -24, SPRITE_32X32, 8, 0),
    SPRITE(9, -29, SPRITE_16X32, 154, 1),
    SPRITE(13, 11, SPRITE_16X16, 414, 1),
    SPRITE(-22, 10, SPRITE_32X16, 410, 1),
    LAST_SPRITE(-7, -8, SPRITE_32X32, 132, 1)
};

static GXOamAttr wario7[] = {
    SPRITE(-13, -29, SPRITE_32X32, 12, 0),
    SPRITE(9, 10, SPRITE_16X16, 350, 1),
    SPRITE(-14, 10, SPRITE_16X16, 348, 1),
    SPRITE(-10, -9, SPRITE_32X32, 28, 1),
    SPRITE(10, -13, SPRITE_32X16, 156, 1),
    LAST_SPRITE(-21, -7, SPRITE_16X32, 144, 1)
};

static GXOamAttr wario8[] = {
    SPRITE(-16, -27, SPRITE_32X32, 16, 0),
    SPRITE(1, 12, SPRITE_16X16, 346, 1),
    SPRITE(-17, 12, SPRITE_16X16, 344, 1),
    SPRITE(-16, -9, SPRITE_32X32, 28, 1),
    SPRITE(-25, -7, SPRITE_16X32, 144, 1),
    LAST_SPRITE(8, -7, SPRITE_16X32, 146, 1)
};

static GXOamAttr wario9[] = {
    SPRITE(-16, -28, SPRITE_32X32, 20, 0),
    SPRITE(1, 12, SPRITE_16X16, 346, 1),
    SPRITE(-17, 12, SPRITE_16X16, 344, 1),
    SPRITE(-16, -9, SPRITE_32X32, 28, 1),
    SPRITE(-25, -8, SPRITE_16X32, 144, 1),
    LAST_SPRITE(8, -8, SPRITE_16X32, 146, 1)
};

static GXOamAttr wario10[] = {
    SPRITE(-12, -27, SPRITE_32X32, 16, 0),
    SPRITE(1, 12, SPRITE_16X16, 474, 1),
    SPRITE(-20, 8, SPRITE_16X16, 472, 1),
    SPRITE(-15, -9, SPRITE_32X32, 140, 1),
    SPRITE(-33, -4, SPRITE_32X16, 220, 1),
    LAST_SPRITE(10, 0, SPRITE_32X16, 284, 1)
};

static GXOamAttr wario2[] = {
    SPRITE(-6, -13, SPRITE_16X16, 150, 1),
    SPRITE(10, 7, SPRITE_16X16, 346, 1),
    SPRITE(-15, 10, SPRITE_16X16, 348, 1),
    SPRITE(3, -23, SPRITE_32X32, 4, 0),
    SPRITE(-9, -11, SPRITE_32X32, 128, 1),
    LAST_SPRITE(18, 4, SPRITE_16X16, 212, 1)
};

static GXOamAttr wario4[] = {
    SPRITE(-4, -18, SPRITE_32X32, 4, 0),
    SPRITE(13, 11, SPRITE_16X16, 414, 1),
    SPRITE(-22, 10, SPRITE_32X16, 410, 1),
    SPRITE(-11, -4, SPRITE_16X16, 214, 1),
    SPRITE(-7, -8, SPRITE_32X32, 132, 1),
    LAST_SPRITE(15, -27, SPRITE_16X32, 152, 1)
};

static GXOamAttr wario3[] = {
    SPRITE(0, -19, SPRITE_32X32, 4, 0),
    SPRITE(13, 11, SPRITE_16X16, 414, 1),
    SPRITE(-22, 10, SPRITE_32X16, 410, 1),
    SPRITE(-11, -6, SPRITE_16X16, 214, 1),
    SPRITE(-7, -8, SPRITE_32X32, 132, 1),
    LAST_SPRITE(21, 1, SPRITE_16X16, 212, 1)
};

static GXOamAttr wario11[] = {
    SPRITE(7, -2, SPRITE_32X16, 280, 1),
    SPRITE(-9, -28, SPRITE_32X32, 24, 0),
    SPRITE(-1, 12, SPRITE_16X16, 478, 1),
    SPRITE(-22, 6, SPRITE_16X16, 476, 1),
    SPRITE(-14, -11, SPRITE_32X32, 140, 1),
    LAST_SPRITE(-33, -11, SPRITE_32X16, 276, 1)
};

static GXOamAttr wario1[] = {
    SPRITE(7, 11, SPRITE_16X16, 346, 1),
    SPRITE(-15, 10, SPRITE_16X16, 348, 1),
    SPRITE(-11, -6, SPRITE_16X16, 148, 1),
    SPRITE(2, -20, SPRITE_32X32, 4, 0),
    SPRITE(-11, -9, SPRITE_32X32, 128, 1),
    LAST_SPRITE(11, 5, SPRITE_16X16, 212, 1)
};

static GXOamAttr wario0[] = {
    SPRITE(1, 12, SPRITE_16X16, 346, 1),
    SPRITE(-16, -26, SPRITE_32X32, 0, 0),
    SPRITE(-17, 12, SPRITE_16X16, 344, 1),
    SPRITE(-16, -8, SPRITE_32X32, 28, 1),
    SPRITE(-25, -6, SPRITE_16X32, 144, 1),
    LAST_SPRITE(8, -6, SPRITE_16X32, 146, 1)
};

GXOamAttr* warioPictures[15] = {
    wario0, wario1, wario2, wario3, wario4, wario5, wario6, wario7, wario8, wario9, wario10, wario11, wario12, wario13,
    wario14
};

static GXOamAttr spinningStar13[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 132, 1)
};

static GXOamAttr spinningStar12[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 136, 1)
};

static GXOamAttr spinningStar11[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 140, 1)
};

static GXOamAttr spinningStar10[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32 | SPRITE_FLIP_H, 145, 1)
};

static GXOamAttr spinningStar9[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 148, 1)
};

static GXOamAttr spinningStar8[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 152, 1)
};

static GXOamAttr spinningStar7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 156, 1)
};

static GXOamAttr spinningStar6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 152, 1)
};

static GXOamAttr spinningStar5[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 148, 1)
};

static GXOamAttr spinningStar4[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 145, 1)
};

static GXOamAttr spinningStar3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 140, 1)
};

static GXOamAttr spinningStar2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 136, 1)
};

static GXOamAttr spinningStar1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 132, 1)
};

static GXOamAttr spinningStar0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 128, 1)
};

GXOamAttr* spinningStarPictures[14] = {
    spinningStar0, spinningStar1, spinningStar2, spinningStar3, spinningStar4, spinningStar5, spinningStar6,
    spinningStar7, spinningStar8, spinningStar9, spinningStar10, spinningStar11, spinningStar12, spinningStar13
};

static GXOamAttr ropeSprites[] = {
    SPRITE(-8, 8, SPRITE_16X32, 329, 2),
    SPRITE(-8, 40, SPRITE_16X32, 331, 2),
    SPRITE(-8, 72, SPRITE_16X16, 459, 2),
    SPRITE(-8, -24, SPRITE_16X32, 329, 2),
    SPRITE(-8, -56, SPRITE_16X32, 329, 2),
    LAST_SPRITE(-8, -88, SPRITE_16X32, 329, 2)
};

GXOamAttr* ropePicture = ropeSprites;

static GXOamAttr largeBoo0[] = {
    SPRITE(35, -10, SPRITE_16X16, 256, 3),
    SPRITE(51, -10, SPRITE_8X16, 258, 3),
    SPRITE(35, 6, SPRITE_16X8, 320, 3),
    SPRITE(51, 6, SPRITE_8X8, 322, 3),
    SPRITE(-40, -38, SPRITE_64X64, 278, 3),
    SPRITE(-40, 26, SPRITE_32X16, 269, 3),
    SPRITE(-8, 26, SPRITE_32X16, 273, 3),
    SPRITE(-46, -6, SPRITE_8X16, 468, 3),
    SPRITE(24, -38, SPRITE_16X32, 286, 3),
    SPRITE(24, -6, SPRITE_16X32, 414, 3),
    LAST_SPRITE(24, 26, SPRITE_16X16, 277, 3)
};

static GXOamAttr largeBoo1[] = {
    SPRITE(35, -11, SPRITE_16X16, 352, 3),
    SPRITE(51, -11, SPRITE_8X16, 354, 3),
    SPRITE(35, 5, SPRITE_16X8, 416, 3),
    SPRITE(51, 5, SPRITE_8X8, 418, 3),
    SPRITE(-40, -39, SPRITE_64X64, 278, 3),
    SPRITE(24, -39, SPRITE_16X32, 286, 3),
    SPRITE(24, -7, SPRITE_16X32, 414, 3),
    SPRITE(-40, 25, SPRITE_32X16, 269, 3),
    SPRITE(-8, 25, SPRITE_32X16, 273, 3),
    SPRITE(24, 25, SPRITE_16X16, 277, 3),
    LAST_SPRITE(-46, -5, SPRITE_8X16, 359, 3)
};

static GXOamAttr largeBoo2[] = {
    SPRITE(35, -12, SPRITE_16X16, 259, 3),
    SPRITE(51, -12, SPRITE_8X16, 261, 3),
    SPRITE(35, 4, SPRITE_16X8, 323, 3),
    SPRITE(51, 4, SPRITE_8X8, 325, 3),
    SPRITE(-40, -40, SPRITE_64X64, 278, 3),
    SPRITE(24, -40, SPRITE_16X32, 286, 3),
    SPRITE(24, -8, SPRITE_16X32, 414, 3),
    SPRITE(-40, 24, SPRITE_32X16, 269, 3),
    SPRITE(-8, 24, SPRITE_32X16, 273, 3),
    SPRITE(24, 24, SPRITE_16X16, 277, 3),
    LAST_SPRITE(-46, -7, SPRITE_8X16, 469, 3)
};

static GXOamAttr largeBoo3[] = {
    SPRITE(35, -13, SPRITE_16X16, 355, 3),
    SPRITE(51, -13, SPRITE_8X16, 357, 3),
    SPRITE(35, 3, SPRITE_16X8, 419, 3),
    SPRITE(51, 3, SPRITE_8X8, 421, 3),
    SPRITE(-40, -41, SPRITE_64X64, 278, 3),
    SPRITE(24, -41, SPRITE_16X32, 286, 3),
    SPRITE(24, -9, SPRITE_16X32, 414, 3),
    SPRITE(-40, 23, SPRITE_32X16, 269, 3),
    SPRITE(-8, 23, SPRITE_32X16, 273, 3),
    SPRITE(24, 23, SPRITE_16X16, 277, 3),
    LAST_SPRITE(-46, -7, SPRITE_8X16 | SPRITE_FLIP_V, 359, 3)
};

static GXOamAttr largeBoo4[] = {
    SPRITE(35, -15, SPRITE_16X16, 262, 3),
    SPRITE(51, -15, SPRITE_8X16, 264, 3),
    SPRITE(35, 1, SPRITE_16X8, 326, 3),
    SPRITE(51, 1, SPRITE_8X8, 328, 3),
    SPRITE(-40, -42, SPRITE_64X64, 278, 3),
    SPRITE(-40, 22, SPRITE_32X16, 269, 3),
    SPRITE(-8, 22, SPRITE_32X16, 273, 3),
    SPRITE(-46, -7, SPRITE_8X16 | SPRITE_FLIP_V, 468, 3),
    SPRITE(24, -42, SPRITE_16X32, 286, 3),
    SPRITE(24, -10, SPRITE_16X32, 414, 3),
    LAST_SPRITE(24, 22, SPRITE_16X16, 277, 3)
};

GXOamAttr* largeBooPictures[5] = {
    largeBoo0, largeBoo1, largeBoo2, largeBoo3, largeBoo4
};

static GXOamAttr boo6[] = {
    SPRITE(-6, -8, SPRITE_16X16 | SPRITE_FLIP_H, 430, 3),
    LAST_SPRITE(-14, -8, SPRITE_8X16 | SPRITE_FLIP_H, 432, 3)
};

static GXOamAttr boo13[] = {
    SPRITE(-10, -8, SPRITE_16X16, 430, 3),
    LAST_SPRITE(6, -8, SPRITE_8X16, 432, 3)
};

static GXOamAttr boo8[] = {
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-15, -3, SPRITE_8X8 | SPRITE_FLIP_H, 499, 3),
    LAST_SPRITE(5, -4, SPRITE_8X8 | SPRITE_FLIP_H, 498 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo9[] = {
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-14, -4, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 467, 3),
    LAST_SPRITE(5, -2, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo1[] = {
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(7, -3, SPRITE_8X8, 499, 3),
    LAST_SPRITE(-13, -4, SPRITE_8X8, 498 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo2[] = {
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(6, -4, SPRITE_8X8 | SPRITE_FLIP_V, 467, 3),
    LAST_SPRITE(-13, -2, SPRITE_8X8 | SPRITE_FLIP_V, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo7[] = {
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-15, -3, SPRITE_8X8 | SPRITE_FLIP_H, 499, 3),
    LAST_SPRITE(5, -4, SPRITE_8X8 | SPRITE_FLIP_H, 498 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo0[] = {
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(6, -4, SPRITE_8X8, 467, 3),
    LAST_SPRITE(-13, -5, SPRITE_8X8, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo4[] = {
    SPRITE(-7, 1, SPRITE_8X8, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(7, -3, SPRITE_8X8, 499, 3),
    LAST_SPRITE(-13, -4, SPRITE_8X8, 498 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo11[] = {
    SPRITE(-1, 1, SPRITE_8X8 | SPRITE_FLIP_H, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-15, -3, SPRITE_8X8 | SPRITE_FLIP_H, 499, 3),
    LAST_SPRITE(5, -4, SPRITE_8X8 | SPRITE_FLIP_H, 498 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo3[] = {
    SPRITE(-7, 1, SPRITE_8X8, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(6, -4, SPRITE_8X8, 467, 3),
    LAST_SPRITE(-13, -5, SPRITE_8X8, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo5[] = {
    SPRITE(-7, 1, SPRITE_8X8, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(6, -4, SPRITE_8X8 | SPRITE_FLIP_V, 467, 3),
    LAST_SPRITE(-13, -2, SPRITE_8X8 | SPRITE_FLIP_V, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo12[] = {
    SPRITE(-1, 1, SPRITE_8X8 | SPRITE_FLIP_H, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-14, -4, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 467, 3),
    LAST_SPRITE(5, -2, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 497 | SPRITE_PRIORITY(2), 3)
};

static GXOamAttr boo10[] = {
    SPRITE(-1, 1, SPRITE_8X8 | SPRITE_FLIP_H, 496, 3),
    SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H, 433 | SPRITE_PRIORITY(1), 3),
    SPRITE(-14, -4, SPRITE_8X8 | SPRITE_FLIP_H, 467, 3),
    LAST_SPRITE(5, -5, SPRITE_8X8 | SPRITE_FLIP_H, 497 | SPRITE_PRIORITY(2), 3)
};

GXOamAttr* booPictures[14] = {
    boo0, boo1, boo2, boo3, boo4, boo5, boo6, boo7, boo8, boo9, boo10, boo11, boo12, boo13
};

static GXOamAttr wantedHead3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 128, 7)
};

static GXOamAttr wantedHead2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 140, 6)
};

static GXOamAttr wantedHead1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 136, 5)
};

static GXOamAttr wantedHead0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 132, 4)
};

GXOamAttr* wantedHeadPictures[4] = {
    wantedHead0, wantedHead1, wantedHead2, wantedHead3
};

static GXOamAttr monty2[] = {
    SPRITE(-24, -16, SPRITE_32X16, 5, 0),
    LAST_SPRITE(8, -16, SPRITE_16X16, 9, 0)
};

static GXOamAttr monty3[] = {
    SPRITE(-25, 0, SPRITE_32X16, 69, 0),
    LAST_SPRITE(7, 0, SPRITE_16X16, 73, 0)
};

static GXOamAttr monty1[] = {
    SPRITE(-20, 0, SPRITE_32X16, 64, 0),
    LAST_SPRITE(12, 0, SPRITE_8X16, 68, 0)
};

static GXOamAttr monty0[] = {
    SPRITE(-20, -16, SPRITE_32X16, 0, 0),
    LAST_SPRITE(12, -16, SPRITE_8X16, 4, 0)
};

GXOamAttr* montyPictures[4] = {
    monty0, monty1, monty2, monty3
};

static GXOamAttr montyLuigi7[] = {
    LAST_SPRITE(-15, 0, SPRITE_32X16, 84, 1)
};

static GXOamAttr montyLuigi6[] = {
    LAST_SPRITE(-15, -16, SPRITE_32X16, 20, 1)
};

static GXOamAttr montyLuigi5[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16, 92, 1)
};

static GXOamAttr montyLuigi4[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X16, 28, 1)
};

static GXOamAttr montyLuigi3[] = {
    LAST_SPRITE(-16, 0, SPRITE_32X16, 80, 1)
};

static GXOamAttr montyLuigi2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16, 16, 1)
};

static GXOamAttr montyLuigi1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16, 88, 1)
};

static GXOamAttr montyLuigi0[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X16, 24, 1)
};

GXOamAttr* montyLuigiPictures[8] = {
    montyLuigi0, montyLuigi1, montyLuigi2, montyLuigi3, montyLuigi4, montyLuigi5, montyLuigi6, montyLuigi7
};

static GXOamAttr montyStarSprites[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 140, 2)
};

GXOamAttr* montyStarPicture = montyStarSprites;

static GXOamAttr dirt3[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 144, 2)
};

static GXOamAttr dirt2[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 176, 2)
};

static GXOamAttr dirt1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 147, 2)
};

static GXOamAttr dirt0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 145, 2)
};

GXOamAttr* dirtPictures[4] = {
    dirt0, dirt1, dirt2, dirt3
};

static GXOamAttr holeSprites[] = {
    SPRITE(0, -8, SPRITE_16X16 | SPRITE_FLIP_H, 142, 2),
    LAST_SPRITE(-16, -8, SPRITE_16X16, 142, 2)
};

GXOamAttr* holePicture = holeSprites;

static GXOamAttr montyHit3[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 136, 0)
};

static GXOamAttr montyHit2[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 132, 0)
};

static GXOamAttr montyHit1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 11, 0)
};

static GXOamAttr montyHit0[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 128, 0)
};

GXOamAttr* montyHitPictures[4] = {
    montyHit0, montyHit1, montyHit2, montyHit3
};

static GXOamAttr swollenBobomb2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 4)
};

static GXOamAttr swollenBobomb0[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 0)
};

static GXOamAttr swollenBobomb1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 0)
};

static GXOamAttr bobombBlast2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 82, 1)
};

static GXOamAttr bobombBlast0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 18, 1)
};

static GXOamAttr swollenBobomb7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 2)
};

static GXOamAttr swollenBobomb6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 2)
};

static GXOamAttr swollenBobomb5[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 3)
};

static GXOamAttr swollenBobomb4[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 3)
};

static GXOamAttr swollenBobomb3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 4)
};

static GXOamAttr bobombBlast1[] = {
    SPRITE(-16, -16, SPRITE_16X16, 20, 1),
    SPRITE(0, -16, SPRITE_16X16 | SPRITE_FLIP_H, 20, 1),
    SPRITE(-16, 0, SPRITE_16X16 | SPRITE_FLIP_V, 20, 1),
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 20, 1)
};

GXOamAttr* swollenBobombPictures[8] = {
    swollenBobomb0, swollenBobomb1, swollenBobomb2, swollenBobomb3, swollenBobomb4, swollenBobomb5, swollenBobomb6,
    swollenBobomb7
};

static GXOamAttr bobombBlast3[] = {
    SPRITE(-20, -17, SPRITE_8X16, 22, 1),
    SPRITE(-4, -19, SPRITE_8X8, 23, 1),
    SPRITE(3, -18, SPRITE_16X8, 24, 1),
    SPRITE(14, -5, SPRITE_8X8, 55, 1),
    SPRITE(-18, -19, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 119, 1),
    SPRITE(13, -11, SPRITE_8X8, 88, 1),
    SPRITE(-23, -6, SPRITE_8X8 | SPRITE_FLIP_H, 88, 1),
    SPRITE(12, 5, SPRITE_8X16 | SPRITE_FLIP_H, 86, 1),
    SPRITE(2, 13, SPRITE_16X8, 119, 1),
    SPRITE(-7, 19, SPRITE_8X8, 23, 1),
    SPRITE(-9, 16, SPRITE_8X8 | SPRITE_FLIP_V, 87, 1),
    SPRITE(-19, 7, SPRITE_8X16, 86, 1),
    LAST_SPRITE(-21, 1, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 55, 1)
};

static GXOamAttr bobombBlast4[] = {
    SPRITE(-19, -29, SPRITE_8X8, 87, 1),
    SPRITE(4, -30, SPRITE_8X8, 56, 1),
    SPRITE(12, -28, SPRITE_8X8, 88, 1),
    SPRITE(13, 11, SPRITE_8X8, 121, 1),
    SPRITE(-15, 17, SPRITE_8X8, 56, 1),
    SPRITE(17, 6, SPRITE_8X8 | SPRITE_FLIP_V, 88, 1),
    SPRITE(-27, -13, SPRITE_8X8, 87, 1),
    SPRITE(21, -9, SPRITE_8X8, 88, 1),
    SPRITE(-29, 2, SPRITE_8X8, 121, 1),
    SPRITE(-11, -31, SPRITE_8X8, 56, 1),
    SPRITE(20, -19, SPRITE_8X8 | SPRITE_FLIP_H, 87, 1),
    SPRITE(-2, 15, SPRITE_8X8 | SPRITE_FLIP_V, 87, 1),
    LAST_SPRITE(-24, 10, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 87, 1)
};

GXOamAttr* bobombBlastPictures[5] = {
    bobombBlast0, bobombBlast1, bobombBlast2, bobombBlast3, bobombBlast4
};

static GXOamAttr bobomb7[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 2, 2)
};

static GXOamAttr bobomb6[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 0, 2)
};

static GXOamAttr bobomb5[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 2, 3)
};

static GXOamAttr bobomb4[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 0, 3)
};

static GXOamAttr bobomb3[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 2, 4)
};

static GXOamAttr bobomb2[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 0, 4)
};

static GXOamAttr bobomb1[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 2, 0)
};

static GXOamAttr bobomb0[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 0, 0)
};

GXOamAttr* bobombPictures[8] = {
    bobomb0, bobomb1, bobomb2, bobomb3, bobomb4, bobomb5, bobomb6, bobomb7
};

static GXOamAttr rockFacePicture9[] = {
    SPRITE(5, -28, SPRITE_8X8, 173, 5),
    SPRITE(-13, -28, SPRITE_8X8 | SPRITE_FLIP_H, 173, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -6, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 10, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, 2, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -6, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -6, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -6, SPRITE_16X32, 80, 7),
    SPRITE(0, 10, SPRITE_16X16, 142, 6),
    SPRITE(8, 2, SPRITE_8X8, 111, 6),
    SPRITE(8, -6, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -6, SPRITE_8X16, 78, 7)
};

static const SpriteAnimation::Frame rockFaceOpen[] = {
    { rockFacePicture9, 4, 0 }
};

static GXOamAttr rockFacePicture0[] = {
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static const SpriteAnimation::Frame rockFaceRest[] = {
    { rockFacePicture0, 4, 0 }
};

static GXOamAttr rockFacePicture1[] = {
    SPRITE(-13, -28, SPRITE_8X8, 140, 7),
    SPRITE(5, -28, SPRITE_8X8, 140, 7),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture2[] = {
    SPRITE(5, -28, SPRITE_8X8, 141, 6),
    SPRITE(-13, -28, SPRITE_8X8, 141, 6),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture3[] = {
    SPRITE(5, -28, SPRITE_8X8, 171, 6),
    SPRITE(-13, -28, SPRITE_8X8, 171, 6),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture4[] = {
    SPRITE(5, -28, SPRITE_8X8, 172, 5),
    SPRITE(-13, -28, SPRITE_8X8, 172, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture5[] = {
    SPRITE(5, -28, SPRITE_8X8, 173, 5),
    SPRITE(-13, -28, SPRITE_8X8 | SPRITE_FLIP_H, 173, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -15, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 1, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -7, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -15, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -15, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -15, SPRITE_16X32, 80, 7),
    SPRITE(0, 1, SPRITE_16X16, 142, 6),
    SPRITE(8, -7, SPRITE_8X8, 111, 6),
    SPRITE(8, -15, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -15, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture6[] = {
    SPRITE(5, -28, SPRITE_8X8, 173, 5),
    SPRITE(-13, -28, SPRITE_8X8 | SPRITE_FLIP_H, 173, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -13, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 3, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -5, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -13, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -13, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -13, SPRITE_16X32, 80, 7),
    SPRITE(0, 3, SPRITE_16X16, 142, 6),
    SPRITE(8, -5, SPRITE_8X8, 111, 6),
    SPRITE(8, -13, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -13, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture7[] = {
    SPRITE(5, -28, SPRITE_8X8, 173, 5),
    SPRITE(-13, -28, SPRITE_8X8 | SPRITE_FLIP_H, 173, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -11, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 5, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, -3, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -11, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -11, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -11, SPRITE_16X32, 80, 7),
    SPRITE(0, 5, SPRITE_16X16, 142, 6),
    SPRITE(8, -3, SPRITE_8X8, 111, 6),
    SPRITE(8, -11, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -11, SPRITE_8X16, 78, 7)
};

static GXOamAttr rockFacePicture8[] = {
    SPRITE(5, -28, SPRITE_8X8, 173, 5),
    SPRITE(-13, -28, SPRITE_8X8 | SPRITE_FLIP_H, 173, 5),
    SPRITE(-32, -16, SPRITE_16X16 | SPRITE_FLIP_H, 14, 7),
    SPRITE(-16, -16, SPRITE_16X16 | SPRITE_FLIP_H, 12, 6),
    SPRITE(16, -16, SPRITE_16X16, 14, 7),
    SPRITE(0, -16, SPRITE_16X16, 12, 6),
    SPRITE(-32, -8, SPRITE_16X32 | SPRITE_FLIP_H, 80, 7),
    SPRITE(-16, 8, SPRITE_16X16 | SPRITE_FLIP_H, 142, 6),
    SPRITE(-16, 0, SPRITE_8X8 | SPRITE_FLIP_H, 111, 6),
    SPRITE(-16, -8, SPRITE_8X8 | SPRITE_FLIP_H, 79, 7),
    SPRITE(-8, -8, SPRITE_8X16 | SPRITE_FLIP_H, 78, 7),
    SPRITE(16, -8, SPRITE_16X32, 80, 7),
    SPRITE(0, 8, SPRITE_16X16, 142, 6),
    SPRITE(8, 0, SPRITE_8X8, 111, 6),
    SPRITE(8, -8, SPRITE_8X8, 79, 7),
    LAST_SPRITE(0, -8, SPRITE_8X16, 78, 7)
};

static const SpriteAnimation::Frame rockFaceOpening[] = {
    { rockFacePicture1, 2, 0 }, { rockFacePicture2, 2, 0 }, { rockFacePicture3, 2, 0 }, { rockFacePicture4, 2, 0 },
    { rockFacePicture5, 6, 0 }, { rockFacePicture6, 5, 0 }, { rockFacePicture7, 3, 0 }, { rockFacePicture8, 2, 0 },
    { rockFacePicture9, 2, 0 }, { rockFacePicture7, 8, 0 }, { rockFacePicture9, 4, 0 }, { rockFacePicture8, 5, 0 },
    { rockFacePicture9, 4, 0 }
};

static const SpriteAnimation::Frame rockFaceClosing[] = {
    { rockFacePicture8, 3, 0 }, { rockFacePicture7, 3, 0 }, { rockFacePicture6, 3, 0 }, { rockFacePicture5, 2, 0 },
    { rockFacePicture4, 2, 0 }, { rockFacePicture3, 2, 0 }, { rockFacePicture2, 2, 0 }, { rockFacePicture1, 2, 0 }
};

static const SpriteAnimation::Frame rockFaceAll[] = {
    { rockFacePicture0, 120, 0 }, { rockFacePicture1, 2, 0 }, { rockFacePicture2, 2, 0 }, { rockFacePicture3, 2, 0 },
    { rockFacePicture4, 2, 0 }, { rockFacePicture5, 6, 0 }, { rockFacePicture6, 5, 0 }, { rockFacePicture7, 3, 0 },
    { rockFacePicture8, 2, 0 }, { rockFacePicture9, 2, 0 }, { rockFacePicture7, 8, 0 }, { rockFacePicture9, 4, 0 },
    { rockFacePicture8, 5, 0 }, { rockFacePicture9, 120, 0 }, { rockFacePicture8, 3, 0 }, { rockFacePicture7, 3, 0 },
    { rockFacePicture6, 3, 0 }, { rockFacePicture5, 2, 0 }, { rockFacePicture4, 2, 0 }, { rockFacePicture3, 2, 0 },
    { rockFacePicture2, 2, 0 }, { rockFacePicture1, 2, 0 }
};

const SpriteAnimation::Data rockFaceAnimations[5] = {
    { rockFaceRest, 1 },
    { rockFaceOpening, 13 },
    { rockFaceOpen, 1 },
    { rockFaceClosing, 8 },
    { rockFaceAll, 22 }
};

static GXOamAttr fireballSprites[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 28, 5)
};

GXOamAttr* fireballPicture = fireballSprites;

static GXOamAttr fireballSparkSprites[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 156, 5)
};

GXOamAttr* fireballSparkPicture = fireballSparkSprites;

static GXOamAttr rockFaceDustPicture0[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8, 134, 5)
};

static GXOamAttr rockFaceDustPicture1[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8, 136, 5)
};

static GXOamAttr rockFaceDustPicture2[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8, 128, 5)
};

static GXOamAttr rockFaceDustPicture3[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8, 132, 5)
};

static GXOamAttr rockFaceDustPicture4[] = {
    LAST_SPRITE(0, 0, SPRITE_8X8, 139, 5)
};

static GXOamAttr rockFaceDustPicture5[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8, 130, 5)
};

static GXOamAttr rockFaceDustPicture6[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8 | SPRITE_FLIP_H, 136, 5)
};

static GXOamAttr rockFaceDustPicture7[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8 | SPRITE_FLIP_H, 134, 5)
};

static GXOamAttr rockFaceDustPicture8[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8 | SPRITE_FLIP_H, 132, 5)
};

static GXOamAttr rockFaceDustPicture9[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8 | SPRITE_FLIP_H, 130, 5)
};

static GXOamAttr rockFaceDustPicture10[] = {
    LAST_SPRITE(-8, 0, SPRITE_16X8 | SPRITE_FLIP_H, 128, 5)
};

static GXOamAttr rockFaceDustPicture11[] = {
    LAST_SPRITE(-8, 0, SPRITE_8X8 | SPRITE_FLIP_H, 139, 5)
};

static const SpriteAnimation::Frame rockFaceDust3[] = {
    { 0, 4, 0 }, { rockFaceDustPicture11, 4, 0 }
};

static const SpriteAnimation::Frame rockFaceDust0[] = {
    { 0, 4, 0 }, { rockFaceDustPicture4, 4, 0 }
};

static const SpriteAnimation::Frame rockFaceDust5[] = {
    { rockFaceDustPicture11, 4, 0 }, { 0, 4, 0 }
};

static const SpriteAnimation::Frame rockFaceDust2[] = {
    { rockFaceDustPicture4, 4, 0 }, { 0, 4, 0 }
};

static const SpriteAnimation::Frame rockFaceDust1[] = {
    { rockFaceDustPicture2, 2, 0 }, { rockFaceDustPicture5, 1, 0 }, { rockFaceDustPicture3, 3, 0 },
    { rockFaceDustPicture0, 2, 0 }, { rockFaceDustPicture1, 2, 0 }
};

static const SpriteAnimation::Frame rockFaceDust4[] = {
    { rockFaceDustPicture10, 2, 0 }, { rockFaceDustPicture9, 1, 0 }, { rockFaceDustPicture8, 3, 0 },
    { rockFaceDustPicture7, 2, 0 }, { rockFaceDustPicture6, 2, 0 }
};

const SpriteAnimation::Data rockFaceDustAnimations[6] = {
    { rockFaceDust0, 2 },
    { rockFaceDust1, 5 },
    { rockFaceDust2, 2 },
    { rockFaceDust3, 2 },
    { rockFaceDust4, 5 },
    { rockFaceDust5, 2 }
};

static GXOamAttr yoshiArrow3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 459, 3)
};

static GXOamAttr yoshiArrow2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 459, 2)
};

static GXOamAttr yoshiArrow1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 459, 1)
};

static GXOamAttr yoshiArrow0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 459, 0)
};

GXOamAttr* yoshiArrowPictures[4] = {
    yoshiArrow0, yoshiArrow1, yoshiArrow2, yoshiArrow3
};

static GXOamAttr balloon15[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 469, 3)
};

static GXOamAttr balloon14[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 467, 3)
};

static GXOamAttr balloon13[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 465, 3)
};

static GXOamAttr balloon12[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 461, 3)
};

static GXOamAttr balloon11[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 469, 2)
};

static GXOamAttr balloon10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 467, 2)
};

static GXOamAttr balloon9[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 465, 2)
};

static GXOamAttr balloon8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 461, 2)
};

static GXOamAttr balloon7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 469, 1)
};

static GXOamAttr balloon6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 467, 1)
};

static GXOamAttr balloon5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 465, 1)
};

static GXOamAttr balloon4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 461, 1)
};

static GXOamAttr balloon3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 469, 0)
};

static GXOamAttr balloon2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 467, 0)
};

static GXOamAttr balloon1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 465, 0)
};

static GXOamAttr balloon0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 461, 0)
};

GXOamAttr* balloonPictures[16] = {
    balloon0, balloon1, balloon2, balloon3, balloon4, balloon5, balloon6, balloon7, balloon8, balloon9, balloon10,
    balloon11, balloon12, balloon13, balloon14, balloon15
};

static GXOamAttr flyGuy23[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 391, 3)
};

static GXOamAttr flyGuy22[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 387, 3)
};

static GXOamAttr flyGuy21[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 384, 3)
};

static GXOamAttr flyGuy20[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 391, 3)
};

static GXOamAttr flyGuy19[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 387, 3)
};

static GXOamAttr flyGuy18[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 384, 3)
};

static GXOamAttr flyGuy17[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 391, 2)
};

static GXOamAttr flyGuy16[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 387, 2)
};

static GXOamAttr flyGuy15[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 384, 2)
};

static GXOamAttr flyGuy14[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 391, 2)
};

static GXOamAttr flyGuy13[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 387, 2)
};

static GXOamAttr flyGuy12[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 384, 2)
};

static GXOamAttr flyGuy11[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 391, 1)
};

static GXOamAttr flyGuy10[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 387, 1)
};

static GXOamAttr flyGuy9[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 384, 1)
};

static GXOamAttr flyGuy8[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 391, 1)
};

static GXOamAttr flyGuy7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 387, 1)
};

static GXOamAttr flyGuy6[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 384, 1)
};

static GXOamAttr flyGuy5[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 391, 0)
};

static GXOamAttr flyGuy4[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H, 387, 0)
};

static GXOamAttr flyGuy3[] = {
    LAST_SPRITE(-24, -16, SPRITE_32X32 | SPRITE_FLIP_H, 384, 0)
};

static GXOamAttr flyGuy2[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 391, 0)
};

static GXOamAttr flyGuy1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 387, 0)
};

static GXOamAttr flyGuy0[] = {
    LAST_SPRITE(-8, -16, SPRITE_32X32, 384, 0)
};

GXOamAttr* flyGuyPictures[24] = {
    flyGuy0, flyGuy1, flyGuy2, flyGuy3, flyGuy4, flyGuy5, flyGuy6, flyGuy7, flyGuy8, flyGuy9, flyGuy10, flyGuy11,
    flyGuy12, flyGuy13, flyGuy14, flyGuy15, flyGuy16, flyGuy17, flyGuy18, flyGuy19, flyGuy20, flyGuy21, flyGuy22,
    flyGuy23
};

static GXOamAttr redYoshi16[] = {
    SPRITE(-17, 4, SPRITE_16X16, 278, 0),
    SPRITE(-8, -6, SPRITE_16X32, 240, 0),
    SPRITE(-1, -15, SPRITE_32X32, 24, 0),
    LAST_SPRITE(-32, -16, SPRITE_64X32, 149, 0)
};

static GXOamAttr redYoshi17[] = {
    SPRITE(-12, 9, SPRITE_16X16, 282, 0),
    SPRITE(-22, 13, SPRITE_32X8, 265, 0),
    SPRITE(-1, -7, SPRITE_32X32, 24, 0),
    LAST_SPRITE(-31, -8, SPRITE_64X32, 149, 0)
};

static GXOamAttr redYoshi15[] = {
    SPRITE(-12, 9, SPRITE_16X16, 282, 0),
    SPRITE(-22, 13, SPRITE_32X8, 265, 0),
    SPRITE(-1, -7, SPRITE_32X32, 28, 0),
    LAST_SPRITE(-31, -8, SPRITE_64X32, 149, 0)
};

static GXOamAttr redYoshi10[] = {
    SPRITE(-7, 0, SPRITE_16X16, 407, 0),
    SPRITE(-11, -22, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 0),
    SPRITE(-16, -29, SPRITE_32X32, 4, 0),
    SPRITE(-17, -2, SPRITE_32X32, 146, 0),
    LAST_SPRITE(-4, 1, SPRITE_16X16, 407, 0)
};

static GXOamAttr redYoshi11[] = {
    SPRITE(-7, 10, SPRITE_16X16, 407, 0),
    SPRITE(-12, -11, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 0),
    SPRITE(-12, -13, SPRITE_32X32, 20, 0),
    SPRITE(-16, 9, SPRITE_32X32, 146, 0),
    LAST_SPRITE(-3, 8, SPRITE_16X16, 407, 0)
};

static GXOamAttr redYoshi9[] = {
    SPRITE(-8, 1, SPRITE_16X16, 407, 0),
    SPRITE(-12, -22, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 0),
    SPRITE(-15, -28, SPRITE_32X32, 4, 0),
    SPRITE(-16, -2, SPRITE_32X32, 146, 0),
    LAST_SPRITE(-3, -1, SPRITE_16X16, 407, 0)
};

static GXOamAttr redYoshi26[] = {
    SPRITE(-10, -8, SPRITE_16X16, 276, 0),
    SPRITE(-16, 4, SPRITE_16X16, 280, 0),
    SPRITE(-18, -34, SPRITE_32X32, 4, 0),
    SPRITE(-29, -7, SPRITE_32X32, 142, 0),
    SPRITE(-10, 2, SPRITE_16X16, 280, 0),
    LAST_SPRITE(-8, -10, SPRITE_16X16, 276, 0)
};

static GXOamAttr redYoshi20[] = {
    SPRITE(-3, -23, SPRITE_32X16, 342, 0),
    SPRITE(-15, -46, SPRITE_32X32, 131, 0),
    SPRITE(-14, -23, SPRITE_32X32, 261, 0),
    SPRITE(-32, -20, SPRITE_32X16, 394, 0),
    SPRITE(-16, -13, SPRITE_16X32 | SPRITE_FLIP_H, 409, 0),
    LAST_SPRITE(2, -14, SPRITE_16X32, 409, 0)
};

static GXOamAttr redYoshi8[] = {
    SPRITE(-1, 0, SPRITE_16X16, 282, 0),
    SPRITE(-7, -9, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-12, -33, SPRITE_32X32, 8, 0),
    SPRITE(-11, -7, SPRITE_32X32, 146, 0),
    SPRITE(-2, -6, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    LAST_SPRITE(5, 1, SPRITE_16X16, 282, 0)
};

static GXOamAttr redYoshi19[] = {
    SPRITE(0, -19, SPRITE_32X16, 371, 0),
    SPRITE(-19, -33, SPRITE_32X32, 128, 0),
    SPRITE(-14, -13, SPRITE_32X32, 261, 0),
    SPRITE(-17, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 0),
    SPRITE(1, 2, SPRITE_16X16, 280, 0),
    LAST_SPRITE(-33, -8, SPRITE_32X16, 394, 0)
};

static GXOamAttr redYoshi3[] = {
    SPRITE(-4, -10, SPRITE_16X32, 242, 0),
    SPRITE(-13, 5, SPRITE_16X16, 278, 0),
    SPRITE(-2, -27, SPRITE_32X32, 12, 0),
    SPRITE(-16, -8, SPRITE_32X32, 142, 0),
    SPRITE(-6, 3, SPRITE_16X16, 278, 0),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 0)
};

static GXOamAttr redYoshi21[] = {
    SPRITE(-7, -59, SPRITE_32X32, 135, 0),
    SPRITE(-8, -38, SPRITE_16X32, 256, 0),
    SPRITE(1, -31, SPRITE_16X32, 409, 0),
    SPRITE(-17, -30, SPRITE_16X32 | SPRITE_FLIP_H, 409, 0),
    SPRITE(5, -31, SPRITE_16X16, 346, 0),
    LAST_SPRITE(-15, -55, SPRITE_16X32, 367, 0)
};

static GXOamAttr redYoshi27[] = {
    SPRITE(-10, -13, SPRITE_16X32, 242, 0),
    SPRITE(-16, 4, SPRITE_16X16, 280, 0),
    SPRITE(-11, -35, SPRITE_32X32, 4, 0),
    SPRITE(-25, -8, SPRITE_32X32, 142, 0),
    SPRITE(-10, 2, SPRITE_16X16, 280, 0),
    LAST_SPRITE(-7, -13, SPRITE_16X32, 242, 0)
};

static GXOamAttr redYoshi22[] = {
    SPRITE(-7, -61, SPRITE_32X32, 135, 0),
    SPRITE(-8, -40, SPRITE_16X32, 256, 0),
    SPRITE(1, -33, SPRITE_16X32, 409, 0),
    SPRITE(-17, -32, SPRITE_16X32 | SPRITE_FLIP_H, 409, 0),
    SPRITE(5, -33, SPRITE_16X16, 346, 0),
    LAST_SPRITE(-15, -57, SPRITE_16X32, 367, 0)
};

static GXOamAttr redYoshi12[] = {
    SPRITE(-5, 3, SPRITE_16X16, 282, 0),
    SPRITE(-2, -16, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 269, 0),
    SPRITE(-15, -32, SPRITE_32X32, 8, 0),
    SPRITE(-16, -6, SPRITE_32X32, 146, 0),
    SPRITE(1, -15, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 269, 0),
    LAST_SPRITE(0, 1, SPRITE_16X16, 282, 0)
};

static GXOamAttr redYoshi13[] = {
    SPRITE(-10, -10, SPRITE_16X16, 280, 0),
    SPRITE(-7, -22, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-9, -48, SPRITE_32X32, 4, 0),
    SPRITE(-5, -20, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-23, -21, SPRITE_32X32, 142, 0),
    LAST_SPRITE(-4, -12, SPRITE_16X16, 280, 0)
};

static GXOamAttr redYoshi23[] = {
    SPRITE(-3, -21, SPRITE_32X16, 342, 0),
    SPRITE(-14, -44, SPRITE_32X32, 131, 0),
    SPRITE(-14, -21, SPRITE_32X32, 261, 0),
    SPRITE(-32, -18, SPRITE_32X16, 394, 0),
    SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 409, 0),
    LAST_SPRITE(2, -12, SPRITE_16X32, 409, 0)
};

static GXOamAttr redYoshi28[] = {
    SPRITE(-4, -12, SPRITE_16X32, 242, 0),
    SPRITE(-14, 4, SPRITE_16X16, 278, 0),
    SPRITE(-1, -31, SPRITE_32X32, 8, 0),
    SPRITE(-19, -7, SPRITE_32X32, 142, 0),
    SPRITE(-7, 3, SPRITE_16X16, 278, 0),
    LAST_SPRITE(-1, -12, SPRITE_16X32, 242, 0)
};

static GXOamAttr redYoshi14[] = {
    SPRITE(-16, -4, SPRITE_16X16, 278, 0),
    SPRITE(-5, -16, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-3, -39, SPRITE_32X32, 8, 0),
    SPRITE(-3, -14, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-21, -15, SPRITE_32X32, 142, 0),
    LAST_SPRITE(-9, -5, SPRITE_16X16, 278, 0)
};

static GXOamAttr redYoshi24[] = {
    SPRITE(-2, -12, SPRITE_32X16, 342, 0),
    SPRITE(-15, -34, SPRITE_32X32, 131, 0),
    SPRITE(-14, -12, SPRITE_32X32, 261, 0),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 0),
    SPRITE(3, 4, SPRITE_16X16, 471, 0),
    LAST_SPRITE(-30, -17, SPRITE_32X16, 330, 0)
};

static GXOamAttr redYoshi25[] = {
    SPRITE(-17, -15, SPRITE_32X32, 139, 0),
    SPRITE(-25, 2, SPRITE_16X16, 269, 0),
    SPRITE(-7, -3, SPRITE_16X32, 259, 0),
    SPRITE(-7, -7, SPRITE_32X16, 342, 0),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 0),
    LAST_SPRITE(3, 4, SPRITE_16X16, 471, 0)
};

static GXOamAttr redYoshi7[] = {
    SPRITE(-3, 2, SPRITE_16X16, 282, 0),
    SPRITE(-7, -7, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    SPRITE(-11, -34, SPRITE_32X32, 8, 0),
    SPRITE(-12, -8, SPRITE_32X32, 146, 0),
    SPRITE(-1, -8, SPRITE_32X8 | SPRITE_FLIP_H, 265, 0),
    LAST_SPRITE(3, -2, SPRITE_16X16, 282, 0)
};

static GXOamAttr redYoshi6[] = {
    SPRITE(-1, 0, SPRITE_16X16, 276, 0),
    SPRITE(-5, -26, SPRITE_32X32, 20, 0),
    SPRITE(-8, 5, SPRITE_16X16, 280, 0),
    SPRITE(-18, -8, SPRITE_32X32, 142, 0),
    SPRITE(0, 3, SPRITE_16X16, 280, 0),
    LAST_SPRITE(3, -4, SPRITE_16X16, 276, 0)
};

static GXOamAttr redYoshi5[] = {
    SPRITE(-2, -27, SPRITE_32X32, 20, 0),
    SPRITE(-4, -10, SPRITE_16X32, 242, 0),
    SPRITE(-13, 5, SPRITE_16X16, 278, 0),
    SPRITE(-16, -8, SPRITE_32X32, 142, 0),
    SPRITE(-6, 3, SPRITE_16X16, 278, 0),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 0)
};

static GXOamAttr redYoshi4[] = {
    SPRITE(-2, -27, SPRITE_32X32, 16, 0),
    SPRITE(-4, -10, SPRITE_16X32, 242, 0),
    SPRITE(-13, 5, SPRITE_16X16, 278, 0),
    SPRITE(-16, -8, SPRITE_32X32, 142, 0),
    SPRITE(-6, 3, SPRITE_16X16, 278, 0),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 0)
};

static GXOamAttr redYoshi18[] = {
    SPRITE(-1, -12, SPRITE_16X16, 371, 0),
    SPRITE(15, -12, SPRITE_8X16, 373, 0),
    SPRITE(3, 4, SPRITE_16X16, 471, 0),
    SPRITE(-17, -24, SPRITE_32X32, 139, 0),
    SPRITE(-8, -8, SPRITE_16X32, 259, 0),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 0),
    LAST_SPRITE(-35, -2, SPRITE_32X16, 394, 0)
};

static GXOamAttr redYoshi2[] = {
    SPRITE(-12, -8, SPRITE_8X8, 272, 0),
    SPRITE(-12, -1, SPRITE_16X16, 304, 0),
    SPRITE(-14, 4, SPRITE_16X16, 471, 0),
    SPRITE(-16, -6, SPRITE_32X32, 146, 0),
    SPRITE(-7, 4, SPRITE_16X16, 471, 0),
    SPRITE(-12, -15, SPRITE_16X32, 242, 0),
    SPRITE(-16, -32, SPRITE_32X32, 0, 0),
    LAST_SPRITE(-2, -8, SPRITE_8X16, 277, 0)
};

static GXOamAttr redYoshi0[] = {
    SPRITE(-12, -9, SPRITE_8X8, 272, 0),
    SPRITE(-12, -2, SPRITE_16X16, 304, 0),
    SPRITE(-14, 4, SPRITE_16X16, 471, 0),
    SPRITE(-16, -8, SPRITE_32X32, 146, 0),
    SPRITE(-7, 4, SPRITE_16X16, 471, 0),
    SPRITE(-12, -15, SPRITE_16X32, 242, 0),
    SPRITE(-16, -34, SPRITE_32X32, 0, 0),
    LAST_SPRITE(-2, -9, SPRITE_8X16, 277, 0)
};

static GXOamAttr redYoshi1[] = {
    SPRITE(-12, -8, SPRITE_8X8, 272, 0),
    SPRITE(-12, -1, SPRITE_16X16, 304, 0),
    SPRITE(-14, 4, SPRITE_16X16, 471, 0),
    SPRITE(-16, -7, SPRITE_32X32, 146, 0),
    SPRITE(-7, 4, SPRITE_16X16, 471, 0),
    SPRITE(-12, -15, SPRITE_16X32, 242, 0),
    SPRITE(-16, -33, SPRITE_32X32, 0, 0),
    LAST_SPRITE(-2, -8, SPRITE_8X16, 277, 0)
};

GXOamAttr* redYoshiPictures[29] = {
    redYoshi0, redYoshi1, redYoshi2, redYoshi3, redYoshi4, redYoshi5, redYoshi6, redYoshi7, redYoshi8, redYoshi9,
    redYoshi10, redYoshi11, redYoshi12, redYoshi13, redYoshi14, redYoshi15, redYoshi16, redYoshi17, redYoshi18,
    redYoshi19, redYoshi20, redYoshi21, redYoshi22, redYoshi23, redYoshi24, redYoshi25, redYoshi26, redYoshi27,
    redYoshi28
};

static GXOamAttr greenYoshi16[] = {
    SPRITE(-17, 4, SPRITE_16X16, 278, 1),
    SPRITE(-8, -6, SPRITE_16X32, 240, 1),
    SPRITE(-1, -15, SPRITE_32X32, 24, 1),
    LAST_SPRITE(-32, -16, SPRITE_64X32, 149, 1)
};

static GXOamAttr greenYoshi17[] = {
    SPRITE(-12, 9, SPRITE_16X16, 282, 1),
    SPRITE(-22, 13, SPRITE_32X8, 265, 1),
    SPRITE(-1, -7, SPRITE_32X32, 24, 1),
    LAST_SPRITE(-31, -8, SPRITE_64X32, 149, 1)
};

static GXOamAttr greenYoshi15[] = {
    SPRITE(-12, 9, SPRITE_16X16, 282, 1),
    SPRITE(-22, 13, SPRITE_32X8, 265, 1),
    SPRITE(-1, -7, SPRITE_32X32, 28, 1),
    LAST_SPRITE(-31, -8, SPRITE_64X32, 149, 1)
};

static GXOamAttr greenYoshi10[] = {
    SPRITE(-7, 0, SPRITE_16X16, 407, 1),
    SPRITE(-11, -22, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 1),
    SPRITE(-16, -29, SPRITE_32X32, 4, 1),
    SPRITE(-17, -2, SPRITE_32X32, 146, 1),
    LAST_SPRITE(-4, 1, SPRITE_16X16, 407, 1)
};

static GXOamAttr greenYoshi11[] = {
    SPRITE(-7, 10, SPRITE_16X16, 407, 1),
    SPRITE(-12, -11, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 1),
    SPRITE(-12, -13, SPRITE_32X32, 20, 1),
    SPRITE(-16, 9, SPRITE_32X32, 146, 1),
    LAST_SPRITE(-3, 8, SPRITE_16X16, 407, 1)
};

static GXOamAttr greenYoshi9[] = {
    SPRITE(-8, 1, SPRITE_16X16, 407, 1),
    SPRITE(-12, -22, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 242, 1),
    SPRITE(-15, -28, SPRITE_32X32, 4, 1),
    SPRITE(-16, -2, SPRITE_32X32, 146, 1),
    LAST_SPRITE(-3, -1, SPRITE_16X16, 407, 1)
};

static GXOamAttr greenYoshi26[] = {
    SPRITE(-10, -8, SPRITE_16X16, 276, 1),
    SPRITE(-16, 4, SPRITE_16X16, 280, 1),
    SPRITE(-18, -34, SPRITE_32X32, 4, 1),
    SPRITE(-29, -7, SPRITE_32X32, 142, 1),
    SPRITE(-10, 2, SPRITE_16X16, 280, 1),
    LAST_SPRITE(-8, -10, SPRITE_16X16, 276, 1)
};

static GXOamAttr greenYoshi20[] = {
    SPRITE(-3, -23, SPRITE_32X16, 342, 1),
    SPRITE(-15, -46, SPRITE_32X32, 131, 1),
    SPRITE(-14, -23, SPRITE_32X32, 261, 1),
    SPRITE(-32, -20, SPRITE_32X16, 394, 1),
    SPRITE(-16, -13, SPRITE_16X32 | SPRITE_FLIP_H, 409, 1),
    LAST_SPRITE(2, -14, SPRITE_16X32, 409, 1)
};

static GXOamAttr greenYoshi8[] = {
    SPRITE(-1, 0, SPRITE_16X16, 282, 1),
    SPRITE(-7, -9, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-12, -33, SPRITE_32X32, 8, 1),
    SPRITE(-11, -7, SPRITE_32X32, 146, 1),
    SPRITE(-2, -6, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    LAST_SPRITE(5, 1, SPRITE_16X16, 282, 1)
};

static GXOamAttr greenYoshi19[] = {
    SPRITE(0, -19, SPRITE_32X16, 371, 1),
    SPRITE(-19, -33, SPRITE_32X32, 128, 1),
    SPRITE(-14, -13, SPRITE_32X32, 261, 1),
    SPRITE(-17, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 1),
    SPRITE(1, 2, SPRITE_16X16, 280, 1),
    LAST_SPRITE(-33, -8, SPRITE_32X16, 394, 1)
};

static GXOamAttr greenYoshi3[] = {
    SPRITE(-4, -10, SPRITE_16X32, 242, 1),
    SPRITE(-13, 5, SPRITE_16X16, 278, 1),
    SPRITE(-2, -27, SPRITE_32X32, 12, 1),
    SPRITE(-16, -8, SPRITE_32X32, 142, 1),
    SPRITE(-6, 3, SPRITE_16X16, 278, 1),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 1)
};

static GXOamAttr greenYoshi21[] = {
    SPRITE(-7, -59, SPRITE_32X32, 135, 1),
    SPRITE(-8, -38, SPRITE_16X32, 256, 1),
    SPRITE(1, -31, SPRITE_16X32, 409, 1),
    SPRITE(-17, -30, SPRITE_16X32 | SPRITE_FLIP_H, 409, 1),
    SPRITE(5, -31, SPRITE_16X16, 346, 1),
    LAST_SPRITE(-15, -55, SPRITE_16X32, 367, 1)
};

static GXOamAttr greenYoshi27[] = {
    SPRITE(-10, -13, SPRITE_16X32, 242, 1),
    SPRITE(-16, 4, SPRITE_16X16, 280, 1),
    SPRITE(-11, -35, SPRITE_32X32, 4, 1),
    SPRITE(-25, -8, SPRITE_32X32, 142, 1),
    SPRITE(-10, 2, SPRITE_16X16, 280, 1),
    LAST_SPRITE(-7, -13, SPRITE_16X32, 242, 1)
};

static GXOamAttr greenYoshi22[] = {
    SPRITE(-7, -61, SPRITE_32X32, 135, 1),
    SPRITE(-8, -40, SPRITE_16X32, 256, 1),
    SPRITE(1, -33, SPRITE_16X32, 409, 1),
    SPRITE(-17, -32, SPRITE_16X32 | SPRITE_FLIP_H, 409, 1),
    SPRITE(5, -33, SPRITE_16X16, 346, 1),
    LAST_SPRITE(-15, -57, SPRITE_16X32, 367, 1)
};

static GXOamAttr greenYoshi12[] = {
    SPRITE(-5, 3, SPRITE_16X16, 282, 1),
    SPRITE(-2, -16, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 269, 1),
    SPRITE(-15, -32, SPRITE_32X32, 8, 1),
    SPRITE(-16, -6, SPRITE_32X32, 146, 1),
    SPRITE(1, -15, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 269, 1),
    LAST_SPRITE(0, 1, SPRITE_16X16, 282, 1)
};

static GXOamAttr greenYoshi13[] = {
    SPRITE(-10, -10, SPRITE_16X16, 280, 1),
    SPRITE(-7, -22, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-9, -48, SPRITE_32X32, 4, 1),
    SPRITE(-5, -20, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-23, -21, SPRITE_32X32, 142, 1),
    LAST_SPRITE(-4, -12, SPRITE_16X16, 280, 1)
};

static GXOamAttr greenYoshi23[] = {
    SPRITE(-3, -21, SPRITE_32X16, 342, 1),
    SPRITE(-14, -44, SPRITE_32X32, 131, 1),
    SPRITE(-14, -21, SPRITE_32X32, 261, 1),
    SPRITE(-32, -18, SPRITE_32X16, 394, 1),
    SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 409, 1),
    LAST_SPRITE(2, -12, SPRITE_16X32, 409, 1)
};

static GXOamAttr greenYoshi28[] = {
    SPRITE(-4, -12, SPRITE_16X32, 242, 1),
    SPRITE(-14, 4, SPRITE_16X16, 278, 1),
    SPRITE(-1, -31, SPRITE_32X32, 8, 1),
    SPRITE(-19, -7, SPRITE_32X32, 142, 1),
    SPRITE(-7, 3, SPRITE_16X16, 278, 1),
    LAST_SPRITE(-1, -12, SPRITE_16X32, 242, 1)
};

static GXOamAttr greenYoshi14[] = {
    SPRITE(-16, -4, SPRITE_16X16, 278, 1),
    SPRITE(-5, -16, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-3, -39, SPRITE_32X32, 8, 1),
    SPRITE(-3, -14, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-21, -15, SPRITE_32X32, 142, 1),
    LAST_SPRITE(-9, -5, SPRITE_16X16, 278, 1)
};

static GXOamAttr greenYoshi24[] = {
    SPRITE(-2, -12, SPRITE_32X16, 342, 1),
    SPRITE(-15, -34, SPRITE_32X32, 131, 1),
    SPRITE(-14, -12, SPRITE_32X32, 261, 1),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 1),
    SPRITE(3, 4, SPRITE_16X16, 471, 1),
    LAST_SPRITE(-30, -17, SPRITE_32X16, 330, 1)
};

static GXOamAttr greenYoshi25[] = {
    SPRITE(-17, -15, SPRITE_32X32, 139, 1),
    SPRITE(-25, 2, SPRITE_16X16, 269, 1),
    SPRITE(-7, -3, SPRITE_16X32, 259, 1),
    SPRITE(-7, -7, SPRITE_32X16, 342, 1),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 1),
    LAST_SPRITE(3, 4, SPRITE_16X16, 471, 1)
};

static GXOamAttr greenYoshi7[] = {
    SPRITE(-3, 2, SPRITE_16X16, 282, 1),
    SPRITE(-7, -7, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    SPRITE(-11, -34, SPRITE_32X32, 8, 1),
    SPRITE(-12, -8, SPRITE_32X32, 146, 1),
    SPRITE(-1, -8, SPRITE_32X8 | SPRITE_FLIP_H, 265, 1),
    LAST_SPRITE(3, -2, SPRITE_16X16, 282, 1)
};

static GXOamAttr greenYoshi6[] = {
    SPRITE(-1, 0, SPRITE_16X16, 276, 1),
    SPRITE(-5, -26, SPRITE_32X32, 20, 1),
    SPRITE(-8, 5, SPRITE_16X16, 280, 1),
    SPRITE(-18, -8, SPRITE_32X32, 142, 1),
    SPRITE(0, 3, SPRITE_16X16, 280, 1),
    LAST_SPRITE(3, -4, SPRITE_16X16, 276, 1)
};

static GXOamAttr greenYoshi5[] = {
    SPRITE(-2, -27, SPRITE_32X32, 20, 1),
    SPRITE(-4, -10, SPRITE_16X32, 242, 1),
    SPRITE(-13, 5, SPRITE_16X16, 278, 1),
    SPRITE(-16, -8, SPRITE_32X32, 142, 1),
    SPRITE(-6, 3, SPRITE_16X16, 278, 1),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 1)
};

static GXOamAttr greenYoshi4[] = {
    SPRITE(-2, -27, SPRITE_32X32, 16, 1),
    SPRITE(-4, -10, SPRITE_16X32, 242, 1),
    SPRITE(-13, 5, SPRITE_16X16, 278, 1),
    SPRITE(-16, -8, SPRITE_32X32, 142, 1),
    SPRITE(-6, 3, SPRITE_16X16, 278, 1),
    LAST_SPRITE(1, -12, SPRITE_16X32, 242, 1)
};

static GXOamAttr greenYoshi18[] = {
    SPRITE(-1, -12, SPRITE_16X16, 371, 1),
    SPRITE(15, -12, SPRITE_8X16, 373, 1),
    SPRITE(3, 4, SPRITE_16X16, 471, 1),
    SPRITE(-17, -24, SPRITE_32X32, 139, 1),
    SPRITE(-8, -8, SPRITE_16X32, 259, 1),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 1),
    LAST_SPRITE(-35, -2, SPRITE_32X16, 394, 1)
};

static GXOamAttr greenYoshi2[] = {
    SPRITE(-12, -8, SPRITE_8X8, 272, 1),
    SPRITE(-12, -1, SPRITE_16X16, 304, 1),
    SPRITE(-14, 4, SPRITE_16X16, 471, 1),
    SPRITE(-16, -6, SPRITE_32X32, 146, 1),
    SPRITE(-7, 4, SPRITE_16X16, 471, 1),
    SPRITE(-12, -15, SPRITE_16X32, 242, 1),
    SPRITE(-16, -32, SPRITE_32X32, 0, 1),
    LAST_SPRITE(-2, -8, SPRITE_8X16, 277, 1)
};

static GXOamAttr greenYoshi0[] = {
    SPRITE(-12, -9, SPRITE_8X8, 272, 1),
    SPRITE(-12, -2, SPRITE_16X16, 304, 1),
    SPRITE(-14, 4, SPRITE_16X16, 471, 1),
    SPRITE(-16, -8, SPRITE_32X32, 146, 1),
    SPRITE(-7, 4, SPRITE_16X16, 471, 1),
    SPRITE(-12, -15, SPRITE_16X32, 242, 1),
    SPRITE(-16, -34, SPRITE_32X32, 0, 1),
    LAST_SPRITE(-2, -9, SPRITE_8X16, 277, 1)
};

static GXOamAttr greenYoshi1[] = {
    SPRITE(-12, -8, SPRITE_8X8, 272, 1),
    SPRITE(-12, -1, SPRITE_16X16, 304, 1),
    SPRITE(-14, 4, SPRITE_16X16, 471, 1),
    SPRITE(-16, -7, SPRITE_32X32, 146, 1),
    SPRITE(-7, 4, SPRITE_16X16, 471, 1),
    SPRITE(-12, -15, SPRITE_16X32, 242, 1),
    SPRITE(-16, -33, SPRITE_32X32, 0, 1),
    LAST_SPRITE(-2, -8, SPRITE_8X16, 277, 1)
};

GXOamAttr* greenYoshiPictures[29] = {
    greenYoshi0, greenYoshi1, greenYoshi2, greenYoshi3, greenYoshi4, greenYoshi5, greenYoshi6, greenYoshi7,
    greenYoshi8, greenYoshi9, greenYoshi10, greenYoshi11, greenYoshi12, greenYoshi13, greenYoshi14, greenYoshi15,
    greenYoshi16, greenYoshi17, greenYoshi18, greenYoshi19, greenYoshi20, greenYoshi21, greenYoshi22, greenYoshi23,
    greenYoshi24, greenYoshi25, greenYoshi26, greenYoshi27, greenYoshi28
};

static GXOamAttr yellowYoshi16[] = {
    SPRITE(1, 4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-8, -6, SPRITE_16X32 | SPRITE_FLIP_H, 240, 2),
    SPRITE(-31, -15, SPRITE_32X32 | SPRITE_FLIP_H, 24, 2),
    LAST_SPRITE(-32, -16, SPRITE_64X32 | SPRITE_FLIP_H, 149, 2)
};

static GXOamAttr yellowYoshi17[] = {
    SPRITE(-4, 9, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2),
    SPRITE(-10, 13, SPRITE_32X8 | SPRITE_FLIP_H, 265, 2),
    SPRITE(-31, -7, SPRITE_32X32 | SPRITE_FLIP_H, 24, 2),
    LAST_SPRITE(-33, -8, SPRITE_64X32 | SPRITE_FLIP_H, 149, 2)
};

static GXOamAttr yellowYoshi15[] = {
    SPRITE(-4, 9, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2),
    SPRITE(-10, 13, SPRITE_32X8 | SPRITE_FLIP_H, 265, 2),
    SPRITE(-31, -7, SPRITE_32X32 | SPRITE_FLIP_H, 28, 2),
    LAST_SPRITE(-33, -8, SPRITE_64X32 | SPRITE_FLIP_H, 149, 2)
};

static GXOamAttr yellowYoshi10[] = {
    SPRITE(-10, 0, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2),
    SPRITE(-6, -22, SPRITE_16X32 | SPRITE_FLIP_V, 242, 2),
    SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H, 4, 2),
    SPRITE(-16, -2, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    LAST_SPRITE(-13, 1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2)
};

static GXOamAttr yellowYoshi11[] = {
    SPRITE(-9, 10, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2),
    SPRITE(-4, -11, SPRITE_16X32 | SPRITE_FLIP_V, 242, 2),
    SPRITE(-20, -13, SPRITE_32X32 | SPRITE_FLIP_H, 20, 2),
    SPRITE(-16, 9, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    LAST_SPRITE(-13, 8, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2)
};

static GXOamAttr yellowYoshi9[] = {
    SPRITE(-7, 1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2),
    SPRITE(-3, -22, SPRITE_16X32 | SPRITE_FLIP_V, 242, 2),
    SPRITE(-16, -28, SPRITE_32X32 | SPRITE_FLIP_H, 4, 2),
    SPRITE(-15, -2, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    LAST_SPRITE(-12, -1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 2)
};

static GXOamAttr yellowYoshi26[] = {
    SPRITE(-6, -8, SPRITE_16X16 | SPRITE_FLIP_H, 276, 2),
    SPRITE(0, 4, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    SPRITE(-14, -34, SPRITE_32X32 | SPRITE_FLIP_H, 4, 2),
    SPRITE(-3, -7, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-6, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    LAST_SPRITE(-8, -10, SPRITE_16X16 | SPRITE_FLIP_H, 276, 2)
};

static GXOamAttr yellowYoshi20[] = {
    SPRITE(-3, -23, SPRITE_32X16, 342, 2),
    SPRITE(-15, -46, SPRITE_32X32, 131, 2),
    SPRITE(-14, -23, SPRITE_32X32, 261, 2),
    SPRITE(-32, -20, SPRITE_32X16, 394, 2),
    SPRITE(-16, -13, SPRITE_16X32 | SPRITE_FLIP_H, 409, 2),
    LAST_SPRITE(2, -14, SPRITE_16X32, 409, 2)
};

static GXOamAttr yellowYoshi8[] = {
    SPRITE(-15, 0, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2),
    SPRITE(-25, -9, SPRITE_32X8, 265, 2),
    SPRITE(-20, -33, SPRITE_32X32 | SPRITE_FLIP_H, 8, 2),
    SPRITE(-21, -7, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-30, -6, SPRITE_32X8, 265, 2),
    LAST_SPRITE(-21, 1, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2)
};

static GXOamAttr yellowYoshi19[] = {
    SPRITE(0, -19, SPRITE_32X16, 371, 2),
    SPRITE(-19, -33, SPRITE_32X32, 128, 2),
    SPRITE(-14, -13, SPRITE_32X32, 261, 2),
    SPRITE(-17, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    SPRITE(1, 2, SPRITE_16X16, 280, 2),
    LAST_SPRITE(-33, -8, SPRITE_32X16, 394, 2)
};

static GXOamAttr yellowYoshi3[] = {
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 12, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2)
};

static GXOamAttr yellowYoshi21[] = {
    SPRITE(-7, -59, SPRITE_32X32, 135, 2),
    SPRITE(-8, -38, SPRITE_16X32, 256, 2),
    SPRITE(1, -31, SPRITE_16X32, 409, 2),
    SPRITE(-17, -30, SPRITE_16X32 | SPRITE_FLIP_H, 409, 2),
    SPRITE(5, -31, SPRITE_16X16, 346, 2),
    LAST_SPRITE(-15, -55, SPRITE_16X32, 367, 2)
};

static GXOamAttr yellowYoshi27[] = {
    SPRITE(-6, -13, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(0, 4, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    SPRITE(-21, -35, SPRITE_32X32 | SPRITE_FLIP_H, 4, 2),
    SPRITE(-7, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-6, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    LAST_SPRITE(-9, -13, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2)
};

static GXOamAttr yellowYoshi22[] = {
    SPRITE(-7, -61, SPRITE_32X32, 135, 2),
    SPRITE(-8, -40, SPRITE_16X32, 256, 2),
    SPRITE(1, -33, SPRITE_16X32, 409, 2),
    SPRITE(-17, -32, SPRITE_16X32 | SPRITE_FLIP_H, 409, 2),
    SPRITE(5, -33, SPRITE_16X16, 346, 2),
    LAST_SPRITE(-15, -57, SPRITE_16X32, 367, 2)
};

static GXOamAttr yellowYoshi12[] = {
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2),
    SPRITE(-13, -16, SPRITE_16X16 | SPRITE_FLIP_V, 269, 2),
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H, 8, 2),
    SPRITE(-15, -6, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-16, -15, SPRITE_16X16 | SPRITE_FLIP_V, 269, 2),
    LAST_SPRITE(-15, 1, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2)
};

static GXOamAttr yellowYoshi13[] = {
    SPRITE(-6, -10, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    SPRITE(-25, -22, SPRITE_32X8, 265, 2),
    SPRITE(-23, -48, SPRITE_32X32 | SPRITE_FLIP_H, 4, 2),
    SPRITE(-27, -20, SPRITE_32X8, 265, 2),
    SPRITE(-9, -21, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    LAST_SPRITE(-12, -12, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2)
};

static GXOamAttr yellowYoshi23[] = {
    SPRITE(-3, -21, SPRITE_32X16, 342, 2),
    SPRITE(-14, -44, SPRITE_32X32, 131, 2),
    SPRITE(-14, -21, SPRITE_32X32, 261, 2),
    SPRITE(-32, -18, SPRITE_32X16, 394, 2),
    SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 409, 2),
    LAST_SPRITE(2, -12, SPRITE_16X32, 409, 2)
};

static GXOamAttr yellowYoshi28[] = {
    SPRITE(-4, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(6, 4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-23, -31, SPRITE_32X32 | SPRITE_FLIP_H, 8, 2),
    SPRITE(-5, -7, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-1, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    LAST_SPRITE(-7, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2)
};

static GXOamAttr yellowYoshi14[] = {
    SPRITE(0, -4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-27, -16, SPRITE_32X8, 265, 2),
    SPRITE(-29, -39, SPRITE_32X32 | SPRITE_FLIP_H, 8, 2),
    SPRITE(-29, -14, SPRITE_32X8, 265, 2),
    SPRITE(-11, -15, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    LAST_SPRITE(-7, -5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2)
};

static GXOamAttr yellowYoshi24[] = {
    SPRITE(-2, -12, SPRITE_32X16, 342, 2),
    SPRITE(-15, -34, SPRITE_32X32, 131, 2),
    SPRITE(-14, -12, SPRITE_32X32, 261, 2),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(3, 4, SPRITE_16X16, 471, 2),
    LAST_SPRITE(-30, -17, SPRITE_32X16, 330, 2)
};

static GXOamAttr yellowYoshi25[] = {
    SPRITE(-17, -15, SPRITE_32X32, 139, 2),
    SPRITE(-25, 2, SPRITE_16X16, 269, 2),
    SPRITE(-7, -3, SPRITE_16X32, 259, 2),
    SPRITE(-7, -7, SPRITE_32X16, 342, 2),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    LAST_SPRITE(3, 4, SPRITE_16X16, 471, 2)
};

static GXOamAttr yellowYoshi7[] = {
    SPRITE(-13, 2, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2),
    SPRITE(-25, -7, SPRITE_32X8, 265, 2),
    SPRITE(-21, -34, SPRITE_32X32 | SPRITE_FLIP_H, 8, 2),
    SPRITE(-20, -8, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-31, -8, SPRITE_32X8, 265, 2),
    LAST_SPRITE(-19, -2, SPRITE_16X16 | SPRITE_FLIP_H, 282, 2)
};

static GXOamAttr yellowYoshi6[] = {
    SPRITE(-15, 0, SPRITE_16X16 | SPRITE_FLIP_H, 276, 2),
    SPRITE(-27, -26, SPRITE_32X32 | SPRITE_FLIP_H, 20, 2),
    SPRITE(-8, 5, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    SPRITE(-14, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-16, 3, SPRITE_16X16 | SPRITE_FLIP_H, 280, 2),
    LAST_SPRITE(-19, -4, SPRITE_16X16 | SPRITE_FLIP_H, 276, 2)
};

static GXOamAttr yellowYoshi5[] = {
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 20, 2),
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2)
};

static GXOamAttr yellowYoshi4[] = {
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 16, 2),
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 2),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 2),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2)
};

static GXOamAttr yellowYoshi18[] = {
    SPRITE(-1, -12, SPRITE_16X16, 371, 2),
    SPRITE(15, -12, SPRITE_8X16, 373, 2),
    SPRITE(3, 4, SPRITE_16X16, 471, 2),
    SPRITE(-17, -24, SPRITE_32X32, 139, 2),
    SPRITE(-8, -8, SPRITE_16X32, 259, 2),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    LAST_SPRITE(-35, -2, SPRITE_32X16, 394, 2)
};

static GXOamAttr yellowYoshi2[] = {
    SPRITE(4, -8, SPRITE_8X8 | SPRITE_FLIP_H, 272, 2),
    SPRITE(-4, -1, SPRITE_16X16 | SPRITE_FLIP_H, 304, 2),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-16, -6, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H, 0, 2),
    LAST_SPRITE(-6, -8, SPRITE_8X16 | SPRITE_FLIP_H, 277, 2)
};

static GXOamAttr yellowYoshi0[] = {
    SPRITE(4, -9, SPRITE_8X8 | SPRITE_FLIP_H, 272, 2),
    SPRITE(-4, -2, SPRITE_16X16 | SPRITE_FLIP_H, 304, 2),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-16, -34, SPRITE_32X32 | SPRITE_FLIP_H, 0, 2),
    LAST_SPRITE(-6, -9, SPRITE_8X16 | SPRITE_FLIP_H, 277, 2)
};

static GXOamAttr yellowYoshi1[] = {
    SPRITE(4, -8, SPRITE_8X8 | SPRITE_FLIP_H, 272, 2),
    SPRITE(-4, -1, SPRITE_16X16 | SPRITE_FLIP_H, 304, 2),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-16, -7, SPRITE_32X32 | SPRITE_FLIP_H, 146, 2),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 2),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 2),
    SPRITE(-16, -33, SPRITE_32X32 | SPRITE_FLIP_H, 0, 2),
    LAST_SPRITE(-6, -8, SPRITE_8X16 | SPRITE_FLIP_H, 277, 2)
};

GXOamAttr* yellowYoshiPictures[29] = {
    yellowYoshi0, yellowYoshi1, yellowYoshi2, yellowYoshi3, yellowYoshi4, yellowYoshi5, yellowYoshi6, yellowYoshi7,
    yellowYoshi8, yellowYoshi9, yellowYoshi10, yellowYoshi11, yellowYoshi12, yellowYoshi13, yellowYoshi14,
    yellowYoshi15, yellowYoshi16, yellowYoshi17, yellowYoshi18, yellowYoshi19, yellowYoshi20, yellowYoshi21,
    yellowYoshi22, yellowYoshi23, yellowYoshi24, yellowYoshi25, yellowYoshi26, yellowYoshi27, yellowYoshi28
};

static GXOamAttr blueYoshi16[] = {
    SPRITE(1, 4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-8, -6, SPRITE_16X32 | SPRITE_FLIP_H, 240, 3),
    SPRITE(-31, -15, SPRITE_32X32 | SPRITE_FLIP_H, 24, 3),
    LAST_SPRITE(-32, -16, SPRITE_64X32 | SPRITE_FLIP_H, 149, 3)
};

static GXOamAttr blueYoshi17[] = {
    SPRITE(-4, 9, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3),
    SPRITE(-10, 13, SPRITE_32X8 | SPRITE_FLIP_H, 265, 3),
    SPRITE(-31, -7, SPRITE_32X32 | SPRITE_FLIP_H, 24, 3),
    LAST_SPRITE(-33, -8, SPRITE_64X32 | SPRITE_FLIP_H, 149, 3)
};

static GXOamAttr blueYoshi15[] = {
    SPRITE(-4, 9, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3),
    SPRITE(-10, 13, SPRITE_32X8 | SPRITE_FLIP_H, 265, 3),
    SPRITE(-31, -7, SPRITE_32X32 | SPRITE_FLIP_H, 28, 3),
    LAST_SPRITE(-33, -8, SPRITE_64X32 | SPRITE_FLIP_H, 149, 3)
};

static GXOamAttr blueYoshi10[] = {
    SPRITE(-10, 0, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3),
    SPRITE(-6, -22, SPRITE_16X32 | SPRITE_FLIP_V, 242, 3),
    SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H, 4, 3),
    SPRITE(-16, -2, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    LAST_SPRITE(-13, 1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3)
};

static GXOamAttr blueYoshi11[] = {
    SPRITE(-9, 10, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3),
    SPRITE(-4, -11, SPRITE_16X32 | SPRITE_FLIP_V, 242, 3),
    SPRITE(-20, -13, SPRITE_32X32 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-16, 9, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    LAST_SPRITE(-13, 8, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3)
};

static GXOamAttr blueYoshi9[] = {
    SPRITE(-7, 1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3),
    SPRITE(-3, -22, SPRITE_16X32 | SPRITE_FLIP_V, 242, 3),
    SPRITE(-16, -28, SPRITE_32X32 | SPRITE_FLIP_H, 4, 3),
    SPRITE(-15, -2, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    LAST_SPRITE(-12, -1, SPRITE_16X16 | SPRITE_FLIP_H, 407, 3)
};

static GXOamAttr blueYoshi26[] = {
    SPRITE(-6, -8, SPRITE_16X16 | SPRITE_FLIP_H, 276, 3),
    SPRITE(0, 4, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    SPRITE(-14, -34, SPRITE_32X32 | SPRITE_FLIP_H, 4, 3),
    SPRITE(-3, -7, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-6, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    LAST_SPRITE(-8, -10, SPRITE_16X16 | SPRITE_FLIP_H, 276, 3)
};

static GXOamAttr blueYoshi20[] = {
    SPRITE(-3, -23, SPRITE_32X16, 342, 3),
    SPRITE(-15, -46, SPRITE_32X32, 131, 3),
    SPRITE(-14, -23, SPRITE_32X32, 261, 3),
    SPRITE(-32, -20, SPRITE_32X16, 394, 3),
    SPRITE(-16, -13, SPRITE_16X32 | SPRITE_FLIP_H, 409, 3),
    LAST_SPRITE(2, -14, SPRITE_16X32, 409, 3)
};

static GXOamAttr blueYoshi8[] = {
    SPRITE(-15, 0, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3),
    SPRITE(-25, -9, SPRITE_32X8, 265, 3),
    SPRITE(-20, -33, SPRITE_32X32 | SPRITE_FLIP_H, 8, 3),
    SPRITE(-21, -7, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-30, -6, SPRITE_32X8, 265, 3),
    LAST_SPRITE(-21, 1, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3)
};

static GXOamAttr blueYoshi19[] = {
    SPRITE(0, -19, SPRITE_32X16, 371, 3),
    SPRITE(-19, -33, SPRITE_32X32, 128, 3),
    SPRITE(-14, -13, SPRITE_32X32, 261, 3),
    SPRITE(-17, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    SPRITE(1, 2, SPRITE_16X16, 280, 3),
    LAST_SPRITE(-33, -8, SPRITE_32X16, 394, 3)
};

static GXOamAttr blueYoshi3[] = {
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 12, 3),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3)
};

static GXOamAttr blueYoshi21[] = {
    SPRITE(-7, -59, SPRITE_32X32, 135, 3),
    SPRITE(-8, -38, SPRITE_16X32, 256, 3),
    SPRITE(1, -31, SPRITE_16X32, 409, 3),
    SPRITE(-17, -30, SPRITE_16X32 | SPRITE_FLIP_H, 409, 3),
    SPRITE(5, -31, SPRITE_16X16, 346, 3),
    LAST_SPRITE(-15, -55, SPRITE_16X32, 367, 3)
};

static GXOamAttr blueYoshi27[] = {
    SPRITE(-6, -13, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(0, 4, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    SPRITE(-21, -35, SPRITE_32X32 | SPRITE_FLIP_H, 4, 3),
    SPRITE(-7, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-6, 2, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    LAST_SPRITE(-9, -13, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3)
};

static GXOamAttr blueYoshi22[] = {
    SPRITE(-7, -61, SPRITE_32X32, 135, 3),
    SPRITE(-8, -40, SPRITE_16X32, 256, 3),
    SPRITE(1, -33, SPRITE_16X32, 409, 3),
    SPRITE(-17, -32, SPRITE_16X32 | SPRITE_FLIP_H, 409, 3),
    SPRITE(5, -33, SPRITE_16X16, 346, 3),
    LAST_SPRITE(-15, -57, SPRITE_16X32, 367, 3)
};

static GXOamAttr blueYoshi12[] = {
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3),
    SPRITE(-13, -16, SPRITE_16X16 | SPRITE_FLIP_V, 269, 3),
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H, 8, 3),
    SPRITE(-15, -6, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-16, -15, SPRITE_16X16 | SPRITE_FLIP_V, 269, 3),
    LAST_SPRITE(-15, 1, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3)
};

static GXOamAttr blueYoshi13[] = {
    SPRITE(-6, -10, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    SPRITE(-25, -22, SPRITE_32X8, 265, 3),
    SPRITE(-23, -48, SPRITE_32X32 | SPRITE_FLIP_H, 4, 3),
    SPRITE(-27, -20, SPRITE_32X8, 265, 3),
    SPRITE(-9, -21, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    LAST_SPRITE(-12, -12, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3)
};

static GXOamAttr blueYoshi23[] = {
    SPRITE(-3, -21, SPRITE_32X16, 342, 3),
    SPRITE(-14, -44, SPRITE_32X32, 131, 3),
    SPRITE(-14, -21, SPRITE_32X32, 261, 3),
    SPRITE(-32, -18, SPRITE_32X16, 394, 3),
    SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 409, 3),
    LAST_SPRITE(2, -12, SPRITE_16X32, 409, 3)
};

static GXOamAttr blueYoshi28[] = {
    SPRITE(-4, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(6, 4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-23, -31, SPRITE_32X32 | SPRITE_FLIP_H, 8, 3),
    SPRITE(-5, -7, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-1, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    LAST_SPRITE(-7, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3)
};

static GXOamAttr blueYoshi14[] = {
    SPRITE(0, -4, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-27, -16, SPRITE_32X8, 265, 3),
    SPRITE(-29, -39, SPRITE_32X32 | SPRITE_FLIP_H, 8, 3),
    SPRITE(-29, -14, SPRITE_32X8, 265, 3),
    SPRITE(-11, -15, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    LAST_SPRITE(-7, -5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3)
};

static GXOamAttr blueYoshi24[] = {
    SPRITE(-2, -12, SPRITE_32X16, 342, 3),
    SPRITE(-15, -34, SPRITE_32X32, 131, 3),
    SPRITE(-14, -12, SPRITE_32X32, 261, 3),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(3, 4, SPRITE_16X16, 471, 3),
    LAST_SPRITE(-30, -17, SPRITE_32X16, 330, 3)
};

static GXOamAttr blueYoshi25[] = {
    SPRITE(-17, -15, SPRITE_32X32, 139, 3),
    SPRITE(-25, 2, SPRITE_16X16, 269, 3),
    SPRITE(-7, -3, SPRITE_16X32, 259, 3),
    SPRITE(-7, -7, SPRITE_32X16, 342, 3),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    LAST_SPRITE(3, 4, SPRITE_16X16, 471, 3)
};

static GXOamAttr blueYoshi7[] = {
    SPRITE(-13, 2, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3),
    SPRITE(-25, -7, SPRITE_32X8, 265, 3),
    SPRITE(-21, -34, SPRITE_32X32 | SPRITE_FLIP_H, 8, 3),
    SPRITE(-20, -8, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-31, -8, SPRITE_32X8, 265, 3),
    LAST_SPRITE(-19, -2, SPRITE_16X16 | SPRITE_FLIP_H, 282, 3)
};

static GXOamAttr blueYoshi6[] = {
    SPRITE(-15, 0, SPRITE_16X16 | SPRITE_FLIP_H, 276, 3),
    SPRITE(-27, -26, SPRITE_32X32 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-8, 5, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    SPRITE(-14, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-16, 3, SPRITE_16X16 | SPRITE_FLIP_H, 280, 3),
    LAST_SPRITE(-19, -4, SPRITE_16X16 | SPRITE_FLIP_H, 276, 3)
};

static GXOamAttr blueYoshi5[] = {
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3)
};

static GXOamAttr blueYoshi4[] = {
    SPRITE(-30, -27, SPRITE_32X32 | SPRITE_FLIP_H, 16, 3),
    SPRITE(-12, -10, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-3, 5, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 142, 3),
    SPRITE(-10, 3, SPRITE_16X16 | SPRITE_FLIP_H, 278, 3),
    LAST_SPRITE(-17, -12, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3)
};

static GXOamAttr blueYoshi18[] = {
    SPRITE(-1, -12, SPRITE_16X16, 371, 3),
    SPRITE(15, -12, SPRITE_8X16, 373, 3),
    SPRITE(3, 4, SPRITE_16X16, 471, 3),
    SPRITE(-17, -24, SPRITE_32X32, 139, 3),
    SPRITE(-8, -8, SPRITE_16X32, 259, 3),
    SPRITE(-18, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    LAST_SPRITE(-35, -2, SPRITE_32X16, 394, 3)
};

static GXOamAttr blueYoshi2[] = {
    SPRITE(4, -8, SPRITE_8X8 | SPRITE_FLIP_H, 272, 3),
    SPRITE(-4, -1, SPRITE_16X16 | SPRITE_FLIP_H, 304, 3),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-16, -6, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H, 0, 3),
    LAST_SPRITE(-6, -8, SPRITE_8X16 | SPRITE_FLIP_H, 277, 3)
};

static GXOamAttr blueYoshi0[] = {
    SPRITE(4, -9, SPRITE_8X8 | SPRITE_FLIP_H, 272, 3),
    SPRITE(-4, -2, SPRITE_16X16 | SPRITE_FLIP_H, 304, 3),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-16, -8, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-16, -34, SPRITE_32X32 | SPRITE_FLIP_H, 0, 3),
    LAST_SPRITE(-6, -9, SPRITE_8X16 | SPRITE_FLIP_H, 277, 3)
};

static GXOamAttr blueYoshi1[] = {
    SPRITE(4, -8, SPRITE_8X8 | SPRITE_FLIP_H, 272, 3),
    SPRITE(-4, -1, SPRITE_16X16 | SPRITE_FLIP_H, 304, 3),
    SPRITE(-2, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-16, -7, SPRITE_32X32 | SPRITE_FLIP_H, 146, 3),
    SPRITE(-9, 4, SPRITE_16X16 | SPRITE_FLIP_H, 471, 3),
    SPRITE(-4, -15, SPRITE_16X32 | SPRITE_FLIP_H, 242, 3),
    SPRITE(-16, -33, SPRITE_32X32 | SPRITE_FLIP_H, 0, 3),
    LAST_SPRITE(-6, -8, SPRITE_8X16 | SPRITE_FLIP_H, 277, 3)
};

GXOamAttr* blueYoshiPictures[29] = {
    blueYoshi0, blueYoshi1, blueYoshi2, blueYoshi3, blueYoshi4, blueYoshi5, blueYoshi6, blueYoshi7, blueYoshi8,
    blueYoshi9, blueYoshi10, blueYoshi11, blueYoshi12, blueYoshi13, blueYoshi14, blueYoshi15, blueYoshi16, blueYoshi17,
    blueYoshi18, blueYoshi19, blueYoshi20, blueYoshi21, blueYoshi22, blueYoshi23, blueYoshi24, blueYoshi25,
    blueYoshi26, blueYoshi27, blueYoshi28
};

static GXOamAttr wingSprites[] = {
    LAST_SPRITE(-23, 0, SPRITE_32X64, 284, 4)
};

GXOamAttr* wingPicture = wingSprites;

}
