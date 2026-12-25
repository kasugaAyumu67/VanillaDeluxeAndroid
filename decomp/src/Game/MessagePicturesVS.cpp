// ov052
#include "Game/StageFX.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr battleDigit7[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 7, 1)
};

static GXOamAttr battleDigit5[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 5, 1)
};

static GXOamAttr battleDigit1[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 1, 1)
};

static GXOamAttr battleDigit0[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 0, 1)
};

static GXOamAttr battleDigit3[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 3, 1)
};

static GXOamAttr battleDigit8[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 8, 1)
};

static GXOamAttr timesSprites[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr luigiHeadSprites[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_256_COLORS, 2, 0)
};

static GXOamAttr marioHeadSprites[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr battleDigit4[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 4, 1)
};

static GXOamAttr battleDigit2[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 2, 1)
};

static GXOamAttr battleDigit9[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 9, 1)
};

static GXOamAttr battleDigit6[] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 6, 1)
};

GXOamAttr* MessagePictures::marioHead = marioHeadSprites;
GXOamAttr* MessagePictures::luigiHead = luigiHeadSprites;
GXOamAttr* MessagePictures::times = timesSprites;
GXOamAttr* MessagePictures::digits[10] = { battleDigit0, battleDigit1, battleDigit2, battleDigit3, battleDigit4, battleDigit5, battleDigit6, battleDigit7, battleDigit8, battleDigit9 };

GXOamAttr MessagePictures::marioName[] = {
    SPRITE(0, 0, SPRITE_32X16, 0, 1),
    SPRITE(32, 0, SPRITE_32X16, 2, 1),
    SPRITE(0, 24, SPRITE_32X16, 4, 4),
    LAST_SPRITE(32, 24, SPRITE_32X16, 6, 4)
};

GXOamAttr MessagePictures::luigiName[] = {
    SPRITE(0, 0, SPRITE_32X16, 8, 3),
    SPRITE(32, 0, SPRITE_32X16, 10, 3),
    SPRITE(0, 24, SPRITE_32X16, 4, 4),
    LAST_SPRITE(32, 24, SPRITE_32X16, 6, 4)
};

GXOamAttr MessagePictures::battleWin[] = {
    SPRITE(-112, -16, SPRITE_64X32, 0, 0),
    SPRITE(-49, -16, SPRITE_64X32, 8, 0),
    SPRITE(14, -16, SPRITE_64X32, 16, 0),
    LAST_SPRITE(77, -16, SPRITE_32X32, 24, 0)
};

GXOamAttr MessagePictures::battleLose[] = {
    SPRITE(-112, -16, SPRITE_64X32, 0, 0),
    SPRITE(-49, -16, SPRITE_64X32, 8, 0),
    SPRITE(14, -16, SPRITE_64X32, 16, 0),
    LAST_SPRITE(77, -16, SPRITE_32X32, 24, 0)
};
