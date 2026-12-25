// ov129
#include "Graphics/SpriteList.hpp"
#include "Minigame/Betting.hpp"
#include "Minigame/PlayingCard.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

// The lists have a namespace so that their names differ from those in ov128's CommonPictures.cpp.
namespace VersusPictures {}
using namespace VersusPictures;

namespace VersusPictures {

static const GXOamAttr metersSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 536, 10) };
static const GXOamAttr crossSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 534, 12) };
static const GXOamAttr coinSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 650, 14) };
static const GXOamAttr timeSprites[] = { LAST_SPRITE(-16, -4, SPRITE_32X8, 662, 8) };
static const GXOamAttr pointsSprites[] = { LAST_SPRITE(-16, -8, SPRITE_32X16, 732, 14) };
static const GXOamAttr redPointsSprites[] = { LAST_SPRITE(-16, -8, SPRITE_32X16, 732, 10) };
static const GXOamAttr highScoreSprites[] = {
    SPRITE(2, -8, SPRITE_32X16, 732, 14),
    LAST_SPRITE(-29, -8, SPRITE_32X16, 728, 14)
};
static const GXOamAttr starSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 666, 8) };
static const GXOamAttr redPlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 10) };
static const GXOamAttr greenPlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 11) };
static const GXOamAttr yellowPlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 8) };
static const GXOamAttr bluePlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 12) };
static const GXOamAttr orangePlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 14) };
static const GXOamAttr whitePlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 13) };
static const GXOamAttr redMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 10) };
static const GXOamAttr greenMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 11) };
static const GXOamAttr yellowMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 8) };
static const GXOamAttr blueMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 12) };
static const GXOamAttr orangeMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 14) };
static const GXOamAttr whiteMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 13) };
static const GXOamAttr touchSprites[] = {
    SPRITE(-5, 6, SPRITE_16X16, 532, 13),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 528, 13)
};
static const GXOamAttr touchPressedSprites[] = {
    SPRITE(-7, 3, SPRITE_16X16, 532, 13),
    SPRITE(-16, -16, SPRITE_32X16, 528, 13),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 519, 13)
};
static const GXOamAttr redNdSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 542, 10) };
static const GXOamAttr yellowTimesSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 725, 8) };
static const GXOamAttr whiteTimesSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 725, 13) };
static const GXOamAttr yellowMinuteSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 724, 8) };
static const GXOamAttr yellowSecondSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 756, 8) };
static const GXOamAttr whiteMinuteSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 724, 13) };
static const GXOamAttr whiteSecondSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 756, 13) };
static const GXOamAttr equalsSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 660, 13) };
static const GXOamAttr handSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 532, 13) };

}

const GXOamAttr* const VersusGame::pictures[VERSUS_PICTURE_COUNT] = {
    metersSprites, crossSprites, coinSprites, timeSprites,
    pointsSprites, redPointsSprites, highScoreSprites, starSprites,
    redPlusSprites, greenPlusSprites, yellowPlusSprites, bluePlusSprites,
    orangePlusSprites, whitePlusSprites, redMinusSprites, greenMinusSprites,
    yellowMinusSprites, blueMinusSprites, orangeMinusSprites, whiteMinusSprites,
    touchSprites, touchPressedSprites, redNdSprites, yellowTimesSprites,
    whiteTimesSprites, yellowMinuteSprites, yellowSecondSprites, whiteMinuteSprites,
    whiteSecondSprites, equalsSprites, handSprites
};

// ---------------------------------------------------------------- digits

namespace VersusPictures {

static const GXOamAttr yellow0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 8) };
static const GXOamAttr yellow1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 8) };
static const GXOamAttr yellow2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 8) };
static const GXOamAttr yellow3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 8) };
static const GXOamAttr yellow4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 8) };
static const GXOamAttr yellow5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 8) };
static const GXOamAttr yellow6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 8) };
static const GXOamAttr yellow7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 8) };
static const GXOamAttr yellow8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 8) };
static const GXOamAttr yellow9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 8) };
static const GXOamAttr whiteSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 13) };
static const GXOamAttr whiteSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 13) };
static const GXOamAttr whiteSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 13) };
static const GXOamAttr whiteSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 13) };
static const GXOamAttr whiteSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 13) };
static const GXOamAttr whiteSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 13) };
static const GXOamAttr whiteSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 13) };
static const GXOamAttr whiteSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 13) };
static const GXOamAttr whiteSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 13) };
static const GXOamAttr whiteSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 13) };
static const GXOamAttr red0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 10) };
static const GXOamAttr red1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 10) };
static const GXOamAttr red2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 10) };
static const GXOamAttr red3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 10) };
static const GXOamAttr red4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 10) };
static const GXOamAttr red5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 10) };
static const GXOamAttr red6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 10) };
static const GXOamAttr red7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 10) };
static const GXOamAttr red8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 10) };
static const GXOamAttr red9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 10) };
static const GXOamAttr redSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 10) };
static const GXOamAttr redSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 10) };
static const GXOamAttr redSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 10) };
static const GXOamAttr redSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 10) };
static const GXOamAttr redSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 10) };
static const GXOamAttr redSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 10) };
static const GXOamAttr redSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 10) };
static const GXOamAttr redSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 10) };
static const GXOamAttr redSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 10) };
static const GXOamAttr redSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 10) };
static const GXOamAttr blue0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 12) };
static const GXOamAttr blue1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 12) };
static const GXOamAttr blue2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 12) };
static const GXOamAttr blue3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 12) };
static const GXOamAttr blue4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 12) };
static const GXOamAttr blue5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 12) };
static const GXOamAttr blue6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 12) };
static const GXOamAttr blue7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 12) };
static const GXOamAttr blue8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 12) };
static const GXOamAttr blue9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 12) };
static const GXOamAttr yellowSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 8) };
static const GXOamAttr yellowSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 8) };
static const GXOamAttr yellowSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 8) };
static const GXOamAttr yellowSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 8) };
static const GXOamAttr yellowSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 8) };
static const GXOamAttr yellowSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 8) };
static const GXOamAttr yellowSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 8) };
static const GXOamAttr yellowSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 8) };
static const GXOamAttr yellowSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 8) };
static const GXOamAttr yellowSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 8) };
static const GXOamAttr white0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 13) };
static const GXOamAttr white1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 13) };
static const GXOamAttr white2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 13) };
static const GXOamAttr white3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 13) };
static const GXOamAttr white4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 13) };
static const GXOamAttr white5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 13) };
static const GXOamAttr white6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 13) };
static const GXOamAttr white7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 13) };
static const GXOamAttr white8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 13) };
static const GXOamAttr white9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 13) };
static const GXOamAttr blueSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 12) };
static const GXOamAttr blueSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 12) };
static const GXOamAttr blueSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 12) };
static const GXOamAttr blueSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 12) };
static const GXOamAttr blueSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 12) };
static const GXOamAttr blueSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 12) };
static const GXOamAttr blueSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 12) };
static const GXOamAttr blueSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 12) };
static const GXOamAttr blueSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 12) };
static const GXOamAttr blueSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 12) };
static const GXOamAttr green0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 11) };
static const GXOamAttr green1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 11) };
static const GXOamAttr green2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 11) };
static const GXOamAttr green3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 11) };
static const GXOamAttr green4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 11) };
static const GXOamAttr green5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 11) };
static const GXOamAttr green6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 11) };
static const GXOamAttr green7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 11) };
static const GXOamAttr green8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 11) };
static const GXOamAttr green9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 11) };
static const GXOamAttr greenSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 11) };
static const GXOamAttr greenSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 11) };
static const GXOamAttr greenSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 11) };
static const GXOamAttr greenSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 11) };
static const GXOamAttr greenSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 11) };
static const GXOamAttr greenSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 11) };
static const GXOamAttr greenSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 11) };
static const GXOamAttr greenSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 11) };
static const GXOamAttr greenSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 11) };
static const GXOamAttr greenSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 11) };

}

const GXOamAttr* const VersusGame::digitPictures[VERSUS_DIGIT_PICTURE_COUNT] = {
    yellow0, yellow1, yellow2, yellow3, yellow4,
    yellow5, yellow6, yellow7, yellow8, yellow9,
    whiteSmall0, whiteSmall1, whiteSmall2, whiteSmall3, whiteSmall4,
    whiteSmall5, whiteSmall6, whiteSmall7, whiteSmall8, whiteSmall9,
    red0, red1, red2, red3, red4,
    red5, red6, red7, red8, red9,
    redSmall0, redSmall1, redSmall2, redSmall3, redSmall4,
    redSmall5, redSmall6, redSmall7, redSmall8, redSmall9,
    blue0, blue1, blue2, blue3, blue4,
    blue5, blue6, blue7, blue8, blue9,
    yellowSmall0, yellowSmall1, yellowSmall2, yellowSmall3, yellowSmall4,
    yellowSmall5, yellowSmall6, yellowSmall7, yellowSmall8, yellowSmall9,
    white0, white1, white2, white3, white4,
    white5, white6, white7, white8, white9,
    blueSmall0, blueSmall1, blueSmall2, blueSmall3, blueSmall4,
    blueSmall5, blueSmall6, blueSmall7, blueSmall8, blueSmall9,
    green0, green1, green2, green3, green4,
    green5, green6, green7, green8, green9,
    greenSmall0, greenSmall1, greenSmall2, greenSmall3, greenSmall4,
    greenSmall5, greenSmall6, greenSmall7, greenSmall8, greenSmall9
};

// ---------------------------------------------------------------- words

namespace VersusPictures {

static const GXOamAttr ofThreeSprites[] = {
    SPRITE(5, 0, SPRITE_8X16, 604, 8),
    SPRITE(-10, 0, SPRITE_16X16, 606, 8),
    SPRITE(-22, -16, SPRITE_32X16, 539, 8),
    LAST_SPRITE(10, -16, SPRITE_8X16, 543, 8)
};
static const GXOamAttr ofFiveSprites[] = {
    SPRITE(5, 0, SPRITE_8X16, 605, 8),
    SPRITE(-10, 0, SPRITE_16X16, 606, 8),
    SPRITE(-22, -16, SPRITE_32X16, 539, 8),
    LAST_SPRITE(10, -16, SPRITE_8X16, 543, 8)
};
static const GXOamAttr ofSevenSprites[] = {
    SPRITE(5, 0, SPRITE_8X16, 603, 8),
    SPRITE(-10, 0, SPRITE_16X16, 606, 8),
    SPRITE(-22, -16, SPRITE_32X16, 539, 8),
    LAST_SPRITE(10, -16, SPRITE_8X16, 543, 8)
};

}

const GXOamAttr* const VersusGame::roundPictures[3] = {
    ofThreeSprites, ofFiveSprites, ofSevenSprites
};

namespace VersusPictures {

static const GXOamAttr firstSprites[] = {
    SPRITE(7, -8, SPRITE_8X16, 582, 13),
    SPRITE(1, -8, SPRITE_8X16, 518, 13),
    LAST_SPRITE(-14, -8, SPRITE_16X16, 706, 13)
};
static const GXOamAttr secondSprites[] = {
    SPRITE(7, -8, SPRITE_8X16, 588, 13),
    SPRITE(1, -8, SPRITE_8X16, 587, 13),
    LAST_SPRITE(-16, -8, SPRITE_16X16, 708, 13)
};
static const GXOamAttr thirdSprites[] = {
    SPRITE(7, -8, SPRITE_8X16, 588, 13),
    SPRITE(1, -8, SPRITE_8X16, 656, 13),
    LAST_SPRITE(-16, -8, SPRITE_16X16, 710, 13)
};
static const GXOamAttr fourthSprites[] = {
    SPRITE(7, -8, SPRITE_8X16, 657, 13),
    SPRITE(1, -8, SPRITE_8X16, 582, 13),
    LAST_SPRITE(-16, -8, SPRITE_16X16, 712, 13)
};

}

const GXOamAttr* const VersusGame::placePictures[4] = {
    firstSprites, secondSprites, thirdSprites, fourthSprites
};

namespace VersusPictures {

static const GXOamAttr leftBracketSprites[] = { LAST_SPRITE(-8, -8, SPRITE_8X16, 596, 8) };
static const GXOamAttr yellowLeftBracketSprites[] = { LAST_SPRITE(-8, -8, SPRITE_8X16, 597, 8) };
static const GXOamAttr rightBracketSprites[] = { LAST_SPRITE(0, -8, SPRITE_8X16 | SPRITE_FLIP_H, 596, 13) };
static const GXOamAttr yellowRightBracketSprites[] = { LAST_SPRITE(0, -8, SPRITE_8X16 | SPRITE_FLIP_H, 597, 8) };

}

const GXOamAttr* const VersusGame::bracketPictures[4] = {
    leftBracketSprites, yellowLeftBracketSprites, rightBracketSprites, yellowRightBracketSprites
};

// ---------------------------------------------------------------- the buttons for bets

namespace VersusPictures {

static GXOamAttr betSprites[] = {
    SPRITE(-32, -8, SPRITE_32X16, 280, 1),
    SPRITE(0, -8, SPRITE_32X16, 284, 1),
    SPRITE(-31, -7, SPRITE_32X16, 280, 2),
    LAST_SPRITE(1, -7, SPRITE_32X16, 284, 2)
};
static GXOamAttr darkBetSprites[] = {
    SPRITE(-32, -8, SPRITE_32X16, 280, 0),
    SPRITE(0, -8, SPRITE_32X16, 284, 0),
    SPRITE(-31, -7, SPRITE_32X16, 280, 2),
    LAST_SPRITE(1, -7, SPRITE_32X16, 284, 2)
};
static GXOamAttr betButtonSprites[] = {
    SPRITE(-24, -24, SPRITE_32X32, 346, 0),
    SPRITE(8, -24, SPRITE_16X32, 350, 0),
    SPRITE(-24, 8, SPRITE_32X16, 474, 0),
    LAST_SPRITE(8, 8, SPRITE_16X16, 478, 0)
};
static GXOamAttr foldButtonSprites[] = {
    SPRITE(-48, -8, SPRITE_32X16, 268, 0),
    SPRITE(-16, -8, SPRITE_32X16, 272, 0),
    SPRITE(16, -8, SPRITE_32X16, 276, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};
static GXOamAttr japaneseHoldButtonSprites[] = {
    SPRITE(-48, -8, SPRITE_32X16, 206, 0),
    SPRITE(-16, -8, SPRITE_32X16, 210, 0),
    SPRITE(16, -8, SPRITE_32X16, 214, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};

}

GXOamAttr* raiseButtonPictures[3] = { betSprites, darkBetSprites, betButtonSprites };
GXOamAttr* foldButtonPicture = foldButtonSprites;
GXOamAttr* japaneseHoldButtonPicture = japaneseHoldButtonSprites;

// ---------------------------------------------------------------- playing cards

// A suit twice, the lower one upside down, or the front of a card, its last two sprites.
#define CLUB SPRITE(-1, -4, SPRITE_16X16 | SPRITE_FLIP_V, 13, 0), SPRITE(-16, -12, SPRITE_16X16, 13, 0)
#define SPADE SPRITE(0, -4, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 15, 0), SPRITE(-16, -12, SPRITE_16X16, 15, 0)
#define HEART SPRITE(0, -4, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 77, 0), SPRITE(-16, -12, SPRITE_16X16, 77, 0)
#define DIAMOND \
    SPRITE(0, -5, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 79, 0), SPRITE(-16, -11, SPRITE_16X16, 79, 0)
#define FRONT SPRITE(-16, -24, SPRITE_32X32, 7, 0), LAST_SPRITE(-16, 8, SPRITE_32X16, 135, 0)

// The number in the lower right corner and the one in the upper left corner. Some have palette 7: the same black.
#define LOWER_ACE(palette) SPRITE(4, 10, SPRITE_8X16 | SPRITE_FLIP_V, 83, palette)
#define LOWER(tile, palette) SPRITE(4, 10, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, tile, palette)
#define UPPER(tile, palette) SPRITE(-12, -26, SPRITE_8X16, tile, palette)
#define LOWER_TEN(palette) SPRITE(-3, 10, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 92, palette)
#define UPPER_TEN(palette) SPRITE(-13, -26, SPRITE_16X16, 92, palette)

// The same for a card that turns: half as wide.
#define TURNING_CLUB SPRITE(-1, -4, SPRITE_8X16 | SPRITE_FLIP_V, 17, 0), SPRITE(-8, -12, SPRITE_8X16, 17, 0)
#define TURNING_SPADE SPRITE(-1, -4, SPRITE_8X16 | SPRITE_FLIP_V, 18, 0), SPRITE(-8, -12, SPRITE_8X16, 18, 0)
#define TURNING_HEART \
    SPRITE(0, -4, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 81, 0), SPRITE(-8, -12, SPRITE_8X16, 81, 0)
#define TURNING_DIAMOND \
    SPRITE(0, -4, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 82, 0), SPRITE(-8, -12, SPRITE_8X16, 82, 0)
#define TURNING_FRONT SPRITE(-8, -24, SPRITE_16X32, 11, 0), LAST_SPRITE(-8, 8, SPRITE_16X16, 139, 0)
#define TURNING_LOWER_ACE(palette) SPRITE(0, 10, SPRITE_8X16 | SPRITE_FLIP_V, 19, palette)
#define TURNING_LOWER(tile, palette) SPRITE(0, 10, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, tile, palette)
#define TURNING_UPPER(tile, palette) SPRITE(-8, -26, SPRITE_8X16, tile, palette)
#define TURNING_LOWER_TEN(palette) SPRITE(-2, 10, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 28, palette)
#define TURNING_UPPER_TEN(palette) SPRITE(-6, -26, SPRITE_8X16, 28, palette)

namespace VersusPictures {

static const GXOamAttr cardBackSprites[] = {
    SPRITE(-16, -24, SPRITE_32X32, 0, 0),
    LAST_SPRITE(-16, 8, SPRITE_32X16, 128, 0)
};
static const GXOamAttr turningBackSprites[] = {
    SPRITE(-8, -24, SPRITE_16X32, 4, 0),
    LAST_SPRITE(-8, 8, SPRITE_16X16, 132, 0)
};
static const GXOamAttr cardEdgeSprites[] = {
    SPRITE(-4, -24, SPRITE_8X32, 6, 0),
    LAST_SPRITE(-4, 8, SPRITE_8X16, 134, 0)
};

static const GXOamAttr clubs1[] = { LOWER_ACE(0), UPPER(83, 0), CLUB, FRONT };
static const GXOamAttr turningClubs1[] = {
    SPRITE(-1, -4, SPRITE_8X16 | SPRITE_FLIP_V, 17, 0), TURNING_LOWER_ACE(0), SPRITE(-8, -12, SPRITE_8X16, 17, 0),
    TURNING_UPPER(19, 0), TURNING_FRONT
};
static const GXOamAttr clubs2[] = { LOWER(84, 0), UPPER(84, 0), CLUB, FRONT };
static const GXOamAttr turningClubs2[] = { TURNING_LOWER(20, 0), TURNING_UPPER(20, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs3[] = { LOWER(85, 0), UPPER(85, 0), CLUB, FRONT };
static const GXOamAttr turningClubs3[] = { TURNING_LOWER(21, 0), TURNING_UPPER(21, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs4[] = { LOWER(86, 0), UPPER(86, 0), CLUB, FRONT };
static const GXOamAttr turningClubs4[] = { TURNING_LOWER(22, 0), TURNING_UPPER(22, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs5[] = { LOWER(87, 0), UPPER(87, 0), CLUB, FRONT };
static const GXOamAttr turningClubs5[] = { TURNING_LOWER(23, 0), TURNING_UPPER(23, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs6[] = { LOWER(88, 0), UPPER(88, 0), CLUB, FRONT };
static const GXOamAttr turningClubs6[] = { TURNING_LOWER(24, 0), TURNING_UPPER(24, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs7[] = { LOWER(89, 7), UPPER(89, 0), CLUB, FRONT };
static const GXOamAttr turningClubs7[] = { TURNING_LOWER(25, 0), TURNING_UPPER(25, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs8[] = { LOWER(90, 0), UPPER(90, 0), CLUB, FRONT };
static const GXOamAttr turningClubs8[] = { TURNING_LOWER(26, 0), TURNING_UPPER(26, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs9[] = { LOWER(91, 7), UPPER(91, 0), CLUB, FRONT };
static const GXOamAttr turningClubs9[] = { TURNING_LOWER(27, 0), TURNING_UPPER(27, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs10[] = { LOWER_TEN(0), UPPER_TEN(0), CLUB, FRONT };
static const GXOamAttr turningClubs10[] = { TURNING_LOWER_TEN(0), TURNING_UPPER_TEN(0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs11[] = { LOWER(94, 0), UPPER(94, 0), CLUB, FRONT };
static const GXOamAttr turningClubs11[] = { TURNING_LOWER(29, 0), TURNING_UPPER(29, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs12[] = { LOWER(95, 0), UPPER(95, 0), CLUB, FRONT };
static const GXOamAttr turningClubs12[] = { TURNING_LOWER(30, 0), TURNING_UPPER(30, 0), TURNING_CLUB, TURNING_FRONT };
static const GXOamAttr clubs13[] = { LOWER(159, 0), UPPER(159, 0), CLUB, FRONT };
static const GXOamAttr turningClubs13[] = { TURNING_LOWER(31, 0), TURNING_UPPER(31, 0), TURNING_CLUB, TURNING_FRONT };

static const GXOamAttr spades1[] = { SPADE, LOWER_ACE(7), UPPER(83, 0), FRONT };
static const GXOamAttr turningSpades1[] = { TURNING_SPADE, TURNING_LOWER_ACE(0), TURNING_UPPER(19, 0), TURNING_FRONT };
static const GXOamAttr spades2[] = { SPADE, LOWER(84, 7), UPPER(84, 0), FRONT };
static const GXOamAttr turningSpades2[] = { TURNING_SPADE, TURNING_LOWER(20, 0), TURNING_UPPER(20, 0), TURNING_FRONT };
static const GXOamAttr spades3[] = { SPADE, LOWER(85, 0), UPPER(85, 0), FRONT };
static const GXOamAttr turningSpades3[] = { TURNING_SPADE, TURNING_LOWER(21, 0), TURNING_UPPER(21, 0), TURNING_FRONT };
static const GXOamAttr spades4[] = { SPADE, LOWER(86, 0), UPPER(86, 0), FRONT };
static const GXOamAttr turningSpades4[] = { TURNING_SPADE, TURNING_LOWER(22, 0), TURNING_UPPER(22, 0), TURNING_FRONT };
static const GXOamAttr spades5[] = { SPADE, LOWER(87, 0), UPPER(87, 0), FRONT };
static const GXOamAttr turningSpades5[] = { TURNING_SPADE, TURNING_LOWER(23, 0), TURNING_UPPER(23, 0), TURNING_FRONT };
static const GXOamAttr spades6[] = { SPADE, LOWER(88, 0), UPPER(88, 7), FRONT };
static const GXOamAttr turningSpades6[] = { TURNING_SPADE, TURNING_LOWER(24, 0), TURNING_UPPER(24, 0), TURNING_FRONT };
static const GXOamAttr spades7[] = { SPADE, LOWER(89, 0), UPPER(89, 0), FRONT };
static const GXOamAttr turningSpades7[] = { TURNING_SPADE, TURNING_LOWER(25, 0), TURNING_UPPER(25, 0), TURNING_FRONT };
static const GXOamAttr spades8[] = { SPADE, LOWER(90, 0), UPPER(90, 0), FRONT };
static const GXOamAttr turningSpades8[] = { TURNING_SPADE, TURNING_LOWER(26, 0), TURNING_UPPER(26, 0), TURNING_FRONT };
static const GXOamAttr spades9[] = { SPADE, LOWER(91, 0), UPPER(91, 0), FRONT };
static const GXOamAttr turningSpades9[] = { TURNING_SPADE, TURNING_LOWER(27, 0), TURNING_UPPER(27, 0), TURNING_FRONT };
static const GXOamAttr spades10[] = { SPADE, LOWER_TEN(0), UPPER_TEN(0), FRONT };
static const GXOamAttr turningSpades10[] = { TURNING_SPADE, TURNING_LOWER_TEN(0), TURNING_UPPER_TEN(0), TURNING_FRONT };
static const GXOamAttr spades11[] = { SPADE, LOWER(94, 0), UPPER(94, 0), FRONT };
static const GXOamAttr turningSpades11[] = { TURNING_SPADE, TURNING_LOWER(29, 0), TURNING_UPPER(29, 0), TURNING_FRONT };
static const GXOamAttr spades12[] = { SPADE, LOWER(95, 0), UPPER(95, 0), FRONT };
static const GXOamAttr turningSpades12[] = { TURNING_SPADE, TURNING_LOWER(30, 0), TURNING_UPPER(30, 0), TURNING_FRONT };
static const GXOamAttr spades13[] = { SPADE, LOWER(159, 0), UPPER(159, 0), FRONT };
static const GXOamAttr turningSpades13[] = { TURNING_SPADE, TURNING_LOWER(31, 0), TURNING_UPPER(31, 0), TURNING_FRONT };

static const GXOamAttr hearts1[] = { HEART, LOWER_ACE(2), UPPER(83, 2), FRONT };
static const GXOamAttr turningHearts1[] = { TURNING_HEART, TURNING_LOWER_ACE(2), TURNING_UPPER(19, 2), TURNING_FRONT };
static const GXOamAttr hearts2[] = { HEART, LOWER(84, 2), UPPER(84, 2), FRONT };
static const GXOamAttr turningHearts2[] = { TURNING_HEART, TURNING_LOWER(20, 2), TURNING_UPPER(20, 2), TURNING_FRONT };
static const GXOamAttr hearts3[] = { HEART, LOWER(85, 2), UPPER(85, 2), FRONT };
static const GXOamAttr turningHearts3[] = { TURNING_HEART, TURNING_LOWER(21, 2), TURNING_UPPER(21, 2), TURNING_FRONT };
static const GXOamAttr hearts4[] = { HEART, LOWER(86, 2), UPPER(86, 2), FRONT };
static const GXOamAttr turningHearts4[] = { TURNING_HEART, TURNING_LOWER(22, 2), TURNING_UPPER(22, 2), TURNING_FRONT };
static const GXOamAttr hearts5[] = { HEART, LOWER(87, 2), UPPER(87, 2), FRONT };
static const GXOamAttr turningHearts5[] = { TURNING_HEART, TURNING_LOWER(23, 2), TURNING_UPPER(23, 2), TURNING_FRONT };
static const GXOamAttr hearts6[] = { HEART, LOWER(88, 2), UPPER(88, 2), FRONT };
static const GXOamAttr turningHearts6[] = { TURNING_HEART, TURNING_LOWER(24, 2), TURNING_UPPER(24, 2), TURNING_FRONT };
static const GXOamAttr hearts7[] = { HEART, LOWER(89, 2), UPPER(89, 2), FRONT };
static const GXOamAttr turningHearts7[] = { TURNING_HEART, TURNING_LOWER(25, 2), TURNING_UPPER(25, 2), TURNING_FRONT };
static const GXOamAttr hearts8[] = { HEART, LOWER(90, 2), UPPER(90, 2), FRONT };
static const GXOamAttr turningHearts8[] = { TURNING_HEART, TURNING_LOWER(26, 2), TURNING_UPPER(26, 2), TURNING_FRONT };
static const GXOamAttr hearts9[] = { HEART, LOWER(91, 2), UPPER(91, 2), FRONT };
static const GXOamAttr turningHearts9[] = { TURNING_HEART, TURNING_LOWER(27, 2), TURNING_UPPER(27, 2), TURNING_FRONT };
static const GXOamAttr hearts10[] = { HEART, LOWER_TEN(2), UPPER_TEN(2), FRONT };
static const GXOamAttr turningHearts10[] = { TURNING_HEART, TURNING_LOWER_TEN(2), TURNING_UPPER_TEN(2), TURNING_FRONT };
static const GXOamAttr hearts11[] = { HEART, LOWER(94, 2), UPPER(94, 2), FRONT };
static const GXOamAttr turningHearts11[] = { TURNING_HEART, TURNING_LOWER(29, 2), TURNING_UPPER(29, 2), TURNING_FRONT };
static const GXOamAttr hearts12[] = { HEART, LOWER(95, 2), UPPER(95, 2), FRONT };
static const GXOamAttr turningHearts12[] = { TURNING_HEART, TURNING_LOWER(30, 2), TURNING_UPPER(30, 2), TURNING_FRONT };
static const GXOamAttr hearts13[] = { HEART, LOWER(159, 2), UPPER(159, 2), FRONT };
static const GXOamAttr turningHearts13[] = { TURNING_HEART, TURNING_LOWER(31, 2), TURNING_UPPER(31, 2), TURNING_FRONT };

static const GXOamAttr diamonds1[] = { DIAMOND, LOWER_ACE(2), UPPER(83, 2), FRONT };
static const GXOamAttr turningDiamonds1[] = {
    TURNING_DIAMOND, TURNING_LOWER_ACE(2), TURNING_UPPER(19, 2), TURNING_FRONT
};
static const GXOamAttr diamonds2[] = { DIAMOND, LOWER(84, 2), UPPER(84, 2), FRONT };
static const GXOamAttr turningDiamonds2[] = {
    TURNING_DIAMOND, TURNING_LOWER(20, 2), TURNING_UPPER(20, 2), TURNING_FRONT
};
static const GXOamAttr diamonds3[] = { DIAMOND, LOWER(85, 2), UPPER(85, 2), FRONT };
static const GXOamAttr turningDiamonds3[] = {
    TURNING_DIAMOND, TURNING_LOWER(21, 2), TURNING_UPPER(21, 2), TURNING_FRONT
};
static const GXOamAttr diamonds4[] = { DIAMOND, LOWER(86, 2), UPPER(86, 2), FRONT };
static const GXOamAttr turningDiamonds4[] = {
    TURNING_DIAMOND, TURNING_LOWER(22, 2), TURNING_UPPER(22, 2), TURNING_FRONT
};
static const GXOamAttr diamonds5[] = { DIAMOND, LOWER(87, 2), UPPER(87, 2), FRONT };
static const GXOamAttr turningDiamonds5[] = {
    TURNING_DIAMOND, TURNING_LOWER(23, 2), TURNING_UPPER(23, 2), TURNING_FRONT
};
static const GXOamAttr diamonds6[] = { DIAMOND, LOWER(88, 2), UPPER(88, 2), FRONT };
static const GXOamAttr turningDiamonds6[] = {
    TURNING_DIAMOND, TURNING_LOWER(24, 2), TURNING_UPPER(24, 2), TURNING_FRONT
};
static const GXOamAttr diamonds7[] = { DIAMOND, LOWER(89, 2), UPPER(89, 2), FRONT };
static const GXOamAttr turningDiamonds7[] = {
    TURNING_DIAMOND, TURNING_LOWER(25, 2), TURNING_UPPER(25, 2), TURNING_FRONT
};
static const GXOamAttr diamonds8[] = { DIAMOND, LOWER(90, 2), UPPER(90, 2), FRONT };
static const GXOamAttr turningDiamonds8[] = {
    TURNING_DIAMOND, TURNING_LOWER(26, 2), TURNING_UPPER(26, 2), TURNING_FRONT
};
static const GXOamAttr diamonds9[] = { DIAMOND, LOWER(91, 2), UPPER(91, 2), FRONT };
static const GXOamAttr turningDiamonds9[] = {
    TURNING_DIAMOND, TURNING_LOWER(27, 2), TURNING_UPPER(27, 2), TURNING_FRONT
};
static const GXOamAttr diamonds10[] = { DIAMOND, LOWER_TEN(2), UPPER_TEN(2), FRONT };
static const GXOamAttr turningDiamonds10[] = {
    TURNING_DIAMOND, TURNING_LOWER_TEN(2), TURNING_UPPER_TEN(2), TURNING_FRONT
};
static const GXOamAttr diamonds11[] = { DIAMOND, LOWER(94, 2), UPPER(94, 2), FRONT };
static const GXOamAttr turningDiamonds11[] = {
    TURNING_DIAMOND, TURNING_LOWER(29, 2), TURNING_UPPER(29, 2), TURNING_FRONT
};
static const GXOamAttr diamonds12[] = { DIAMOND, LOWER(95, 2), UPPER(95, 2), FRONT };
static const GXOamAttr turningDiamonds12[] = {
    TURNING_DIAMOND, TURNING_LOWER(30, 2), TURNING_UPPER(30, 2), TURNING_FRONT
};
static const GXOamAttr diamonds13[] = { DIAMOND, LOWER(159, 2), UPPER(159, 2), FRONT };
static const GXOamAttr turningDiamonds13[] = {
    TURNING_DIAMOND, TURNING_LOWER(31, 2), TURNING_UPPER(31, 2), TURNING_FRONT
};

}

const GXOamAttr* const PlayingCard::pictures[3 + CARD_SUIT_COUNT * CARD_NUMBER_COUNT * 2] = {
    cardBackSprites, turningBackSprites, cardEdgeSprites,
    clubs1, turningClubs1, clubs2, turningClubs2,
    clubs3, turningClubs3, clubs4, turningClubs4,
    clubs5, turningClubs5, clubs6, turningClubs6,
    clubs7, turningClubs7, clubs8, turningClubs8,
    clubs9, turningClubs9, clubs10, turningClubs10,
    clubs11, turningClubs11, clubs12, turningClubs12,
    clubs13, turningClubs13, spades1, turningSpades1,
    spades2, turningSpades2, spades3, turningSpades3,
    spades4, turningSpades4, spades5, turningSpades5,
    spades6, turningSpades6, spades7, turningSpades7,
    spades8, turningSpades8, spades9, turningSpades9,
    spades10, turningSpades10, spades11, turningSpades11,
    spades12, turningSpades12, spades13, turningSpades13,
    hearts1, turningHearts1, hearts2, turningHearts2,
    hearts3, turningHearts3, hearts4, turningHearts4,
    hearts5, turningHearts5, hearts6, turningHearts6,
    hearts7, turningHearts7, hearts8, turningHearts8,
    hearts9, turningHearts9, hearts10, turningHearts10,
    hearts11, turningHearts11, hearts12, turningHearts12,
    hearts13, turningHearts13, diamonds1, turningDiamonds1,
    diamonds2, turningDiamonds2, diamonds3, turningDiamonds3,
    diamonds4, turningDiamonds4, diamonds5, turningDiamonds5,
    diamonds6, turningDiamonds6, diamonds7, turningDiamonds7,
    diamonds8, turningDiamonds8, diamonds9, turningDiamonds9,
    diamonds10, turningDiamonds10, diamonds11, turningDiamonds11,
    diamonds12, turningDiamonds12, diamonds13, turningDiamonds13
};

}
