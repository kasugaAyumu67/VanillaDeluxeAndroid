// ov054
#include "Game/MegaMeter.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr counterDigit6[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 6, 0)
};

static GXOamAttr counterDigit5[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 5, 0)
};

static GXOamAttr counterDigit4[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 4, 0)
};

static GXOamAttr counterDigit3[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 3, 0)
};

static GXOamAttr counterDigit0[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 0, 0)
};

static GXOamAttr counterDigit2[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 2, 0)
};

static GXOamAttr counterDigit1[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 1, 0)
};

static GXOamAttr unusedMark4[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 17, 0)
};

static GXOamAttr unusedMark3[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 17, 0)
};

static GXOamAttr unusedMark2[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 17, 0)
};

static GXOamAttr unusedMark1[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 17, 0)
};

static GXOamAttr counterDigit9[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 9, 0)
};

static GXOamAttr counterDigit8[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 8, 0)
};

static GXOamAttr counterDigit7[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 7, 0)
};

GXOamAttr CounterPictures::eight[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 84, 0)
};

GXOamAttr CounterPictures::nine[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 68, 0)
};

GXOamAttr CounterPictures::two[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 78, 0)
};

GXOamAttr CounterPictures::one[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 77, 0)
};

GXOamAttr CounterPictures::zero[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 76, 0)
};

GXOamAttr CounterPictures::seven[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 83, 0)
};

GXOamAttr CounterPictures::six[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 82, 0)
};

GXOamAttr CounterPictures::five[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 81, 0)
};

GXOamAttr CounterPictures::four[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 80, 0)
};

GXOamAttr CounterPictures::starCoin[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 13, 5)
};

GXOamAttr CounterPictures::three[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 79, 0)
};

GXOamAttr CounterPictures::starCoins2[] = {
    SPRITE(26, 0, SPRITE_8X16, 68, 0),
    SPRITE(18, 0, SPRITE_8X16, 68, 0),
    LAST_SPRITE(0, 0, SPRITE_16X16, 69, 0)
};

GXOamAttr CounterPictures::starCoinsSpent[] = {
    SPRITE(28, 0, SPRITE_32X32, 13, 5),
    SPRITE(0, 8, SPRITE_32X16, 70, 6),
    SPRITE(59, 8, SPRITE_32X16, 72, 6),
    LAST_SPRITE(91, 8, SPRITE_32X16, 74, 6)
};

GXOamAttr CounterPictures::coins[] = {
    SPRITE(14, -8, SPRITE_8X16, 9, 0),
    SPRITE(6, -8, SPRITE_8X16, 9, 0),
    SPRITE(-10, -8, SPRITE_16X16, 10, 0),
    LAST_SPRITE(-23, -8, SPRITE_16X16, 11, 3)
};

GXOamAttr CounterPictures::time[] = {
    SPRITE(12, -8, SPRITE_8X16, 3, 0),
    SPRITE(4, -8, SPRITE_8X16, 3, 0),
    SPRITE(-4, -8, SPRITE_8X16, 3, 0),
    LAST_SPRITE(-20, -8, SPRITE_16X16, 12, 6)
};

GXOamAttr CounterPictures::starCoins3[] = {
    SPRITE(34, 0, SPRITE_8X16, 68, 0),
    SPRITE(26, 0, SPRITE_8X16, 68, 0),
    SPRITE(18, 0, SPRITE_8X16, 68, 0),
    LAST_SPRITE(0, 0, SPRITE_16X16, 69, 0)
};

GXOamAttr* CounterPictures::all[53] = {
    counterDigit0, counterDigit1, counterDigit2, counterDigit3, counterDigit4, counterDigit5, counterDigit6,
    counterDigit7, counterDigit8, counterDigit9, CounterPictures::coins, CounterPictures::time,
    CounterPictures::starCoin, unusedMark1, unusedMark2, MegaMeterPictures::frame, unusedMark3, unusedMark4,
    MegaMeterPictures::fill, MegaMeterPictures::fill0, MegaMeterPictures::fill1, MegaMeterPictures::fill2,
    MegaMeterPictures::fill3, MegaMeterPictures::fill4, MegaMeterPictures::fill5, MegaMeterPictures::fill6,
    MegaMeterPictures::fill7, MegaMeterPictures::fill8, MegaMeterPictures::fill9, MegaMeterPictures::fill10,
    MegaMeterPictures::fill11, MegaMeterPictures::fill12, MegaMeterPictures::fill13, MegaMeterPictures::fill14,
    MegaMeterPictures::fill15, MegaMeterPictures::fill16, MegaMeterPictures::fill17, MegaMeterPictures::fill18,
    MegaMeterPictures::fill19, MegaMeterPictures::full, CounterPictures::starCoins3, CounterPictures::starCoins2,
    CounterPictures::starCoinsSpent, CounterPictures::zero, CounterPictures::one, CounterPictures::two,
    CounterPictures::three, CounterPictures::four, CounterPictures::five, CounterPictures::six,
    CounterPictures::seven, CounterPictures::eight, CounterPictures::nine
};
