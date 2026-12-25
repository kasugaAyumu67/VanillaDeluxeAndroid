// ov052
#include "Game/StageScene.hpp"
#include "Graphics/SpriteList.hpp"
#include "VS/VSStatus.hpp"

static GXOamAttr vsCounterDigit3[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 3, 0)
};

static GXOamAttr vsCounterDigit4[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 4, 0)
};

static GXOamAttr vsCounterDigit2[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 2, 0)
};

static GXOamAttr vsCounterDigit1[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 1, 0)
};

static GXOamAttr vsCounterDigit0[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 0, 0)
};

static GXOamAttr vsUnusedMark4[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 13, 0)
};

static GXOamAttr vsUnusedMark3[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 13, 0)
};

static GXOamAttr vsUnusedMark2[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 13, 0)
};

static GXOamAttr vsUnusedMark1[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 13, 0)
};

static GXOamAttr vsCounterDigit9[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 9, 0)
};

static GXOamAttr vsCounterDigit8[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 8, 0)
};

static GXOamAttr vsCounterDigit7[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 7, 0)
};

static GXOamAttr vsCounterDigit6[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 6, 0)
};

static GXOamAttr vsCounterDigit5[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 5, 0)
};

GXOamAttr BattleCounterPictures::coins[] = {
    SPRITE(-6, -8, SPRITE_8X16, 8, 0),
    SPRITE(12, -8, SPRITE_8X16, 8, 0),
    SPRITE(3, -7, SPRITE_8X16, 10, 0),
    LAST_SPRITE(-22, -8, SPRITE_16X16, 11, 5)
};

GXOamAttr* BattleCounterPictures::all[25] = {
    vsCounterDigit0, vsCounterDigit1, vsCounterDigit2, vsCounterDigit3, vsCounterDigit4, vsCounterDigit5,
    vsCounterDigit6, vsCounterDigit7, vsCounterDigit8, vsCounterDigit9, BattleCounterPictures::coins,
    VSStatus::StarCounter::smallStar, vsUnusedMark1, VSStatus::WinCounter::marioName,
    VSStatus::WinCounter::luigiName, VSStatus::LivesCounter::marioHead, VSStatus::LivesCounter::luigiHead,
    vsUnusedMark2, vsUnusedMark3, vsUnusedMark4, VSStatus::StarCounter::largeStar,
    VSStatus::WinCounter::marioPanel, VSStatus::WinCounter::luigiPanel, VSStatus::WinCounter::marioCoin,
    VSStatus::WinCounter::luigiCoin
};
