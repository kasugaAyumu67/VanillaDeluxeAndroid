// ov129
#include "Graphics/SpriteList.hpp"
#include "Minigame/Games/SnowballSlam.hpp"

namespace Minigame {

#define FRAME_COUNT(frames) ((s32)(sizeof(frames) / sizeof(frames[0])))

static GXOamAttr teamsSprites[] = {
    SPRITE(0, -11, SPRITE_32X32, 284, 6),
    SPRITE(-28, -21, SPRITE_32X32, 280, 6),
    SPRITE(-32, 8, SPRITE_16X8, 437, 7),
    SPRITE(-16, 8, SPRITE_8X8, 439, 7),
    SPRITE(-16, 0, SPRITE_16X8, 437, 7),
    SPRITE(0, 0, SPRITE_8X8, 439, 7),
    SPRITE(0, -8, SPRITE_16X8, 437, 7),
    SPRITE(16, -8, SPRITE_8X8, 439, 7),
    SPRITE(16, -16, SPRITE_16X8, 437, 7),
    SPRITE(32, -16, SPRITE_8X8, 439, 7),
    SPRITE(-64, 24, SPRITE_32X8, 416, 7),
    SPRITE(-32, 24, SPRITE_32X8, 420, 7),
    SPRITE(0, 24, SPRITE_32X8, 424, 7),
    SPRITE(32, 24, SPRITE_32X8, 428, 7),
    SPRITE(64, 24, SPRITE_16X8, 432, 7),
    SPRITE(-48, 16, SPRITE_16X8, 386, 7),
    SPRITE(-32, 16, SPRITE_8X8, 388, 7),
    SPRITE(32, -24, SPRITE_16X8, 434, 3),
    SPRITE(48, -24, SPRITE_8X8, 436, 3),
    SPRITE(-72, -32, SPRITE_32X8, 389, 7),
    SPRITE(-40, -32, SPRITE_32X8, 393, 7),
    SPRITE(-8, -32, SPRITE_32X8, 397, 7),
    SPRITE(24, -32, SPRITE_32X8, 401, 7),
    LAST_SPRITE(56, -32, SPRITE_16X8, 405, 7)
};

GXOamAttr* snowballTeamsPicture = teamsSprites;

static GXOamAttr brokenSnowman0[] = {
    SPRITE(-12, -4, SPRITE_8X16, 77 | SPRITE_PRIORITY(2), 5),
    SPRITE(-12, -24, SPRITE_16X16, 13 | SPRITE_PRIORITY(1), 5),
    SPRITE(-7, -42, SPRITE_16X16, 78 | SPRITE_PRIORITY(1), 5),
    SPRITE(-16, -35, SPRITE_32X32, 9 | SPRITE_PRIORITY(1), 5),
    LAST_SPRITE(-16, -18, SPRITE_32X32, 137 | SPRITE_PRIORITY(2), 5)
};

static GXOamAttr brokenSnowman1[] = {
    SPRITE(-12, -4, SPRITE_8X16, 77 | SPRITE_PRIORITY(2), 5),
    SPRITE(-10, -20, SPRITE_16X16, 13 | SPRITE_PRIORITY(1), 5),
    SPRITE(-5, -38, SPRITE_16X16, 78 | SPRITE_PRIORITY(1), 5),
    SPRITE(-14, -31, SPRITE_32X32, 9 | SPRITE_PRIORITY(1), 5),
    LAST_SPRITE(-16, -18, SPRITE_32X32, 137 | SPRITE_PRIORITY(2), 5)
};

static GXOamAttr brokenSnowman2[] = {
    SPRITE(3, -26, SPRITE_16X16, 78 | SPRITE_PRIORITY(2), 5),
    SPRITE(-2, -9, SPRITE_16X16, 13 | SPRITE_PRIORITY(2), 5),
    SPRITE(-6, -19, SPRITE_32X16, 9 | SPRITE_PRIORITY(2), 5),
    SPRITE(-22, -18, SPRITE_32X32, 141 | SPRITE_PRIORITY(2), 5),
    SPRITE(2, -18, SPRITE_16X32, 146 | SPRITE_PRIORITY(2), 5),
    LAST_SPRITE(18, -18, SPRITE_8X32, 148 | SPRITE_PRIORITY(2), 5)
};

static GXOamAttr brokenSnowman3[] = {
    SPRITE(8, -12, SPRITE_16X16, 78 | SPRITE_PRIORITY(2), 5),
    SPRITE(-5, -15, SPRITE_32X32, 145 | SPRITE_PRIORITY(2), 5),
    LAST_SPRITE(-27, -15, SPRITE_32X32, 141 | SPRITE_PRIORITY(2), 5)
};

static GXOamAttr brokenSnowman4[] = {
    SPRITE(15, -6, SPRITE_16X16, 78 | SPRITE_PRIORITY(2), 5),
    SPRITE(-3, -13, SPRITE_32X32, 145 | SPRITE_PRIORITY(2), 5),
    LAST_SPRITE(-29, -13, SPRITE_32X32, 141 | SPRITE_PRIORITY(2), 5)
};

static GXOamAttr brokenSnowman5[] = {
    SPRITE(20, -2, SPRITE_16X16, 78 | SPRITE_PRIORITY(2), 5),
    LAST_SPRITE(-32, -13, SPRITE_64X32, 141 | SPRITE_PRIORITY(2), 5)
};

static const SpriteAnimation::Frame snowmanAnimationFrames[] = {
    { brokenSnowman0, 3, 0 },
    { brokenSnowman1, 5, 0 },
    { brokenSnowman2, 4, 0 },
    { brokenSnowman3, 4, 0 },
    { brokenSnowman4, 4, 0 },
    { brokenSnowman5, 60, 0 }
};

const SpriteAnimation::Data snowmanAnimation = { snowmanAnimationFrames, FRAME_COUNT(snowmanAnimationFrames) };

static GXOamAttr snowmanArrow0[] = { LAST_SPRITE(-20, -12, SPRITE_32X32, 153, 5) };

static GXOamAttr snowmanArrow1[] = { LAST_SPRITE(-16, -16, SPRITE_32X32, 153, 5) };

static const SpriteAnimation::Frame snowmanArrowAnimationFrames[] = {
    { snowmanArrow0, 30, 0 },
    { snowmanArrow1, 30, 0 }
};

const SpriteAnimation::Data snowmanArrowAnimation = { snowmanArrowAnimationFrames, FRAME_COUNT(snowmanArrowAnimationFrames) };

static GXOamAttr throwMark0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 163, 3) };

static GXOamAttr throwMark1[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 163, 2) };

static const SpriteAnimation::Frame snowballThrowAnimationFrames[] = {
    { throwMark0, 8, 0 },
    { throwMark1, 8, 0 }
};

const SpriteAnimation::Data snowballThrowAnimation = { snowballThrowAnimationFrames, FRAME_COUNT(snowballThrowAnimationFrames) };

static GXOamAttr walkMark0[] = {
    SPRITE(-16, -9, SPRITE_8X16 | SPRITE_FLIP_H, 194, 3),
    SPRITE(8, -9, SPRITE_8X16, 194, 3),
    SPRITE(-9, 8, SPRITE_16X8 | SPRITE_FLIP_V, 227, 3),
    SPRITE(-9, -16, SPRITE_16X8, 227, 3),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 149, 3)
};

static GXOamAttr walkMark1[] = {
    SPRITE(-14, -9, SPRITE_8X16 | SPRITE_FLIP_H, 194, 3),
    SPRITE(6, -9, SPRITE_8X16, 194, 3),
    SPRITE(-9, 6, SPRITE_16X8 | SPRITE_FLIP_V, 227, 3),
    SPRITE(-9, -14, SPRITE_16X8, 227, 3),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 149, 3)
};

static GXOamAttr walkMark2[] = {
    SPRITE(-12, -9, SPRITE_8X16 | SPRITE_FLIP_H, 194, 3),
    SPRITE(4, -9, SPRITE_8X16, 194, 3),
    SPRITE(-9, 4, SPRITE_16X8 | SPRITE_FLIP_V, 227, 3),
    SPRITE(-9, -12, SPRITE_16X8, 227, 3),
    LAST_SPRITE(-16, -16, SPRITE_32X32, 149, 3)
};

static const SpriteAnimation::Frame snowballWalkAnimationFrames[] = {
    { walkMark0, 7, 0 },
    { walkMark1, 7, 0 },
    { walkMark2, 7, 0 },
    { walkMark1, 7, 0 }
};

const SpriteAnimation::Data snowballWalkAnimation = { snowballWalkAnimationFrames, FRAME_COUNT(snowballWalkAnimationFrames) };

static GXOamAttr snowballSprites[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 162, 0) };

GXOamAttr* snowballPicture = snowballSprites;

static GXOamAttr nameArrow0[] = { LAST_SPRITE(-8, -16, SPRITE_16X16, 24, 2) };
static GXOamAttr nameArrow1[] = { LAST_SPRITE(-8, -16, SPRITE_16X16, 24, 0) };
static GXOamAttr nameArrow2[] = { LAST_SPRITE(-8, -16, SPRITE_16X16, 24, 6) };
static GXOamAttr nameArrow3[] = { LAST_SPRITE(-8, -16, SPRITE_16X16, 24, 3) };

GXOamAttr* snowballNameArrows[4] = { nameArrow0, nameArrow1, nameArrow2, nameArrow3 };

}
