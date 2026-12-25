// ov128
#include "Graphics/SpriteList.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

static const GXOamAttr timeSprites[] = { LAST_SPRITE(-16, -4, SPRITE_32X8, 662, 8) };
static const GXOamAttr pointsSprites[] = { LAST_SPRITE(-16, -8, SPRITE_32X16, 731, 14) };
static const GXOamAttr coinSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 650, 14) };
static const GXOamAttr timesSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 523, 15) };
static const GXOamAttr heartSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 525, 10) };
static const GXOamAttr whiteTimesSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 725, 13) };
static const GXOamAttr grayStarSprites[] = { LAST_SPRITE(-16, -16, SPRITE_32X32, 515, 15) };
static const GXOamAttr bigStarSprites[] = { LAST_SPRITE(-16, -16, SPRITE_32X32, 515, 8) };
static const GXOamAttr minusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 14) };
static const GXOamAttr plusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 14) };
static const GXOamAttr blueMinusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 670, 12) };
static const GXOamAttr redPlusSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 668, 10) };
static const GXOamAttr starSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 666, 8) };
static const GXOamAttr yellowTimesSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 725, 8) };
static const GXOamAttr secondSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 756, 15) };
static const GXOamAttr minuteSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 724, 15) };
static const GXOamAttr redPointsSprites[] = { LAST_SPRITE(-16, -8, SPRITE_32X16, 731, 10) };
static const GXOamAttr touchSprites[] = {
    SPRITE(-5, 6, SPRITE_16X16, 589, 15),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 528, 15)
};
static const GXOamAttr recordSprites[] = {
    SPRITE(-29, -8, SPRITE_32X16, 727, 14),
    LAST_SPRITE(2, -8, SPRITE_32X16, 731, 14)
};
static const GXOamAttr touchPressedSprites[] = {
    SPRITE(-7, 3, SPRITE_16X16, 589, 15),
    SPRITE(-16, -16, SPRITE_32X16, 528, 15),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 519, 15)
};
static const GXOamAttr pauseHintSprites[] = {
    SPRITE(-24, -8, SPRITE_32X16, 536, 8),
    SPRITE(8, -8, SPRITE_32X16, 540, 8),
    LAST_SPRITE(-40, -8, SPRITE_16X16, 534, 10)
};
static const GXOamAttr plateSprites[] = {
    SPRITE(-32, -8, SPRITE_16X16, 596, 8),
    SPRITE(-16, -8, SPRITE_32X16, 598, 8),
    SPRITE(16, -8, SPRITE_32X16, 602, 8),
    LAST_SPRITE(48, -8, SPRITE_16X16, 606, 8)
};

const GXOamAttr* const OnePlayerGame::pictures[COMMON_PICTURE_COUNT] = {
    heartSprites, timesSprites, coinSprites, timeSprites,
    pointsSprites, redPointsSprites, minuteSprites, secondSprites,
    recordSprites, starSprites, redPlusSprites, blueMinusSprites,
    plusSprites, minusSprites, touchSprites, touchPressedSprites,
    pauseHintSprites, yellowTimesSprites, whiteTimesSprites, plateSprites,
    bigStarSprites, grayStarSprites
};

// ---------------------------------------------------------------- the pause: tiles from 0 on

static const GXOamAttr quitButton[] = {
    SPRITE(-32, -8, SPRITE_32X16, 64, 0),
    SPRITE(0, -8, SPRITE_32X16, 68, 0),
    SPRITE(56, 0, SPRITE_16X16, 62, 0),
    SPRITE(56, -16, SPRITE_16X16, 30, 0),
    SPRITE(24, 0, SPRITE_32X16, 59, 0),
    SPRITE(24, -16, SPRITE_32X16, 27, 0),
    SPRITE(-8, 0, SPRITE_32X16, 59, 0),
    SPRITE(-8, -16, SPRITE_32X16, 27, 0),
    SPRITE(-40, 0, SPRITE_32X16, 59, 0),
    SPRITE(-40, -16, SPRITE_32X16, 27, 0),
    SPRITE(-72, 0, SPRITE_32X16, 58, 0),
    SPRITE(-72, -16, SPRITE_32X16, 26, 0),
    SPRITE(27, 11, SPRITE_32X8, 176, 0),
    SPRITE(-5, 11, SPRITE_32X8, 176, 0),
    SPRITE(-37, 11, SPRITE_32X8, 176, 0),
    SPRITE(-69, 11, SPRITE_32X8, 176, 0),
    LAST_SPRITE(59, -13, SPRITE_16X32, 82, 0)
};

static const GXOamAttr quitPressedButton[] = {
    SPRITE(-30, -6, SPRITE_32X16, 64, 1),
    SPRITE(2, -6, SPRITE_32X16, 68, 1),
    SPRITE(58, 2, SPRITE_16X16, 62, 1),
    SPRITE(58, -14, SPRITE_16X16, 30, 1),
    SPRITE(26, 2, SPRITE_32X16, 59, 1),
    SPRITE(26, -14, SPRITE_32X16, 27, 1),
    SPRITE(-6, 2, SPRITE_32X16, 59, 1),
    SPRITE(-6, -14, SPRITE_32X16, 27, 1),
    SPRITE(-38, 2, SPRITE_32X16, 59, 1),
    SPRITE(-38, -14, SPRITE_32X16, 27, 1),
    SPRITE(-70, 2, SPRITE_32X16, 58, 1),
    SPRITE(-70, -14, SPRITE_32X16, 26, 1),
    SPRITE(27, 11, SPRITE_32X8, 176, 0),
    SPRITE(-5, 11, SPRITE_32X8, 176, 0),
    SPRITE(-37, 11, SPRITE_32X8, 176, 0),
    SPRITE(-69, 11, SPRITE_32X8, 176, 0),
    LAST_SPRITE(59, -13, SPRITE_16X32, 82, 0)
};

static const GXOamAttr continueButton[] = {
    SPRITE(-48, -8, SPRITE_32X16, 0, 0),
    SPRITE(-16, -8, SPRITE_32X16, 4, 0),
    SPRITE(16, -8, SPRITE_32X16, 8, 0),
    SPRITE(56, 0, SPRITE_16X16, 56, 0),
    SPRITE(56, -16, SPRITE_16X16, 24, 0),
    SPRITE(24, 0, SPRITE_32X16, 53, 0),
    SPRITE(24, -16, SPRITE_32X16, 21, 0),
    SPRITE(-8, 0, SPRITE_32X16, 53, 0),
    SPRITE(-8, -16, SPRITE_32X16, 21, 0),
    SPRITE(-40, 0, SPRITE_32X16, 53, 0),
    SPRITE(-40, -16, SPRITE_32X16, 21, 0),
    SPRITE(-72, 0, SPRITE_32X16, 52, 0),
    SPRITE(-72, -16, SPRITE_32X16, 20, 0),
    SPRITE(27, 11, SPRITE_32X8, 176, 0),
    SPRITE(-5, 11, SPRITE_32X8, 176, 0),
    SPRITE(-37, 11, SPRITE_32X8, 176, 0),
    SPRITE(-69, 11, SPRITE_32X8, 176, 0),
    LAST_SPRITE(59, -13, SPRITE_16X32, 82, 0)
};

static const GXOamAttr continuePressed[] = {
    SPRITE(-46, -6, SPRITE_32X16, 0, 1),
    SPRITE(-14, -6, SPRITE_32X16, 4, 1),
    SPRITE(18, -6, SPRITE_32X16, 8, 1),
    SPRITE(58, 2, SPRITE_16X16, 56, 1),
    SPRITE(58, -14, SPRITE_16X16, 24, 1),
    SPRITE(26, 2, SPRITE_32X16, 53, 1),
    SPRITE(26, -14, SPRITE_32X16, 21, 1),
    SPRITE(-6, 2, SPRITE_32X16, 53, 1),
    SPRITE(-6, -14, SPRITE_32X16, 21, 1),
    SPRITE(-38, 2, SPRITE_32X16, 53, 1),
    SPRITE(-38, -14, SPRITE_32X16, 21, 1),
    SPRITE(-70, 2, SPRITE_32X16, 52, 1),
    SPRITE(-70, -14, SPRITE_32X16, 20, 1),
    SPRITE(27, 11, SPRITE_32X8, 176, 0),
    SPRITE(-5, 11, SPRITE_32X8, 176, 0),
    SPRITE(-37, 11, SPRITE_32X8, 176, 0),
    SPRITE(-69, 11, SPRITE_32X8, 176, 0),
    LAST_SPRITE(59, -13, SPRITE_16X32, 82, 0)
};

// Drawn letter by letter, the last one first.
extern const GXOamAttr pauseTitlePicture[];
const GXOamAttr pauseTitlePicture[] = {
    SPRITE(34, -16, SPRITE_32X32, 17, 4),
    SPRITE(12, -16, SPRITE_32X32, 13, 3),
    SPRITE(-15, -16, SPRITE_32X32, 9, 2),
    SPRITE(-39, -16, SPRITE_32X32, 5, 1),
    LAST_SPRITE(-66, -16, SPRITE_32X32, 1, 5)
};

extern const GXOamAttr* const pauseButtonPictures[4];
const GXOamAttr* const pauseButtonPictures[4] = {
    continueButton, continuePressed,
    quitButton, quitPressedButton
};

// ---------------------------------------------------------------- digits

static const GXOamAttr yellowSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 8) };
static const GXOamAttr yellowSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 8) };
static const GXOamAttr yellowSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 8) };
static const GXOamAttr yellowSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 8) };
static const GXOamAttr yellowSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 8) };
static const GXOamAttr yellowSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 8) };
static const GXOamAttr yellowSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 8) };
static const GXOamAttr yellowSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 8) };
static const GXOamAttr yellowSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 8) };
static const GXOamAttr yellowSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 8) };
static const GXOamAttr blue9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 12) };
static const GXOamAttr blue8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 12) };
static const GXOamAttr blue7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 12) };
static const GXOamAttr blue6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 12) };
static const GXOamAttr blue5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 12) };
static const GXOamAttr blue4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 12) };
static const GXOamAttr blue3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 12) };
static const GXOamAttr blue2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 12) };
static const GXOamAttr blue1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 12) };
static const GXOamAttr blue0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 12) };
static const GXOamAttr redSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 10) };
static const GXOamAttr redSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 10) };
static const GXOamAttr redSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 10) };
static const GXOamAttr redSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 10) };
static const GXOamAttr redSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 10) };
static const GXOamAttr redSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 10) };
static const GXOamAttr redSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 10) };
static const GXOamAttr redSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 10) };
static const GXOamAttr redSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 10) };
static const GXOamAttr redSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 10) };
static const GXOamAttr red9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 10) };
static const GXOamAttr red8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 10) };
static const GXOamAttr red7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 10) };
static const GXOamAttr red6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 10) };
static const GXOamAttr red5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 10) };
static const GXOamAttr red4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 10) };
static const GXOamAttr red3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 10) };
static const GXOamAttr red2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 10) };
static const GXOamAttr red1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 10) };
static const GXOamAttr red0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 10) };
static const GXOamAttr whiteSmall9[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 649, 13) };
static const GXOamAttr whiteSmall8[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 648, 13) };
static const GXOamAttr whiteSmall7[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 647, 13) };
static const GXOamAttr whiteSmall6[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 646, 13) };
static const GXOamAttr whiteSmall5[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 645, 13) };
static const GXOamAttr whiteSmall4[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 644, 13) };
static const GXOamAttr whiteSmall3[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 643, 13) };
static const GXOamAttr whiteSmall2[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 642, 13) };
static const GXOamAttr whiteSmall1[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 641, 13) };
static const GXOamAttr whiteSmall0[] = { LAST_SPRITE(-4, -8, SPRITE_8X16, 640, 13) };
static const GXOamAttr yellow9[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 722, 8) };
static const GXOamAttr yellow8[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 720, 8) };
static const GXOamAttr yellow7[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 718, 8) };
static const GXOamAttr yellow6[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 716, 8) };
static const GXOamAttr yellow5[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 714, 8) };
static const GXOamAttr yellow4[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 712, 8) };
static const GXOamAttr yellow3[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 710, 8) };
static const GXOamAttr yellow2[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 708, 8) };
static const GXOamAttr yellow1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 706, 8) };
static const GXOamAttr yellow0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 704, 8) };

const GXOamAttr* const OnePlayerGame::digitPictures[DIGIT_PICTURE_COUNT] = {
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
    yellowSmall5, yellowSmall6, yellowSmall7, yellowSmall8, yellowSmall9
};

}
