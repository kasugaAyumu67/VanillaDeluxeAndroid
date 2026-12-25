// ov054
#include "Game/StageHUD.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr hudDigit4[] = {
    SPRITE(0, -8, SPRITE_8X16, 8, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 8, 0)
};

static GXOamAttr hudDigit2[] = {
    SPRITE(0, -8, SPRITE_8X16, 4, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 4, 0)
};

static GXOamAttr hudDigit0[] = {
    SPRITE(0, -8, SPRITE_8X16, 0, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 0, 0)
};

static GXOamAttr hudDigit6[] = {
    SPRITE(0, -8, SPRITE_8X16, 12, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 12, 0)
};

static GXOamAttr hudDigit7[] = {
    SPRITE(0, -8, SPRITE_8X16, 14, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 14, 0)
};

static GXOamAttr hudDigit8[] = {
    SPRITE(0, -8, SPRITE_8X16, 16, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 16, 0)
};

static GXOamAttr hudDigit1[] = {
    SPRITE(0, -8, SPRITE_8X16, 2, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 2, 0)
};

static GXOamAttr hudDigit5[] = {
    SPRITE(0, -8, SPRITE_8X16, 10, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 10, 0)
};

static GXOamAttr hudDigit3[] = {
    SPRITE(0, -8, SPRITE_8X16, 6, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 6, 0)
};

static GXOamAttr hudDigit9[] = {
    SPRITE(0, -8, SPRITE_8X16, 18, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 18, 0)
};

GXOamAttr* StagePictures::digits[10] = {
    hudDigit0, hudDigit1, hudDigit2, hudDigit3, hudDigit4, hudDigit5, hudDigit6, hudDigit7, hudDigit8, hudDigit9
};

GXOamAttr StagePictures::miniMushroom[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 392, 12)
};

GXOamAttr StagePictures::starCoin[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 436, 5)
};

GXOamAttr StagePictures::superMushroom[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 136, 9)
};

GXOamAttr StagePictures::blueShell[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 11)
};

GXOamAttr StagePictures::fireFlower[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 200, 10)
};

GXOamAttr StagePictures::megaMushroom[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 328, 13)
};

GXOamAttr StagePictures::checkpointFlag[] = {
    LAST_SPRITE(-13, -32, SPRITE_16X32, 488, 1)
};

GXOamAttr StagePictures::ghostHouse[] = {
    SPRITE(-9, -9, SPRITE_16X16, 78, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 78, 8)
};

GXOamAttr StagePictures::warpCannon[] = {
    SPRITE(-9, -9, SPRITE_16X16, 82, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 86, 8)
};

GXOamAttr StagePictures::tower[] = {
    SPRITE(-9, -9, SPRITE_16X16, 22, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 22, 8)
};

GXOamAttr StagePictures::challenge[] = {
    SPRITE(-16, 0, SPRITE_32X8, 496, 2),
    LAST_SPRITE(-16, -8, SPRITE_32X8, 500, 2)
};

GXOamAttr StagePictures::letterA[] = {
    SPRITE(-9, -9, SPRITE_16X16, 476, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 476, 6)
};

GXOamAttr StagePictures::two[] = {
    SPRITE(-9, -9, SPRITE_16X16, 30, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 30, 6)
};

GXOamAttr StagePictures::fortress[] = {
    SPRITE(-9, -9, SPRITE_16X16, 90, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 90, 8)
};

GXOamAttr StagePictures::four[] = {
    SPRITE(-9, -9, SPRITE_16X16, 38, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 38, 6)
};

GXOamAttr StagePictures::six[] = {
    SPRITE(-9, -9, SPRITE_16X16, 46, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 46, 6)
};

GXOamAttr StagePictures::unknownNode[] = {
    SPRITE(-9, -9, SPRITE_16X16, 70, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 74, 8)
};

GXOamAttr StagePictures::letterB[] = {
    SPRITE(-9, -9, SPRITE_16X16, 480, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 480, 6)
};

GXOamAttr StagePictures::seven[] = {
    SPRITE(-9, -9, SPRITE_16X16, 50, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 50, 6)
};

GXOamAttr StagePictures::eight[] = {
    SPRITE(-9, -9, SPRITE_16X16, 54, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 54, 6)
};

GXOamAttr StagePictures::noItem[] = {
    SPRITE(-24, -4, SPRITE_32X8, 408, 0),
    LAST_SPRITE(8, -4, SPRITE_16X8, 412, 0)
};

GXOamAttr StagePictures::castle[] = {
    SPRITE(-9, -9, SPRITE_16X16, 58, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 62, 8)
};

GXOamAttr StagePictures::five[] = {
    SPRITE(-9, -9, SPRITE_16X16, 42, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 42, 6)
};

GXOamAttr StagePictures::pipe[] = {
    SPRITE(-9, -9, SPRITE_16X16, 66, 8),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 66, 8)
};

GXOamAttr StagePictures::three[] = {
    SPRITE(-9, -9, SPRITE_16X16, 34, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 34, 6)
};

GXOamAttr StagePictures::letterC[] = {
    SPRITE(-9, -9, SPRITE_16X16, 484, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 484, 6)
};

GXOamAttr StagePictures::one[] = {
    SPRITE(-9, -9, SPRITE_16X16, 26, 6),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 26, 6)
};

GXOamAttr StagePictures::world[] = {
    SPRITE(7, -9, SPRITE_16X16, 94, 1),
    SPRITE(-25, -9, SPRITE_16X16, 98, 1),
    SPRITE(8, -8, SPRITE_16X16, 94, 1),
    LAST_SPRITE(-24, -8, SPRITE_16X16, 98, 1)
};

GXOamAttr StagePictures::frame[] = {
    SPRITE(0, 0, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 456, 5),
    SPRITE(-32, 0, SPRITE_32X32 | SPRITE_FLIP_V, 456, 5),
    SPRITE(0, -32, SPRITE_32X32 | SPRITE_FLIP_H, 456, 5),
    LAST_SPRITE(-32, -32, SPRITE_32X32, 456, 5)
};

GXOamAttr StagePictures::tower2[] = {
    SPRITE(14, 0, SPRITE_8X16, 20, 0),
    SPRITE(15, 1, SPRITE_8X16, 20, 0),
    SPRITE(0, 0, SPRITE_16X16, 22, 8),
    LAST_SPRITE(1, 1, SPRITE_16X16, 22, 8)
};

GXOamAttr StagePictures::touch[] = {
    SPRITE(32, 16, SPRITE_16X8, 414, 0),
    SPRITE(0, 0, SPRITE_32X16, 416, 0),
    SPRITE(32, 0, SPRITE_32X16, 424, 0),
    LAST_SPRITE(64, 0, SPRITE_16X16, 432, 0)
};

GXOamAttr StagePictures::marioHead[] = {
    SPRITE(-8, 0, SPRITE_16X16, 472, 3),
    SPRITE(-12, -24, SPRITE_16X16, 118, 7),
    SPRITE(4, -24, SPRITE_8X16, 122, 7),
    SPRITE(-12, -8, SPRITE_16X8, 124, 7),
    LAST_SPRITE(4, -8, SPRITE_8X8, 126, 7)
};

GXOamAttr StagePictures::luigiHead[] = {
    SPRITE(-8, 0, SPRITE_16X16, 472, 3),
    SPRITE(-12, -24, SPRITE_16X16, 127, 7),
    SPRITE(4, -24, SPRITE_8X16, 131, 7),
    SPRITE(-12, -8, SPRITE_16X8, 133, 7),
    LAST_SPRITE(4, -8, SPRITE_8X8, 135, 7)
};

GXOamAttr StagePictures::marioLives[] = {
    SPRITE(18, -8, SPRITE_8X16, 18, 0),
    SPRITE(9, -8, SPRITE_8X16, 18, 0),
    SPRITE(19, -7, SPRITE_8X16, 18, 0),
    SPRITE(10, -7, SPRITE_8X16, 18, 0),
    SPRITE(-10, -8, SPRITE_16X16, 114, 0),
    SPRITE(-9, -7, SPRITE_16X16, 114, 0),
    SPRITE(-32, -12, SPRITE_16X16, 118, 7),
    SPRITE(-16, -12, SPRITE_8X16, 122, 7),
    SPRITE(-32, 4, SPRITE_16X8, 124, 7),
    LAST_SPRITE(-16, 4, SPRITE_8X8, 126, 7)
};

GXOamAttr StagePictures::luigiLives[] = {
    SPRITE(18, -8, SPRITE_8X16, 18, 0),
    SPRITE(9, -8, SPRITE_8X16, 18, 0),
    SPRITE(19, -7, SPRITE_8X16, 18, 0),
    SPRITE(10, -7, SPRITE_8X16, 18, 0),
    SPRITE(-10, -8, SPRITE_16X16, 114, 0),
    SPRITE(-9, -7, SPRITE_16X16, 114, 0),
    SPRITE(-32, -12, SPRITE_16X16, 127, 7),
    SPRITE(-16, -12, SPRITE_8X16, 131, 7),
    SPRITE(-32, 4, SPRITE_16X8, 133, 7),
    LAST_SPRITE(-16, 4, SPRITE_8X8, 135, 7)
};

GXOamAttr StagePictures::score[] = {
    SPRITE(111, 0, SPRITE_8X16, 18, 0),
    SPRITE(103, 1, SPRITE_8X16, 18, 0),
    SPRITE(95, 2, SPRITE_8X16, 18, 0),
    SPRITE(87, 3, SPRITE_8X16, 18, 0),
    SPRITE(79, 4, SPRITE_8X16, 18, 0),
    SPRITE(71, 5, SPRITE_8X16, 18, 0),
    SPRITE(63, 6, SPRITE_8X16, 18, 0),
    SPRITE(55, 7, SPRITE_8X16, 18, 0),
    SPRITE(112, 1, SPRITE_8X16, 18, 0),
    SPRITE(104, 2, SPRITE_8X16, 18, 0),
    SPRITE(96, 3, SPRITE_8X16, 18, 0),
    SPRITE(88, 4, SPRITE_8X16, 18, 0),
    SPRITE(80, 5, SPRITE_8X16, 18, 0),
    SPRITE(72, 6, SPRITE_8X16, 18, 0),
    SPRITE(64, 7, SPRITE_8X16, 18, 0),
    SPRITE(56, 8, SPRITE_8X16, 18, 0),
    SPRITE(3, 11, SPRITE_32X16, 102, 0),
    LAST_SPRITE(35, 11, SPRITE_16X16, 110, 0)
};
