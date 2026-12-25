// ov129
#include "Graphics/SpriteList.hpp"
#include "Minigame/Games/BobombReverse.hpp"

namespace Minigame {

#define FRAME_COUNT(frames) (s32)(sizeof(frames) / sizeof(frames[0]))

// A Bob-omb on its way in the queue. The key on its back has colors of its own for the black one, but not in the picture that
// is there twice.
#define WALKING_BOB_OMB(name, palette, keyPalette) \
    static GXOamAttr name##QueueWalk0[] = { \
        SPRITE(6, -15, SPRITE_16X16, 4, keyPalette), \
        SPRITE(-4, -23, SPRITE_16X16, 78, 4), \
        SPRITE(-18, -20, SPRITE_32X32, 0, palette), \
        SPRITE(-4, 0, SPRITE_16X16, 10, palette), \
        LAST_SPRITE(-19, -2, SPRITE_16X16, 8, palette) \
    }; \
    static GXOamAttr name##QueueWalk1[] = { \
        SPRITE(-4, -22, SPRITE_16X16, 78, 4), \
        SPRITE(7, -15, SPRITE_16X16, 6, keyPalette), \
        SPRITE(-18, -19, SPRITE_32X32, 0, palette), \
        SPRITE(-1, 1, SPRITE_16X16, 14, palette), \
        LAST_SPRITE(-17, 1, SPRITE_16X16, 12, palette) \
    }; \
    static GXOamAttr name##QueueWalk2[] = { \
        SPRITE(-4, -23, SPRITE_16X16, 78, 4), \
        SPRITE(7, -15, SPRITE_16X16, 68, keyPalette), \
        SPRITE(-18, -20, SPRITE_32X32, 0, palette), \
        SPRITE(-2, 2, SPRITE_16X16, 74, palette), \
        LAST_SPRITE(-14, 1, SPRITE_16X16, 72, palette) \
    }; \
    static GXOamAttr name##QueueWalk3[] = { \
        SPRITE(-4, -24, SPRITE_16X16, 78, 4), \
        SPRITE(7, -15, SPRITE_16X16, 70, palette), \
        SPRITE(-8, 2, SPRITE_16X16, 76, palette), \
        LAST_SPRITE(-18, -21, SPRITE_32X32, 0, palette) \
    }; \
    static GXOamAttr name##QueueWalk4[] = { \
        SPRITE(6, -15, SPRITE_16X16, 4, keyPalette), \
        SPRITE(-4, -23, SPRITE_16X16, 78, 4), \
        SPRITE(-18, -20, SPRITE_32X32, 0, palette), \
        SPRITE(-19, 2, SPRITE_16X16, 8, palette), \
        LAST_SPRITE(-4, -2, SPRITE_16X16, 10, palette) \
    }; \
    static GXOamAttr name##QueueWalk5[] = { \
        SPRITE(-4, -22, SPRITE_16X16, 78, 4), \
        SPRITE(7, -15, SPRITE_16X16, 6, keyPalette), \
        SPRITE(-18, -19, SPRITE_32X32, 0, palette), \
        SPRITE(-16, 6, SPRITE_16X16, 12, palette), \
        LAST_SPRITE(-1, -2, SPRITE_16X16, 14, palette) \
    }; \
    static GXOamAttr name##QueueWalk6[] = { \
        SPRITE(-4, -23, SPRITE_16X16, 78, 4), \
        SPRITE(7, -15, SPRITE_16X16, 68, keyPalette), \
        SPRITE(-18, -20, SPRITE_32X32, 0, palette), \
        SPRITE(-14, 4, SPRITE_16X16, 72, palette), \
        LAST_SPRITE(-2, -1, SPRITE_16X16, 74, palette) \
    }; \
    static const SpriteAnimation::Frame name##QueueWalkFrames[] = { \
        { name##QueueWalk0, 4, 0 }, { name##QueueWalk1, 4, 0 }, { name##QueueWalk2, 4, 0 }, { name##QueueWalk3, 4, 0 }, \
        { name##QueueWalk4, 4, 0 }, { name##QueueWalk5, 4, 0 }, { name##QueueWalk6, 4, 0 }, { name##QueueWalk3, 4, 0 } \
    };

WALKING_BOB_OMB(red, 0, 0)
WALKING_BOB_OMB(green, 1, 1)
WALKING_BOB_OMB(yellow, 2, 2)
WALKING_BOB_OMB(blue, 3, 3)
WALKING_BOB_OMB(black, 6, 3)

const SpriteAnimation::Data BobombReverse::walkAnimations[COLOR_COUNT] = {
    { redQueueWalkFrames, FRAME_COUNT(redQueueWalkFrames) },
    { greenQueueWalkFrames, FRAME_COUNT(greenQueueWalkFrames) },
    { yellowQueueWalkFrames, FRAME_COUNT(yellowQueueWalkFrames) },
    { blueQueueWalkFrames, FRAME_COUNT(blueQueueWalkFrames) },
    { blackQueueWalkFrames, FRAME_COUNT(blackQueueWalkFrames) }
};

// One on the board.
#define SMALL_BOB_OMB(name, palette) \
    static GXOamAttr name##Piece0[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 16, palette) }; \
    static GXOamAttr name##Piece1[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 18, palette) }; \
    static const SpriteAnimation::Frame name##PieceFrames[] = { { name##Piece0, 10, 0 }, { name##Piece1, 10, 0 } };

SMALL_BOB_OMB(red, 0)
SMALL_BOB_OMB(green, 1)
SMALL_BOB_OMB(yellow, 2)
SMALL_BOB_OMB(blue, 3)
SMALL_BOB_OMB(black, 6)

const SpriteAnimation::Data BobombReverse::pieceAnimations[COLOR_COUNT] = {
    { redPieceFrames, FRAME_COUNT(redPieceFrames) },
    { greenPieceFrames, FRAME_COUNT(greenPieceFrames) },
    { yellowPieceFrames, FRAME_COUNT(yellowPieceFrames) },
    { bluePieceFrames, FRAME_COUNT(bluePieceFrames) },
    { blackPieceFrames, FRAME_COUNT(blackPieceFrames) }
};

static GXOamAttr possibleMove0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 222, 2)
};

static GXOamAttr possibleMove1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 222, 4)
};

static const SpriteAnimation::Frame possibleMoveFrames[] = { { possibleMove0, 50, 0 }, { possibleMove1, 50, 0 } };

const SpriteAnimation::Data BobombReverse::possibleMoveAnimation = { possibleMoveFrames, FRAME_COUNT(possibleMoveFrames) };

static GXOamAttr queueExplosion0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 86, 4)
};

static GXOamAttr queueExplosion1[] = {
    SPRITE(0, 0, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 25, 4),
    SPRITE(-16, 0, SPRITE_16X16 | SPRITE_FLIP_V, 25, 4),
    SPRITE(0, -16, SPRITE_16X16 | SPRITE_FLIP_H, 25, 4),
    LAST_SPRITE(-16, -16, SPRITE_16X16, 25, 4)
};

static GXOamAttr queueExplosion2[] = {
    SPRITE(-20, 5, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 156, 4),
    SPRITE(5, 7, SPRITE_16X8 | SPRITE_FLIP_V, 156, 4),
    SPRITE(-18, -16, SPRITE_8X16, 154, 4),
    SPRITE(4, -17, SPRITE_16X8, 156, 4),
    SPRITE(-16, -16, SPRITE_32X32, 28, 4),
    SPRITE(-8, -21, SPRITE_16X8, 29, 4),
    SPRITE(-7, 12, SPRITE_16X8 | SPRITE_FLIP_V, 29, 4),
    SPRITE(14, -9, SPRITE_8X16 | SPRITE_FLIP_H, 90, 4),
    LAST_SPRITE(-22, -8, SPRITE_8X16, 90, 4)
};

static GXOamAttr queueExplosion3[] = {
    SPRITE(-4, 22, SPRITE_16X8 | SPRITE_FLIP_V, 156, 4),
    SPRITE(-7, -28, SPRITE_16X8, 156, 4),
    SPRITE(-25, -19, SPRITE_8X16, 154, 4),
    SPRITE(-9, -24, SPRITE_8X8, 155, 4),
    SPRITE(8, -23, SPRITE_16X8, 156, 4),
    SPRITE(19, -5, SPRITE_8X8, 187, 4),
    SPRITE(-23, -24, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 251, 4),
    SPRITE(18, -11, SPRITE_8X8, 220, 4),
    SPRITE(-28, -6, SPRITE_8X8 | SPRITE_FLIP_H, 220, 4),
    SPRITE(17, 8, SPRITE_8X16 | SPRITE_FLIP_H, 218, 4),
    SPRITE(7, 18, SPRITE_16X8, 251, 4),
    SPRITE(-11, 24, SPRITE_8X8, 155, 4),
    SPRITE(-13, 21, SPRITE_8X8 | SPRITE_FLIP_V, 219, 4),
    SPRITE(-24, 9, SPRITE_8X16, 218, 4),
    LAST_SPRITE(-26, 1, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 187, 4)
};

static GXOamAttr queueExplosion4[] = {
    SPRITE(-4, -38, SPRITE_8X8, 188, 4),
    SPRITE(4, 21, SPRITE_8X8, 253, 4),
    SPRITE(-35, -6, SPRITE_8X8, 219, 4),
    SPRITE(26, -1, SPRITE_8X8, 220, 4),
    SPRITE(-24, -34, SPRITE_8X8, 219, 4),
    SPRITE(9, -35, SPRITE_8X8, 188, 4),
    SPRITE(17, -33, SPRITE_8X8, 220, 4),
    SPRITE(18, 16, SPRITE_8X8, 253, 4),
    SPRITE(-20, 22, SPRITE_8X8, 188, 4),
    SPRITE(22, 11, SPRITE_8X8 | SPRITE_FLIP_V, 220, 4),
    SPRITE(-32, -18, SPRITE_8X8, 219, 4),
    SPRITE(26, -14, SPRITE_8X8, 220, 4),
    SPRITE(-34, 7, SPRITE_8X8, 253, 4),
    SPRITE(-16, -36, SPRITE_8X8, 188, 4),
    SPRITE(25, -24, SPRITE_8X8 | SPRITE_FLIP_H, 219, 4),
    SPRITE(-7, 22, SPRITE_8X8 | SPRITE_FLIP_V, 219, 4),
    LAST_SPRITE(-29, 15, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 219, 4)
};

static const SpriteAnimation::Frame queueExplosionFrames[] = {
    { queueExplosion0, 4, 0 }, { queueExplosion1, 4, 0 }, { queueExplosion2, 4, 0 }, { queueExplosion3, 4, 0 }, { queueExplosion4, 4, 0 },
    { NULL, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::queueExplosionAnimation = { queueExplosionFrames, FRAME_COUNT(queueExplosionFrames) };

static GXOamAttr pieceExplosion0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 86, 4)
};

static GXOamAttr pieceExplosion1[] = {
    SPRITE(-16, -16, SPRITE_16X16, 88, 4),
    SPRITE(0, -16, SPRITE_16X16 | SPRITE_FLIP_H, 88, 4),
    SPRITE(-16, 0, SPRITE_16X16 | SPRITE_FLIP_V, 88, 4),
    LAST_SPRITE(0, 0, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 88, 4)
};

static GXOamAttr pieceExplosion2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 28, 4)
};

static GXOamAttr pieceExplosion3[] = {
    SPRITE(-6, 19, SPRITE_16X8 | SPRITE_FLIP_V, 156, 4),
    SPRITE(-4, -25, SPRITE_16X8, 156, 4),
    SPRITE(-20, -18, SPRITE_8X16, 154, 4),
    SPRITE(-8, -24, SPRITE_8X8, 155, 4),
    SPRITE(6, -19, SPRITE_16X8, 156, 4),
    SPRITE(17, -4, SPRITE_8X8, 187, 4),
    SPRITE(-19, -21, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 251, 4),
    SPRITE(15, -10, SPRITE_8X8, 220, 4),
    SPRITE(-22, -6, SPRITE_8X8 | SPRITE_FLIP_H, 220, 4),
    SPRITE(14, 4, SPRITE_8X16 | SPRITE_FLIP_H, 218, 4),
    SPRITE(3, 14, SPRITE_16X8, 251, 4),
    SPRITE(-10, 23, SPRITE_8X8, 155, 4),
    SPRITE(-10, 16, SPRITE_8X8 | SPRITE_FLIP_V, 219, 4),
    SPRITE(-20, 7, SPRITE_8X16, 218, 4),
    LAST_SPRITE(-23, 1, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 187, 4)
};

static GXOamAttr pieceExplosion4[] = {
    SPRITE(-1, -26, SPRITE_8X8, 188, 4),
    SPRITE(0, 22, SPRITE_8X8, 253, 4),
    SPRITE(-28, -2, SPRITE_8X8, 219, 4),
    SPRITE(21, 2, SPRITE_8X8, 220, 4),
    SPRITE(-18, -22, SPRITE_8X8, 219, 4),
    SPRITE(9, -24, SPRITE_8X8, 188, 4),
    SPRITE(15, -19, SPRITE_8X8, 220, 4),
    SPRITE(11, 18, SPRITE_8X8, 253, 4),
    SPRITE(-17, 20, SPRITE_8X8, 188, 4),
    SPRITE(16, 9, SPRITE_8X8 | SPRITE_FLIP_V, 220, 4),
    SPRITE(-25, -13, SPRITE_8X8, 219, 4),
    SPRITE(21, -7, SPRITE_8X8, 220, 4),
    SPRITE(-28, 5, SPRITE_8X8, 253, 4),
    SPRITE(-11, -25, SPRITE_8X8, 188, 4),
    SPRITE(18, -12, SPRITE_8X8 | SPRITE_FLIP_H, 219, 4),
    SPRITE(-8, 22, SPRITE_8X8 | SPRITE_FLIP_V, 219, 4),
    LAST_SPRITE(-24, 12, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 219, 4)
};

static const SpriteAnimation::Frame pieceExplosionFrames[] = {
    { pieceExplosion0, 4, 0 }, { pieceExplosion1, 4, 0 }, { pieceExplosion2, 4, 0 }, { pieceExplosion3, 4, 0 },
    { pieceExplosion4, 4, 0 }, { NULL, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::pieceExplosionAnimation = { pieceExplosionFrames, FRAME_COUNT(pieceExplosionFrames) };

static GXOamAttr pieceSparkles0[] = {
    SPRITE(2, -2, SPRITE_8X8, 190, 2),
    SPRITE(-6, 7, SPRITE_8X8, 191, 2),
    SPRITE(-15, -2, SPRITE_8X8, 159, 2),
    LAST_SPRITE(-7, -11, SPRITE_8X8, 158, 2)
};

static GXOamAttr pieceSparkles1[] = {
    SPRITE(5, -8, SPRITE_8X8, 158, 2),
    SPRITE(-10, 9, SPRITE_8X8, 190, 2),
    SPRITE(-4, -13, SPRITE_8X8, 159, 2),
    SPRITE(3, 3, SPRITE_8X8, 191, 2),
    LAST_SPRITE(-14, -9, SPRITE_8X8, 158, 2)
};

static GXOamAttr pieceSparkles2[] = {
    SPRITE(-8, -17, SPRITE_8X8, 190, 2),
    SPRITE(-2, -11, SPRITE_8X8, 191, 2),
    SPRITE(-14, -3, SPRITE_8X8, 159, 2),
    LAST_SPRITE(-5, 6, SPRITE_8X8, 158, 2)
};

static GXOamAttr pieceSparkles3[] = {
    SPRITE(-4, 3, SPRITE_8X8, 190, 2),
    SPRITE(-2, -12, SPRITE_8X8, 159, 2),
    LAST_SPRITE(-15, -5, SPRITE_8X8, 158, 2)
};

static GXOamAttr pieceSparkles4[] = {
    SPRITE(-13, -8, SPRITE_8X8, 159, 2),
    LAST_SPRITE(1, 1, SPRITE_8X8, 159, 2)
};

static const SpriteAnimation::Frame pieceSparklesFrames[] = {
    { pieceSparkles0, 4, 0 }, { pieceSparkles1, 4, 0 }, { pieceSparkles2, 4, 0 }, { pieceSparkles3, 4, 0 }, { pieceSparkles4, 4, 0 },
    { NULL, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::sparklesAnimation = { pieceSparklesFrames, FRAME_COUNT(pieceSparklesFrames) };

static GXOamAttr juniorHair0[] = {
    SPRITE(-27, -32, SPRITE_32X32, 144, 5),
    LAST_SPRITE(5, -32, SPRITE_8X32, 148, 5)
};

static GXOamAttr juniorHair1[] = {
    SPRITE(-27, -32, SPRITE_32X32, 149, 5),
    LAST_SPRITE(5, -32, SPRITE_8X32, 153, 5)
};

static GXOamAttr juniorHair2[] = {
    LAST_SPRITE(-19, -32, SPRITE_32X32, 140, 5)
};

static GXOamAttr juniorHair3[] = {
    LAST_SPRITE(-11, -32, SPRITE_32X32, 136, 5)
};

static GXOamAttr juniorHair4[] = {
    LAST_SPRITE(-11, -32, SPRITE_32X32, 132, 5)
};

static const SpriteAnimation::Frame juniorHairFrames[] = {
    { juniorHair0, 5, 0 }, { juniorHair1, 4, 0 }, { juniorHair0, 2, 0 }, { juniorHair2, 4, 0 }, { juniorHair1, 4, 0 }, { juniorHair0, 3, 0 },
    { juniorHair1, 4, 0 }, { juniorHair0, 2, 0 }, { juniorHair3, 3, 0 }, { juniorHair1, 4, 0 }, { juniorHair0, 5, 0 }, { juniorHair2, 3, 0 },
    { juniorHair1, 2, 0 }, { juniorHair2, 4, 0 }, { juniorHair3, 4, 0 }, { juniorHair4, 4, 0 }, { juniorHair3, 4, 0 }, { juniorHair4, 4, 0 },
    { juniorHair2, 4, 0 }, { juniorHair3, 4, 0 }, { juniorHair4, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::hairAnimation = { juniorHairFrames, FRAME_COUNT(juniorHairFrames) };

// These four are never drawn: commitFrame() changes the background by the number of the frame.

static GXOamAttr juniorTail0[] = {
    SPRITE(16, -24, SPRITE_16X16, 474, 11),
    LAST_SPRITE(32, -24, SPRITE_8X16, 476, 6)
};

static GXOamAttr juniorTail1[] = {
    LAST_SPRITE(16, -24, SPRITE_16X16, 411, 11)
};

static const SpriteAnimation::Frame juniorTailFrames[] = {
    { juniorTail0, 4, 0 }, { juniorTail1, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::tailAnimation = { juniorTailFrames, FRAME_COUNT(juniorTailFrames) };

static GXOamAttr juniorBlink0[] = {
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(0, -24, SPRITE_8X8, 472, 9),
    SPRITE(0, -32, SPRITE_8X8, 440, 9),
    SPRITE(-8, -32, SPRITE_8X8, 439, 9),
    SPRITE(-8, -24, SPRITE_8X8, 471, 9),
    SPRITE(-8, -16, SPRITE_8X8, 503, 9),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-16, -16, SPRITE_8X8, 502, 9),
    SPRITE(-16, -24, SPRITE_8X8, 470, 9),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    SPRITE(-24, -8, SPRITE_8X8, 533, 5),
    SPRITE(-24, -16, SPRITE_8X8, 501, 9),
    SPRITE(-24, -24, SPRITE_8X8, 469, 9),
    LAST_SPRITE(-24, -32, SPRITE_8X8, 437, 9)
};

static GXOamAttr juniorBlink1[] = {
    SPRITE(-8, -32, SPRITE_16X8, 290, 9),
    SPRITE(-16, -16, SPRITE_16X8, 353, 9),
    SPRITE(-16, -24, SPRITE_16X8, 321, 9),
    SPRITE(0, -24, SPRITE_8X8, 323, 9),
    SPRITE(-24, -32, SPRITE_8X16, 288, 9),
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    SPRITE(-24, -8, SPRITE_8X8, 533, 5),
    LAST_SPRITE(-24, -16, SPRITE_8X8, 501, 9)
};

static GXOamAttr juniorBlink2[] = {
    SPRITE(-16, -16, SPRITE_8X8, 502, 9),
    SPRITE(-8, -16, SPRITE_8X8, 358, 9),
    SPRITE(-8, -32, SPRITE_16X8, 294, 9),
    SPRITE(-16, -24, SPRITE_16X8, 325, 9),
    SPRITE(0, -24, SPRITE_8X8, 327, 9),
    SPRITE(-24, -32, SPRITE_8X16, 292, 9),
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    SPRITE(-24, -8, SPRITE_8X8, 533, 5),
    LAST_SPRITE(-24, -16, SPRITE_8X8, 501, 9)
};

static const SpriteAnimation::Frame juniorBlinkFrames[] = {
    { juniorBlink0, 250, 0 }, { juniorBlink1, 4, 0 }, { juniorBlink2, 4, 0 }, { juniorBlink1, 4, 0 }
};

const SpriteAnimation::Data BobombReverse::blinkAnimation = { juniorBlinkFrames, FRAME_COUNT(juniorBlinkFrames) };

static GXOamAttr juniorPoint0[] = {
    SPRITE(-16, 16, SPRITE_16X8, 630, 6),
    SPRITE(0, 8, SPRITE_8X8, 600, 5),
    SPRITE(0, 0, SPRITE_8X8, 568, 5),
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(0, -24, SPRITE_8X8, 472, 9),
    SPRITE(0, -32, SPRITE_8X8, 440, 9),
    SPRITE(-8, -32, SPRITE_8X8, 439, 9),
    SPRITE(-8, -24, SPRITE_8X8, 471, 9),
    SPRITE(-8, -16, SPRITE_8X8, 503, 9),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-8, 0, SPRITE_8X8, 567, 5),
    SPRITE(-8, 8, SPRITE_8X8, 599, 5),
    SPRITE(-16, 8, SPRITE_8X8, 598, 5),
    SPRITE(-16, 0, SPRITE_8X8, 566, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-16, -16, SPRITE_8X8, 502, 9),
    SPRITE(-16, -24, SPRITE_8X8, 470, 9),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    SPRITE(-32, 0, SPRITE_8X8, 564, 5),
    SPRITE(-32, 16, SPRITE_8X8, 628, 10),
    SPRITE(-32, 24, SPRITE_8X8, 660, 10),
    SPRITE(-24, 24, SPRITE_8X8, 661, 10),
    SPRITE(-24, 16, SPRITE_8X8, 629, 7),
    SPRITE(-24, 8, SPRITE_8X8, 597, 7),
    SPRITE(-24, 0, SPRITE_8X8, 565, 5),
    SPRITE(-24, -8, SPRITE_8X8, 533, 5),
    SPRITE(-24, -16, SPRITE_8X8, 501, 9),
    SPRITE(-24, -24, SPRITE_8X8, 469, 9),
    LAST_SPRITE(-24, -32, SPRITE_8X8, 437, 9)
};

static GXOamAttr juniorPoint1[] = {
    SPRITE(-16, 16, SPRITE_16X8, 630, 6),
    SPRITE(0, -24, SPRITE_8X8, 472, 9),
    SPRITE(0, -32, SPRITE_8X8, 440, 9),
    SPRITE(-8, -32, SPRITE_8X8, 439, 9),
    SPRITE(-8, -24, SPRITE_8X8, 471, 9),
    SPRITE(-8, -16, SPRITE_8X8, 503, 9),
    SPRITE(-16, -16, SPRITE_8X8, 502, 9),
    SPRITE(-16, -24, SPRITE_8X8, 470, 9),
    SPRITE(-24, -24, SPRITE_8X8, 469, 9),
    SPRITE(-24, -32, SPRITE_8X8, 437, 9),
    SPRITE(-32, 24, SPRITE_8X8, 408, 10),
    SPRITE(-40, 24, SPRITE_8X8, 407, 10),
    SPRITE(-40, 16, SPRITE_8X8, 375, 10),
    SPRITE(-32, 16, SPRITE_8X8, 376, 10),
    SPRITE(-24, 16, SPRITE_8X16, 377, 7),
    SPRITE(-32, 8, SPRITE_8X8, 344, 7),
    SPRITE(-24, 8, SPRITE_8X8, 345, 5),
    SPRITE(-16, 8, SPRITE_8X8, 346, 5),
    SPRITE(-8, 8, SPRITE_8X8, 347, 5),
    SPRITE(0, 8, SPRITE_8X8, 348, 5),
    SPRITE(0, 0, SPRITE_8X8, 316, 5),
    SPRITE(-8, 0, SPRITE_8X8, 315, 5),
    SPRITE(-16, 0, SPRITE_8X8, 314, 5),
    SPRITE(-24, 0, SPRITE_8X8, 313, 5),
    SPRITE(-32, 0, SPRITE_8X8, 312, 5),
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    SPRITE(-24, -8, SPRITE_8X8, 533, 5),
    LAST_SPRITE(-24, -16, SPRITE_8X8, 501, 9)
};

static GXOamAttr juniorPoint2[] = {
    SPRITE(0, -24, SPRITE_8X8, 472, 9),
    SPRITE(0, -32, SPRITE_8X8, 440, 9),
    SPRITE(-8, -32, SPRITE_8X8, 439, 9),
    SPRITE(-8, -24, SPRITE_8X8, 471, 9),
    SPRITE(-8, -16, SPRITE_8X8, 503, 9),
    SPRITE(-16, -16, SPRITE_8X8, 502, 9),
    SPRITE(-16, -24, SPRITE_8X8, 470, 9),
    SPRITE(-24, -24, SPRITE_8X8, 469, 9),
    SPRITE(-24, -32, SPRITE_8X8, 437, 9),
    SPRITE(0, -16, SPRITE_8X8, 504, 9),
    SPRITE(-16, -32, SPRITE_8X8, 438, 9),
    SPRITE(-32, -16, SPRITE_8X8, 500, 5),
    SPRITE(-24, -16, SPRITE_8X8, 501, 9),
    SPRITE(-8, 16, SPRITE_8X8, 373, 11),
    SPRITE(-16, 16, SPRITE_8X8, 372, 6),
    SPRITE(-24, 16, SPRITE_8X16, 371, 7),
    SPRITE(-32, 16, SPRITE_8X8, 370, 10),
    SPRITE(-40, 16, SPRITE_8X8, 369, 10),
    SPRITE(-48, 16, SPRITE_8X8, 368, 7),
    SPRITE(-48, 8, SPRITE_8X8, 336, 11),
    SPRITE(-40, 8, SPRITE_8X8, 337, 10),
    SPRITE(-32, 8, SPRITE_8X8, 338, 7),
    SPRITE(-24, 8, SPRITE_8X8, 339, 7),
    SPRITE(-16, 8, SPRITE_8X8, 340, 5),
    SPRITE(-8, 8, SPRITE_8X8, 341, 5),
    SPRITE(0, 8, SPRITE_8X8, 342, 5),
    SPRITE(0, 0, SPRITE_8X8, 310, 5),
    SPRITE(-8, 0, SPRITE_8X8, 309, 5),
    SPRITE(-16, 0, SPRITE_8X8, 308, 5),
    SPRITE(-24, 0, SPRITE_8X8, 307, 5),
    SPRITE(-32, 0, SPRITE_8X8, 306, 5),
    SPRITE(0, -8, SPRITE_8X8, 536, 5),
    SPRITE(-8, -8, SPRITE_8X8, 535, 5),
    SPRITE(-16, -8, SPRITE_8X8, 534, 5),
    SPRITE(-40, -8, SPRITE_8X8, 531, 5),
    SPRITE(-32, -8, SPRITE_8X8, 532, 5),
    LAST_SPRITE(-24, -8, SPRITE_8X8, 533, 5)
};

static const SpriteAnimation::Frame juniorPointFrames[] = {
    { juniorPoint0, 3, 0 }, { juniorPoint1, 3, 0 }, { juniorPoint2, 48, 0 }, { juniorPoint1, 3, 0 }, { juniorPoint0, 3, 0 }
};

const SpriteAnimation::Data BobombReverse::pointAnimation = { juniorPointFrames, FRAME_COUNT(juniorPointFrames) };

static GXOamAttr cellPress0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 672, 13)
};

static GXOamAttr cellPress1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 678, 14)
};

static const SpriteAnimation::Frame cellPressFrames[] = {
    { cellPress0, 120, 0 }, { cellPress1, 12, 0 }
};

const SpriteAnimation::Data BobombReverse::pressAnimation = { cellPressFrames, FRAME_COUNT(cellPressFrames) };

static GXOamAttr fallShadowSprites[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 84, 0)
};

const GXOamAttr* const BobombReverse::fallShadowPicture = fallShadowSprites;

static GXOamAttr queueShadowSprites[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 21, 4)
};

const GXOamAttr* const BobombReverse::queueShadowPicture = queueShadowSprites;

static GXOamAttr blackHintSprites[] = {
    SPRITE(-80, -24, SPRITE_64X32, 384, 0),
    SPRITE(-16, -24, SPRITE_64X32, 392, 0),
    LAST_SPRITE(48, -24, SPRITE_32X32, 400, 0)
};

const GXOamAttr* const BobombReverse::hintPicture = blackHintSprites;

static GXOamAttr destroyedSprites[] = {
    SPRITE(-48, -8, SPRITE_32X16, 320, 0),
    SPRITE(-16, -8, SPRITE_32X16, 324, 0),
    LAST_SPRITE(16, -8, SPRITE_32X16, 328, 0)
};

const GXOamAttr* const BobombReverse::outPicture = destroyedSprites;

}
