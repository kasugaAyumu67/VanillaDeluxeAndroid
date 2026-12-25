// ov054
#include "Graphics/SpriteList.hpp"
#include "WorldMap/WorldMapPictures.hpp"

static GXOamAttr mapDigit2[] = {
    SPRITE(0, -8, SPRITE_8X16, 2, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 2, 0)
};

static GXOamAttr mapDigit3[] = {
    SPRITE(0, -8, SPRITE_8X16, 3, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 3, 0)
};

static GXOamAttr mapDigit1[] = {
    SPRITE(0, -8, SPRITE_8X16, 1, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 1, 0)
};

static GXOamAttr mapDigit5[] = {
    SPRITE(0, -8, SPRITE_8X16, 5, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 5, 0)
};

static GXOamAttr mapDigit6[] = {
    SPRITE(0, -8, SPRITE_8X16, 6, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 6, 0)
};

static GXOamAttr mapDigit7[] = {
    SPRITE(0, -8, SPRITE_8X16, 7, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 7, 0)
};

static GXOamAttr mapDigit9[] = {
    SPRITE(0, -8, SPRITE_8X16, 9, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 9, 0)
};

static GXOamAttr mapDigit8[] = {
    SPRITE(0, -8, SPRITE_8X16, 8, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 8, 0)
};

static GXOamAttr mapDigit0[] = {
    SPRITE(0, -8, SPRITE_8X16, 0, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 0, 0)
};

static GXOamAttr mapDigit4[] = {
    SPRITE(0, -8, SPRITE_8X16, 4, 0),
    LAST_SPRITE(1, -7, SPRITE_8X16, 4, 0)
};

GXOamAttr WorldMapPictures::fireFlower[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 72, 11)
};

GXOamAttr WorldMapPictures::starCoinFound[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 41, 2)
};

GXOamAttr WorldMapPictures::leftArrow[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 86, 0)
};

GXOamAttr WorldMapPictures::starCoin[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 42, 2)
};

GXOamAttr WorldMapPictures::starCoinMissing[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 88, 2)
};

GXOamAttr WorldMapPictures::challengeMode[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 89, 2)
};

GXOamAttr WorldMapPictures::rightArrow[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 87, 0)
};

GXOamAttr WorldMapPictures::superMushroom[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 68, 13)
};

GXOamAttr WorldMapPictures::blueShell[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 76, 12)
};

GXOamAttr WorldMapPictures::fork[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 32, 3)
};

GXOamAttr WorldMapPictures::megaMushroom[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 80, 13)
};

GXOamAttr WorldMapPictures::miniMushroom[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 84, 12)
};

GXOamAttr WorldMapPictures::arrow[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 85, 3)
};

GXOamAttr WorldMapPictures::pipe[] = {
    SPRITE(-9, -9, SPRITE_16X16, 21, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 21, 3)
};

GXOamAttr WorldMapPictures::toadHouse[] = {
    SPRITE(-9, -9, SPRITE_16X16, 22, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 23, 3)
};

GXOamAttr WorldMapPictures::ghostHouse[] = {
    SPRITE(-9, -9, SPRITE_16X16, 24, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 24, 3)
};

GXOamAttr WorldMapPictures::tower[] = {
    SPRITE(-9, -9, SPRITE_16X16, 27, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 27, 3)
};

GXOamAttr WorldMapPictures::castle[] = {
    SPRITE(-9, -9, SPRITE_16X16, 29, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 29, 3)
};

GXOamAttr WorldMapPictures::cannon[] = {
    SPRITE(-9, -9, SPRITE_16X16, 25, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 26, 3)
};

GXOamAttr WorldMapPictures::finalCastle[] = {
    SPRITE(-9, -9, SPRITE_16X16, 30, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 31, 0)
};

GXOamAttr WorldMapPictures::letterC[] = {
    SPRITE(-9, -9, SPRITE_16X16, 20, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 1)
};

GXOamAttr WorldMapPictures::one[] = {
    SPRITE(-9, -9, SPRITE_16X16, 10, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 10, 1)
};

GXOamAttr WorldMapPictures::two[] = {
    SPRITE(-9, -9, SPRITE_16X16, 11, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 11, 1)
};

GXOamAttr WorldMapPictures::four[] = {
    SPRITE(-9, -9, SPRITE_16X16, 13, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 13, 1)
};

GXOamAttr WorldMapPictures::five[] = {
    SPRITE(-9, -9, SPRITE_16X16, 14, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 14, 1)
};

GXOamAttr WorldMapPictures::six[] = {
    SPRITE(-9, -9, SPRITE_16X16, 15, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 15, 1)
};

GXOamAttr WorldMapPictures::seven[] = {
    SPRITE(-9, -9, SPRITE_16X16, 16, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 16, 1)
};

GXOamAttr WorldMapPictures::three[] = {
    SPRITE(-9, -9, SPRITE_16X16, 12, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 12, 1)
};

GXOamAttr WorldMapPictures::eight[] = {
    SPRITE(-9, -9, SPRITE_16X16, 17, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 17, 1)
};

GXOamAttr WorldMapPictures::letterA[] = {
    SPRITE(-9, -9, SPRITE_16X16, 18, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 18, 1)
};

GXOamAttr WorldMapPictures::letterB[] = {
    SPRITE(-9, -9, SPRITE_16X16, 19, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 19, 1)
};

GXOamAttr WorldMapPictures::tower2[] = {
    SPRITE(5, -9, SPRITE_8X16, 28, 3),
    SPRITE(6, -8, SPRITE_8X16, 28, 3),
    SPRITE(-9, -9, SPRITE_16X16, 27, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 27, 3)
};

GXOamAttr WorldMapPictures::itemFrame[] = {
    SPRITE(-24, -24, SPRITE_32X32, 59, 1),
    SPRITE(8, -24, SPRITE_16X32, 63, 1),
    SPRITE(-24, 8, SPRITE_32X16, 65, 1),
    LAST_SPRITE(8, 8, SPRITE_16X16, 67, 1)
};

GXOamAttr WorldMapPictures::starCoins2[] = {
    SPRITE(25, 0, SPRITE_8X16, 9, 0),
    SPRITE(17, 0, SPRITE_8X16, 9, 0),
    SPRITE(26, 1, SPRITE_8X16, 9, 0),
    SPRITE(18, 1, SPRITE_8X16, 9, 0),
    SPRITE(0, 0, SPRITE_16X16, 58, 0),
    LAST_SPRITE(1, 1, SPRITE_16X16, 58, 0)
};

GXOamAttr WorldMapPictures::world[] = {
    SPRITE(-9, -9, SPRITE_16X16, 33, 1),
    SPRITE(-8, -8, SPRITE_16X16, 33, 1),
    SPRITE(-41, -9, SPRITE_16X16, 34, 1),
    SPRITE(-40, -8, SPRITE_16X16, 34, 1),
    SPRITE(-48, -8, SPRITE_32X16, 35, 3),
    SPRITE(-16, -8, SPRITE_32X16, 37, 3),
    LAST_SPRITE(16, -8, SPRITE_32X16, 39, 3)
};

GXOamAttr WorldMapPictures::starCoinsSpent[] = {
    SPRITE(-29, -16, SPRITE_32X32, 42, 2),
    SPRITE(-58, -8, SPRITE_32X16, 46, 1),
    SPRITE(2, -8, SPRITE_32X16, 48, 1),
    SPRITE(34, -8, SPRITE_32X16, 50, 1),
    SPRITE(-57, -7, SPRITE_32X16, 52, 1),
    SPRITE(3, -7, SPRITE_32X16, 54, 1),
    LAST_SPRITE(35, -7, SPRITE_32X16, 56, 1)
};

GXOamAttr WorldMapPictures::starCoins3[] = {
    SPRITE(33, 0, SPRITE_8X16, 9, 0),
    SPRITE(25, 0, SPRITE_8X16, 9, 0),
    SPRITE(17, 0, SPRITE_8X16, 9, 0),
    SPRITE(34, 1, SPRITE_8X16, 9, 0),
    SPRITE(26, 1, SPRITE_8X16, 9, 0),
    SPRITE(18, 1, SPRITE_8X16, 9, 0),
    SPRITE(0, 0, SPRITE_16X16, 58, 0),
    LAST_SPRITE(1, 1, SPRITE_16X16, 58, 0)
};

GXOamAttr* WorldMapPictures::all[47] = {
    mapDigit0, mapDigit1, mapDigit2, mapDigit3, mapDigit4, mapDigit5, mapDigit6, mapDigit7, mapDigit8, mapDigit9,
    WorldMapPictures::one, WorldMapPictures::two, WorldMapPictures::three, WorldMapPictures::four,
    WorldMapPictures::five, WorldMapPictures::six, WorldMapPictures::seven, WorldMapPictures::eight,
    WorldMapPictures::letterA, WorldMapPictures::letterB, WorldMapPictures::letterC, WorldMapPictures::pipe,
    WorldMapPictures::toadHouse, WorldMapPictures::ghostHouse, WorldMapPictures::cannon, WorldMapPictures::tower,
    WorldMapPictures::tower2, WorldMapPictures::castle, WorldMapPictures::finalCastle, WorldMapPictures::fork,
    WorldMapPictures::world, WorldMapPictures::starCoinFound, WorldMapPictures::starCoinsSpent,
    WorldMapPictures::starCoins3, WorldMapPictures::starCoins2, WorldMapPictures::itemFrame,
    WorldMapPictures::superMushroom, WorldMapPictures::fireFlower, WorldMapPictures::blueShell,
    WorldMapPictures::megaMushroom, WorldMapPictures::miniMushroom, WorldMapPictures::arrow,
    WorldMapPictures::leftArrow, WorldMapPictures::rightArrow, WorldMapPictures::starCoin,
    WorldMapPictures::starCoinMissing, WorldMapPictures::challengeMode
};
