// ov127
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"

namespace Minigame {

static GXOamAttr quitButtonPicture[] = {
    SPRITE(-64, -8, SPRITE_32X16, 768, 8),
    SPRITE(-32, -8, SPRITE_32X16, 772, 8),
    SPRITE(0, -8, SPRITE_32X16, 776, 8),
    SPRITE(32, -8, SPRITE_32X16, 780, 8),
    SPRITE(56, 0, SPRITE_16X16, 606, 12),
    SPRITE(24, 0, SPRITE_32X16, 603, 12),
    SPRITE(-8, 0, SPRITE_32X16, 603, 12),
    SPRITE(-40, 0, SPRITE_32X16, 603, 12),
    SPRITE(-72, 0, SPRITE_32X16, 602, 12),
    SPRITE(56, -16, SPRITE_16X16, 600, 12),
    SPRITE(24, -16, SPRITE_32X16, 597, 12),
    SPRITE(-8, -16, SPRITE_32X16, 597, 12),
    SPRITE(-40, -16, SPRITE_32X16, 597, 12),
    SPRITE(-72, -16, SPRITE_32X16, 596, 12),
    SPRITE(59, -13, SPRITE_16X32, 590, 8),
    SPRITE(27, 11, SPRITE_32X8, 684, 8),
    SPRITE(-5, 11, SPRITE_32X8, 684, 8),
    SPRITE(-37, 11, SPRITE_32X8, 684, 8),
    LAST_SPRITE(-69, 11, SPRITE_32X8, 684, 8)
};

static GXOamAttr pressedPlayAgainButtonPicture[] = {
    SPRITE(-62, -6, SPRITE_32X16, 832, 9),
    SPRITE(-30, -6, SPRITE_32X16, 836, 9),
    SPRITE(2, -6, SPRITE_32X16, 840, 9),
    SPRITE(34, -6, SPRITE_32X16, 844, 9),
    SPRITE(58, 2, SPRITE_16X16, 606, 9),
    SPRITE(26, 2, SPRITE_32X16, 603, 9),
    SPRITE(-6, 2, SPRITE_32X16, 603, 9),
    SPRITE(-38, 2, SPRITE_32X16, 603, 9),
    SPRITE(-70, 2, SPRITE_32X16, 602, 9),
    SPRITE(58, -14, SPRITE_16X16, 600, 9),
    SPRITE(26, -14, SPRITE_32X16, 597, 9),
    SPRITE(-6, -14, SPRITE_32X16, 597, 9),
    SPRITE(-38, -14, SPRITE_32X16, 597, 9),
    SPRITE(-70, -14, SPRITE_32X16, 596, 9),
    SPRITE(59, -13, SPRITE_16X32, 590, 8),
    SPRITE(27, 11, SPRITE_32X8, 684, 8),
    SPRITE(-5, 11, SPRITE_32X8, 684, 8),
    SPRITE(-37, 11, SPRITE_32X8, 684, 8),
    LAST_SPRITE(-69, 11, SPRITE_32X8, 684, 8)
};

static GXOamAttr pressedQuitButtonPicture[] = {
    SPRITE(-62, -6, SPRITE_32X16, 768, 9),
    SPRITE(-30, -6, SPRITE_32X16, 772, 9),
    SPRITE(2, -6, SPRITE_32X16, 776, 9),
    SPRITE(34, -6, SPRITE_32X16, 780, 9),
    SPRITE(58, 2, SPRITE_16X16, 606, 9),
    SPRITE(26, 2, SPRITE_32X16, 603, 9),
    SPRITE(-6, 2, SPRITE_32X16, 603, 9),
    SPRITE(-38, 2, SPRITE_32X16, 603, 9),
    SPRITE(-70, 2, SPRITE_32X16, 602, 9),
    SPRITE(58, -14, SPRITE_16X16, 600, 9),
    SPRITE(26, -14, SPRITE_32X16, 597, 9),
    SPRITE(-6, -14, SPRITE_32X16, 597, 9),
    SPRITE(-38, -14, SPRITE_32X16, 597, 9),
    SPRITE(-70, -14, SPRITE_32X16, 596, 9),
    SPRITE(59, -13, SPRITE_16X32, 590, 8),
    SPRITE(27, 11, SPRITE_32X8, 684, 8),
    SPRITE(-5, 11, SPRITE_32X8, 684, 8),
    SPRITE(-37, 11, SPRITE_32X8, 684, 8),
    LAST_SPRITE(-69, 11, SPRITE_32X8, 684, 8)
};

static GXOamAttr playAgainButtonPicture[] = {
    SPRITE(-64, -8, SPRITE_32X16, 832, 8),
    SPRITE(-32, -8, SPRITE_32X16, 836, 8),
    SPRITE(0, -8, SPRITE_32X16, 840, 8),
    SPRITE(32, -8, SPRITE_32X16, 844, 8),
    SPRITE(56, 0, SPRITE_16X16, 606, 8),
    SPRITE(24, 0, SPRITE_32X16, 603, 8),
    SPRITE(-8, 0, SPRITE_32X16, 603, 8),
    SPRITE(-40, 0, SPRITE_32X16, 603, 8),
    SPRITE(-72, 0, SPRITE_32X16, 602, 8),
    SPRITE(56, -16, SPRITE_16X16, 600, 8),
    SPRITE(24, -16, SPRITE_32X16, 597, 8),
    SPRITE(-8, -16, SPRITE_32X16, 597, 8),
    SPRITE(-40, -16, SPRITE_32X16, 597, 8),
    SPRITE(-72, -16, SPRITE_32X16, 596, 8),
    SPRITE(59, -13, SPRITE_16X32, 590, 8),
    SPRITE(27, 11, SPRITE_32X8, 684, 8),
    SPRITE(-5, 11, SPRITE_32X8, 684, 8),
    SPRITE(-37, 11, SPRITE_32X8, 684, 8),
    LAST_SPRITE(-69, 11, SPRITE_32X8, 684, 8)
};

static GXOamAttr passPicture[] = {
    SPRITE(-32, -8, SPRITE_32X16, 0, 12),
    LAST_SPRITE(0, -8, SPRITE_32X16, 4, 12)
};

static GXOamAttr commaPicture[] = {
    SPRITE(0, -8, SPRITE_8X16, 93, 9),
    LAST_SPRITE(-8, -8, SPRITE_8X16, 29, 9)
};

static GXOamAttr andPicture[] = {
    SPRITE(-12, -16, SPRITE_16X32, 26, 9),
    LAST_SPRITE(4, -16, SPRITE_8X32, 28, 9)
};

static GXOamAttr outPicture[] = {
    SPRITE(-32, -8, SPRITE_32X16, 0, 10),
    LAST_SPRITE(0, -8, SPRITE_32X16, 4, 10)
};

static GXOamAttr round4Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 6, 12)
};

static GXOamAttr round6Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 10, 12)
};

static GXOamAttr round5Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 8, 12)
};

static GXOamAttr round7Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 12, 12)
};

static GXOamAttr winner1Picture[] = {
    SPRITE(4, -16, SPRITE_16X32, 0, 10),
    SPRITE(-22, -16, SPRITE_16X32, 11, 10),
    LAST_SPRITE(-6, -16, SPRITE_8X32, 13, 10)
};

static GXOamAttr winsPicture[] = {
    SPRITE(40, -16, SPRITE_16X32, 30, 10),
    SPRITE(-56, -16, SPRITE_64X32, 14, 10),
    LAST_SPRITE(8, -16, SPRITE_32X32, 22, 10)
};

static GXOamAttr winPicture[] = {
    SPRITE(28, -16, SPRITE_16X32, 30, 10),
    SPRITE(-44, -16, SPRITE_64X32, 14, 10),
    LAST_SPRITE(20, -16, SPRITE_8X32, 22, 10)
};

static GXOamAttr remainingBlocksPicture[] = {
    SPRITE(-80, -8, SPRITE_64X32, 0, 10),
    SPRITE(-16, -8, SPRITE_64X32, 8, 10),
    LAST_SPRITE(48, -8, SPRITE_32X32, 16, 10)
};

static GXOamAttr round1Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 0, 12)
};

static GXOamAttr round2Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 2, 12)
};

static GXOamAttr round3Picture[] = {
    SPRITE(-40, -8, SPRITE_32X16, 14, 12),
    SPRITE(-8, -8, SPRITE_32X16, 18, 12),
    LAST_SPRITE(24, -8, SPRITE_16X16, 4, 12)
};

static GXOamAttr reallyLovesMePicture[] = {
    SPRITE(-128, -16, SPRITE_64X32, 0, 10),
    SPRITE(-64, -16, SPRITE_64X32, 8, 10),
    SPRITE(0, -16, SPRITE_64X32, 16, 10),
    LAST_SPRITE(64, -16, SPRITE_64X32, 24, 10)
};

static GXOamAttr otherTurn4Picture[] = {
    SPRITE(-4, -8, SPRITE_32X16, 17, 12),
    SPRITE(28, -8, SPRITE_32X16, 21, 12),
    SPRITE(60, -8, SPRITE_8X16, 25, 12),
    LAST_SPRITE(-68, -8, SPRITE_32X16, 0, 12)
};

static GXOamAttr noPlayableCardsPicture[] = {
    SPRITE(-88, -16, SPRITE_64X32, 0, 8),
    SPRITE(-24, -16, SPRITE_64X32, 8, 8),
    SPRITE(40, -16, SPRITE_32X32, 16, 8),
    LAST_SPRITE(72, -16, SPRITE_16X32, 20, 8)
};

static GXOamAttr junkPicture[] = {
    SPRITE(-26, -8, SPRITE_16X16, 0, 12),
    SPRITE(-11, -8, SPRITE_16X16, 2, 12),
    SPRITE(0, -8, SPRITE_16X16, 4, 12),
    LAST_SPRITE(10, -8, SPRITE_16X16, 6, 12)
};

static GXOamAttr blowPicture[] = {
    SPRITE(10, -8, SPRITE_16X16, 5, 8),
    SPRITE(-2, -8, SPRITE_16X16, 3, 8),
    SPRITE(-9, -8, SPRITE_8X16, 2, 8),
    LAST_SPRITE(-23, -8, SPRITE_16X16, 0, 8)
};

static GXOamAttr winner2Picture[] = {
    SPRITE(0, -16, SPRITE_16X32, 2, 11),
    SPRITE(16, -16, SPRITE_8X32, 4, 11),
    SPRITE(-24, -16, SPRITE_16X32, 11, 11),
    LAST_SPRITE(-8, -16, SPRITE_8X32, 13, 11)
};

static GXOamAttr winner3Picture[] = {
    SPRITE(0, -16, SPRITE_16X32, 5, 8),
    SPRITE(16, -16, SPRITE_8X32, 7, 8),
    SPRITE(-24, -16, SPRITE_16X32, 11, 8),
    LAST_SPRITE(-8, -16, SPRITE_8X32, 13, 8)
};

static GXOamAttr winner4Picture[] = {
    SPRITE(0, -16, SPRITE_16X32, 8, 12),
    SPRITE(16, -16, SPRITE_8X32, 10, 12),
    SPRITE(-24, -16, SPRITE_16X32, 11, 12),
    LAST_SPRITE(-8, -16, SPRITE_8X32, 13, 12)
};

static GXOamAttr drawnGamePicture[] = {
    SPRITE(-53, -16, SPRITE_32X32, 0, 12),
    SPRITE(-26, -16, SPRITE_32X32, 4, 12),
    SPRITE(-4, -16, SPRITE_32X32, 8, 12),
    LAST_SPRITE(20, -16, SPRITE_32X32, 12, 12)
};

static GXOamAttr otherTurn1Picture[] = {
    SPRITE(-4, -8, SPRITE_32X16, 17, 10),
    SPRITE(28, -8, SPRITE_32X16, 21, 10),
    SPRITE(60, -8, SPRITE_8X16, 25, 10),
    LAST_SPRITE(-68, -8, SPRITE_32X16, 0, 10)
};

static GXOamAttr quitButton2Picture[] = {
    SPRITE(-29, -8, SPRITE_16X16, 0, 12),
    SPRITE(-14, -8, SPRITE_16X16, 2, 12),
    SPRITE(-2, -8, SPRITE_16X16, 4, 12),
    LAST_SPRITE(9, -8, SPRITE_16X16, 6, 12)
};

static GXOamAttr goalPicture[] = {
    SPRITE(-50, -16, SPRITE_32X32, 0, 8),
    SPRITE(-23, -16, SPRITE_32X32, 4, 9),
    SPRITE(3, -16, SPRITE_32X32, 8, 10),
    LAST_SPRITE(23, -16, SPRITE_32X32, 12, 11)
};

static GXOamAttr reallyLovesMeNotPicture[] = {
    SPRITE(-128, -16, SPRITE_64X32, 0, 9),
    SPRITE(-64, -16, SPRITE_64X32, 8, 9),
    SPRITE(0, -16, SPRITE_64X32, 16, 9),
    LAST_SPRITE(64, -16, SPRITE_64X32, 24, 9)
};

static GXOamAttr otherTurn2Picture[] = {
    SPRITE(-4, -8, SPRITE_32X16, 17, 11),
    SPRITE(28, -8, SPRITE_32X16, 21, 11),
    SPRITE(60, -8, SPRITE_8X16, 25, 11),
    LAST_SPRITE(-68, -8, SPRITE_32X16, 0, 11)
};

static GXOamAttr otherTurn3Picture[] = {
    SPRITE(-4, -8, SPRITE_32X16, 17, 8),
    SPRITE(28, -8, SPRITE_32X16, 21, 8),
    SPRITE(60, -8, SPRITE_8X16, 25, 8),
    LAST_SPRITE(-68, -8, SPRITE_32X16, 0, 8)
};

static GXOamAttr turn1Picture[] = {
    SPRITE(-68, -8, SPRITE_32X16, 0, 10),
    SPRITE(-36, -8, SPRITE_32X16, 4, 10),
    SPRITE(-4, -8, SPRITE_32X16, 8, 10),
    SPRITE(28, -8, SPRITE_32X16, 12, 10),
    LAST_SPRITE(60, -8, SPRITE_8X16, 16, 10)
};

static GXOamAttr startPicture[] = {
    SPRITE(-64, -16, SPRITE_32X32, 0, 10),
    SPRITE(-37, -16, SPRITE_32X32, 4, 10),
    SPRITE(-14, -16, SPRITE_32X32, 8, 10),
    SPRITE(9, -16, SPRITE_32X32, 12, 10),
    LAST_SPRITE(32, -16, SPRITE_32X32, 4, 10)
};

static GXOamAttr turn2Picture[] = {
    SPRITE(-68, -8, SPRITE_32X16, 0, 11),
    SPRITE(-36, -8, SPRITE_32X16, 4, 11),
    SPRITE(-4, -8, SPRITE_32X16, 8, 11),
    SPRITE(28, -8, SPRITE_32X16, 12, 11),
    LAST_SPRITE(60, -8, SPRITE_8X16, 16, 11)
};

static GXOamAttr onePairPicture[] = {
    SPRITE(-31, -8, SPRITE_16X16, 0, 12),
    SPRITE(-12, -8, SPRITE_16X16, 2, 12),
    SPRITE(2, -8, SPRITE_16X16, 4, 12),
    SPRITE(12, -8, SPRITE_16X16, 6, 12),
    LAST_SPRITE(17, -8, SPRITE_16X16, 8, 12)
};

static GXOamAttr turn3Picture[] = {
    SPRITE(-68, -8, SPRITE_32X16, 0, 8),
    SPRITE(-36, -8, SPRITE_32X16, 4, 8),
    SPRITE(-4, -8, SPRITE_32X16, 8, 8),
    SPRITE(28, -8, SPRITE_32X16, 12, 8),
    LAST_SPRITE(60, -8, SPRITE_8X16, 16, 8)
};

static GXOamAttr turn4Picture[] = {
    SPRITE(-68, -8, SPRITE_32X16, 0, 12),
    SPRITE(-36, -8, SPRITE_32X16, 4, 12),
    SPRITE(-4, -8, SPRITE_32X16, 8, 12),
    SPRITE(28, -8, SPRITE_32X16, 12, 12),
    LAST_SPRITE(60, -8, SPRITE_8X16, 16, 12)
};

static GXOamAttr whoWillStartPicture[] = {
    SPRITE(-72, -8, SPRITE_32X16, 0, 10),
    SPRITE(-40, -8, SPRITE_32X16, 4, 10),
    SPRITE(-8, -8, SPRITE_32X16, 8, 10),
    SPRITE(24, -8, SPRITE_32X16, 12, 10),
    LAST_SPRITE(56, -8, SPRITE_16X16, 16, 10)
};

static GXOamAttr clearPicture[] = {
    SPRITE(-59, -16, SPRITE_32X32, 0, 8),
    SPRITE(-37, -16, SPRITE_32X32, 4, 9),
    SPRITE(-19, -16, SPRITE_32X32, 8, 10),
    SPRITE(7, -16, SPRITE_32X32, 12, 11),
    LAST_SPRITE(31, -16, SPRITE_32X32, 16, 12)
};

static GXOamAttr levelPicture[] = {
    SPRITE(-32, -8, SPRITE_16X16, 0, 8),
    SPRITE(-17, -8, SPRITE_16X16, 2, 8),
    SPRITE(-6, -8, SPRITE_16X16, 4, 8),
    SPRITE(4, -8, SPRITE_16X16, 6, 8),
    LAST_SPRITE(16, -8, SPRITE_16X16, 8, 8)
};

static GXOamAttr twoPairsPicture[] = {
    SPRITE(-37, -8, SPRITE_16X16, 0, 12),
    SPRITE(-14, -8, SPRITE_16X16, 2, 12),
    SPRITE(0, -8, SPRITE_16X16, 4, 12),
    SPRITE(10, -8, SPRITE_16X16, 6, 12),
    SPRITE(15, -8, SPRITE_16X16, 8, 12),
    LAST_SPRITE(25, -8, SPRITE_16X16, 10, 12)
};

static GXOamAttr tooBadPicture[] = {
    SPRITE(-91, -16, SPRITE_32X32, 0, 9),
    SPRITE(-69, -16, SPRITE_32X32, 4, 9),
    SPRITE(-44, -16, SPRITE_32X32, 4, 9),
    SPRITE(8, -16, SPRITE_32X32, 8, 9),
    SPRITE(35, -16, SPRITE_32X32, 12, 9),
    LAST_SPRITE(59, -16, SPRITE_32X32, 16, 9)
};

static GXOamAttr finishPicture[] = {
    SPRITE(49, -16, SPRITE_32X32, 20, 10),
    SPRITE(28, -16, SPRITE_32X32, 16, 9),
    SPRITE(5, -16, SPRITE_32X32, 12, 8),
    SPRITE(-13, -16, SPRITE_32X32, 4, 12),
    SPRITE(-34, -16, SPRITE_32X32, 8, 11),
    SPRITE(-52, -16, SPRITE_32X32, 4, 8),
    LAST_SPRITE(-74, -16, SPRITE_32X32, 0, 10)
};

static GXOamAttr youWinPicture[] = {
    SPRITE(76, -16, SPRITE_16X32, 24, 10),
    SPRITE(-88, -16, SPRITE_32X32, 0, 10),
    SPRITE(-67, -16, SPRITE_32X32, 4, 10),
    SPRITE(-42, -16, SPRITE_32X32, 8, 10),
    SPRITE(3, -16, SPRITE_32X32, 12, 10),
    SPRITE(27, -16, SPRITE_32X32, 16, 10),
    LAST_SPRITE(45, -16, SPRITE_32X32, 20, 10)
};

static GXOamAttr youLosePicture[] = {
    SPRITE(-97, -16, SPRITE_32X32, 0, 9),
    SPRITE(-76, -16, SPRITE_32X32, 4, 9),
    SPRITE(-51, -16, SPRITE_32X32, 8, 9),
    SPRITE(-7, -16, SPRITE_32X32, 12, 9),
    SPRITE(19, -16, SPRITE_32X32, 4, 9),
    SPRITE(45, -16, SPRITE_32X32, 16, 9),
    LAST_SPRITE(67, -16, SPRITE_32X32, 20, 9)
};

static GXOamAttr lovesMePicture[] = {
    SPRITE(78, -16, SPRITE_16X32, 24, 10),
    SPRITE(-94, -16, SPRITE_32X32, 0, 10),
    SPRITE(-72, -16, SPRITE_32X32, 4, 10),
    SPRITE(-50, -16, SPRITE_32X32, 8, 10),
    SPRITE(-32, -16, SPRITE_32X32, 12, 10),
    SPRITE(-10, -16, SPRITE_32X32, 16, 10),
    SPRITE(27, -16, SPRITE_32X32, 20, 10),
    LAST_SPRITE(48, -16, SPRITE_32X32, 12, 10)
};

static GXOamAttr perfectPicture[] = {
    SPRITE(-98, -16, SPRITE_32X32, 0, 8),
    SPRITE(-73, -16, SPRITE_32X32, 4, 9),
    SPRITE(-48, -16, SPRITE_32X32, 8, 10),
    SPRITE(-24, -16, SPRITE_32X32, 12, 11),
    SPRITE(-3, -16, SPRITE_32X32, 16, 12),
    SPRITE(22, -16, SPRITE_32X32, 20, 8),
    SPRITE(45, -16, SPRITE_32X32, 24, 9),
    LAST_SPRITE(66, -16, SPRITE_32X32, 28, 10)
};

static GXOamAttr timesUpPicture[] = {
    SPRITE(-6, -16, SPRITE_16X32, 28, 9),
    SPRITE(-99, -16, SPRITE_32X32, 0, 9),
    SPRITE(-76, -16, SPRITE_32X32, 4, 9),
    SPRITE(-57, -16, SPRITE_32X32, 8, 9),
    SPRITE(-32, -16, SPRITE_32X32, 12, 9),
    SPRITE(1, -16, SPRITE_32X32, 16, 9),
    SPRITE(42, -16, SPRITE_32X32, 20, 9),
    LAST_SPRITE(69, -16, SPRITE_32X32, 24, 9)
};

static GXOamAttr threeOfAKindPicture[] = {
    SPRITE(12, -8, SPRITE_16X16, 8, 12),
    SPRITE(-56, -8, SPRITE_16X16, 0, 12),
    SPRITE(-34, -8, SPRITE_16X16, 2, 12),
    SPRITE(-22, -8, SPRITE_16X16, 4, 12),
    SPRITE(-4, -8, SPRITE_16X16, 6, 12),
    SPRITE(27, -8, SPRITE_16X16, 10, 12),
    SPRITE(32, -8, SPRITE_16X16, 12, 12),
    LAST_SPRITE(42, -8, SPRITE_16X16, 14, 12)
};

static GXOamAttr fourOfAKindPicture[] = {
    SPRITE(-56, -8, SPRITE_16X16, 0, 12),
    SPRITE(-32, -8, SPRITE_16X16, 2, 12),
    SPRITE(-20, -8, SPRITE_16X16, 4, 12),
    SPRITE(-2, -8, SPRITE_16X16, 6, 12),
    SPRITE(14, -8, SPRITE_16X16, 8, 12),
    SPRITE(29, -8, SPRITE_16X16, 10, 12),
    SPRITE(34, -8, SPRITE_16X16, 12, 12),
    LAST_SPRITE(44, -8, SPRITE_16X16, 14, 12)
};

static GXOamAttr fiveOfAKindPicture[] = {
    SPRITE(43, -8, SPRITE_16X16, 14, 12),
    SPRITE(33, -8, SPRITE_16X16, 12, 12),
    SPRITE(28, -8, SPRITE_8X16, 10, 12),
    SPRITE(13, -8, SPRITE_16X16, 8, 12),
    SPRITE(-3, -8, SPRITE_16X16, 6, 12),
    SPRITE(-21, -8, SPRITE_16X16, 4, 12),
    SPRITE(-33, -8, SPRITE_16X16, 2, 12),
    LAST_SPRITE(-54, -8, SPRITE_16X16, 0, 12)
};

static GXOamAttr whichCardPicture[] = {
    SPRITE(-116, -8, SPRITE_32X16, 0, 10),
    SPRITE(-84, -8, SPRITE_32X16, 4, 10),
    SPRITE(-52, -8, SPRITE_32X16, 8, 10),
    SPRITE(-20, -8, SPRITE_32X16, 12, 10),
    SPRITE(12, -8, SPRITE_32X16, 16, 10),
    SPRITE(44, -8, SPRITE_32X16, 20, 10),
    SPRITE(76, -8, SPRITE_32X16, 24, 10),
    LAST_SPRITE(108, -8, SPRITE_8X16, 28, 10)
};

static GXOamAttr gameOverPicture[] = {
    SPRITE(-113, -16, SPRITE_32X32, 0, 9),
    SPRITE(-85, -16, SPRITE_32X32, 4, 9),
    SPRITE(-61, -16, SPRITE_32X32, 8, 9),
    SPRITE(-36, -16, SPRITE_32X32, 12, 9),
    SPRITE(6, -16, SPRITE_32X32, 16, 9),
    SPRITE(34, -16, SPRITE_32X32, 20, 9),
    SPRITE(56, -16, SPRITE_32X32, 12, 9),
    LAST_SPRITE(81, -16, SPRITE_32X32, 24, 9)
};

static GXOamAttr fullHousePicture[] = {
    SPRITE(-53, -8, SPRITE_16X16, 0, 12),
    SPRITE(-38, -8, SPRITE_16X16, 2, 12),
    SPRITE(-26, -8, SPRITE_16X16, 4, 12),
    SPRITE(-19, -8, SPRITE_16X16, 6, 12),
    SPRITE(-7, -8, SPRITE_16X16, 8, 12),
    SPRITE(8, -8, SPRITE_16X16, 10, 12),
    SPRITE(20, -8, SPRITE_16X16, 12, 12),
    SPRITE(31, -8, SPRITE_16X16, 14, 12),
    LAST_SPRITE(41, -8, SPRITE_16X16, 16, 12)
};

static GXOamAttr smallHighScorePicture[] = {
    SPRITE(-24, -8, SPRITE_16X16, 6, 10),
    SPRITE(-55, -8, SPRITE_16X16, 0, 10),
    SPRITE(-41, -8, SPRITE_16X16, 2, 10),
    SPRITE(-35, -8, SPRITE_16X16, 4, 10),
    SPRITE(-5, -8, SPRITE_16X16, 8, 10),
    SPRITE(10, -8, SPRITE_16X16, 10, 10),
    SPRITE(21, -8, SPRITE_16X16, 12, 10),
    SPRITE(34, -8, SPRITE_16X16, 14, 10),
    LAST_SPRITE(45, -8, SPRITE_16X16, 16, 10)
};

static GXOamAttr highScorePicture[] = {
    SPRITE(-97, -16, SPRITE_32X32, 0, 8),
    SPRITE(-79, -16, SPRITE_32X32, 4, 9),
    SPRITE(-64, -16, SPRITE_32X32, 7, 10),
    SPRITE(-46, -16, SPRITE_32X32, 10, 11),
    SPRITE(-10, -16, SPRITE_32X32, 14, 12),
    SPRITE(11, -16, SPRITE_32X32, 18, 9),
    SPRITE(29, -16, SPRITE_32X32, 21, 10),
    SPRITE(47, -16, SPRITE_32X32, 24, 11),
    LAST_SPRITE(65, -16, SPRITE_32X32, 27, 12)
};

static GXOamAttr lovesMeNotPicture[] = {
    SPRITE(-124, -16, SPRITE_32X32, 0, 9),
    SPRITE(-102, -16, SPRITE_32X32, 4, 9),
    SPRITE(-80, -16, SPRITE_32X32, 8, 9),
    SPRITE(-62, -16, SPRITE_32X32, 12, 9),
    SPRITE(-40, -16, SPRITE_32X32, 16, 9),
    SPRITE(-7, -16, SPRITE_32X32, 20, 9),
    SPRITE(15, -16, SPRITE_32X32, 12, 9),
    SPRITE(49, -16, SPRITE_32X32, 24, 9),
    SPRITE(72, -16, SPRITE_32X32, 4, 9),
    LAST_SPRITE(93, -16, SPRITE_32X32, 28, 9)
};

static GXOamAttr playerName5Picture[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 598, 8)
};

static GXOamAttr playerName4Picture[] = {
    SPRITE(-4, -8, SPRITE_16X16, 514, 12),
    LAST_SPRITE(-13, -8, SPRITE_16X16, 523, 12)
};

static GXOamAttr playerName3Picture[] = {
    SPRITE(-5, -8, SPRITE_16X16, 512, 8),
    LAST_SPRITE(-13, -8, SPRITE_16X16, 523, 8)
};

static GXOamAttr playerName1Picture[] = {
    SPRITE(-3, -8, SPRITE_16X16, 576, 10),
    LAST_SPRITE(-13, -8, SPRITE_16X16, 523, 10)
};

static GXOamAttr playerName2Picture[] = {
    SPRITE(-5, -8, SPRITE_16X16, 578, 11),
    LAST_SPRITE(-13, -8, SPRITE_16X16, 523, 11)
};

GXOamAttr* buttonPictures[4] = {
    playAgainButtonPicture, pressedPlayAgainButtonPicture, quitButtonPicture, pressedQuitButtonPicture
};

GXOamAttr* turnPictures[4] = {
    turn1Picture, turn2Picture, turn3Picture, turn4Picture
};

GXOamAttr* otherTurnPictures[4] = {
    otherTurn1Picture, otherTurn2Picture, otherTurn3Picture, otherTurn4Picture
};

GXOamAttr* winnerPictures[WINNER_PICTURE_COUNT] = {
    winPicture, winsPicture, winner1Picture, winner2Picture, winner3Picture, winner4Picture, andPicture, commaPicture
};

GXOamAttr* playerNamePictures[5] = {
    playerName1Picture, playerName2Picture, playerName3Picture, playerName4Picture, playerName5Picture
};

GXOamAttr* bannerPictures[Banner::KIND_COUNT] = {
    playAgainButtonPicture, quitButtonPicture, quitButton2Picture, clearPicture, goalPicture, highScorePicture,
    perfectPicture, smallHighScorePicture, gameOverPicture, youWinPicture, youLosePicture, tooBadPicture,
    drawnGamePicture, startPicture, levelPicture, timesUpPicture, lovesMePicture, reallyLovesMeNotPicture,
    reallyLovesMePicture, lovesMeNotPicture, whichCardPicture, passPicture, outPicture, noPlayableCardsPicture,
    finishPicture, whoWillStartPicture, remainingBlocksPicture, blowPicture, turn1Picture, turn2Picture, turn3Picture,
    turn4Picture, round1Picture, round2Picture, round3Picture, round4Picture, round5Picture, round6Picture,
    round7Picture, junkPicture, onePairPicture, twoPairsPicture, threeOfAKindPicture, fullHousePicture,
    fourOfAKindPicture, fiveOfAKindPicture, winPicture
};

// The graphics, compressed. They are the game's and not here.
extern const u8 playAgainButtonTiles[];
extern const u8 clearTiles[];
extern const u8 goalTiles[];
extern const u8 highScoreTiles[];
extern const u8 perfectTiles[];
extern const u8 smallHighScoreTiles[];
extern const u8 gameOverTiles[];
extern const u8 youWinTiles[];
extern const u8 youLoseTiles[];
extern const u8 tooBadTiles[];
extern const u8 drawnGameTiles[];
extern const u8 startTiles[];
extern const u8 levelTiles[];
extern const u8 timesUpTiles[];
extern const u8 lovesMeTiles[];
extern const u8 reallyLovesMeNotTiles[];
extern const u8 reallyLovesMeTiles[];
extern const u8 lovesMeNotTiles[];
extern const u8 whichCardTiles[];
extern const u8 passTiles[];
extern const u8 outTiles[];
extern const u8 noPlayableCardsTiles[];
extern const u8 finishTiles[];
extern const u8 whoWillStartTiles[];
extern const u8 remainingBlocksTiles[];
extern const u8 blowTiles[];
extern const u8 turnTiles[];
extern const u8 roundTiles[];
extern const u8 junkTiles[];
extern const u8 onePairTiles[];
extern const u8 twoPairsTiles[];
extern const u8 threeOfAKindTiles[];
extern const u8 fullHouseTiles[];
extern const u8 fourOfAKindTiles[];
extern const u8 fiveOfAKindTiles[];
extern const u8 winnersTiles[];

const void* bannerTiles[Banner::KIND_COUNT] = {
    playAgainButtonTiles, NULL, NULL, clearTiles, goalTiles, highScoreTiles, perfectTiles, smallHighScoreTiles,
    gameOverTiles, youWinTiles, youLoseTiles, tooBadTiles, drawnGameTiles, startTiles, levelTiles, timesUpTiles,
    lovesMeTiles, reallyLovesMeNotTiles, reallyLovesMeTiles, lovesMeNotTiles, whichCardTiles, passTiles, outTiles,
    noPlayableCardsTiles, finishTiles, whoWillStartTiles, remainingBlocksTiles, blowTiles, turnTiles, turnTiles,
    turnTiles, turnTiles, roundTiles, roundTiles, roundTiles, roundTiles, roundTiles, roundTiles, roundTiles, junkTiles,
    onePairTiles, twoPairsTiles, threeOfAKindTiles, fullHouseTiles, fourOfAKindTiles, fiveOfAKindTiles, winnersTiles
};

}
