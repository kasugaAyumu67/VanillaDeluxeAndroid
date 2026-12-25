// ov011
#include "Game/Effect.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr debrisPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr debrisPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr debrisPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr debrisPicture7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr debrisPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr debrisPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr debrisPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr debrisPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 0, 2)
};

static OAM::Anim::Frame bigDebrisFrames[] = {
    { debrisPicture1, 3, 0 },
    { debrisPicture2, 3, 0 },
    { debrisPicture3, 3, 0 },
    { debrisPicture4, 3, 0 }
};

static OAM::Anim::Frame smallDebrisFrames[] = {
    { debrisPicture5, 3, 0 },
    { debrisPicture6, 3, 0 },
    { debrisPicture7, 3, 0 },
    { debrisPicture8, 3, 0 }
};

const OAM::Anim::FrameEntry Effect::volcanoDebrisPictures[2] = { { bigDebrisFrames, 4 }, { smallDebrisFrames, 4 } };

GXOamAttr* const Effect::debrisPictures[8] = {
    debrisPicture1, debrisPicture2, debrisPicture3, debrisPicture4, debrisPicture5, debrisPicture6,
    debrisPicture7, debrisPicture8
};

static GXOamAttr pointsPicture10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 10, 0)
};

static GXOamAttr pointsPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 4, 2)
};

static GXOamAttr pointsPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 7, 2)
};

static GXOamAttr pointsPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 0, 0)
};

static GXOamAttr pointsPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 2, 0)
};

static GXOamAttr pointsPicture7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 6, 2)
};

static GXOamAttr pointsPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 3, 0)
};

static GXOamAttr pointsPicture9[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X16, 8, 1)
};

static GXOamAttr pointsPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 5, 2)
};

static GXOamAttr pointsPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 1, 0)
};

GXOamAttr* const Effect::pointsPictures[] = {
    pointsPicture1, pointsPicture2, pointsPicture3, pointsPicture4, pointsPicture5, pointsPicture6,
    pointsPicture7, pointsPicture8, pointsPicture9, pointsPicture10
};

static GXOamAttr brickPicture31[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 14, 0)
};

static GXOamAttr brickPicture7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 2, 1)
};

static GXOamAttr brickPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr brickPicture27[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 12, 0)
};

static GXOamAttr brickPicture29[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 14, 0)
};

static GXOamAttr brickPicture30[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 14, 0)
};

static GXOamAttr brickPicture17[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr brickPicture20[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr brickPicture25[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 12, 0)
};

static GXOamAttr brickPicture26[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 12, 0)
};

static GXOamAttr brickPicture13[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr brickPicture16[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr brickPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr brickPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 2, 1)
};

static GXOamAttr brickPicture18[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr brickPicture21[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr brickPicture11[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr brickPicture19[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr brickPicture22[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr brickPicture24[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr brickPicture9[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr brickPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 2, 1)
};

static GXOamAttr brickPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr brickPicture12[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr brickPicture14[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr brickPicture15[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr brickPicture28[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 12, 0)
};

static GXOamAttr brickPicture10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr brickPicture23[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr brickPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 1)
};

static GXOamAttr brickPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr redNumberPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 7, 1)
};

static GXOamAttr redNumberPicture7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 6, 1)
};

static GXOamAttr redNumberPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 5, 1)
};

static GXOamAttr redNumberPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 4, 1)
};

static GXOamAttr redNumberPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 3, 1)
};

static GXOamAttr redNumberPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 2, 1)
};

static GXOamAttr redNumberPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 1, 1)
};

static GXOamAttr redNumberPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 0, 1)
};

static GXOamAttr brickPicture32[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V | SPRITE_256_COLORS, 14, 0)
};

static GXOamAttr pipeShardPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 3)
};

static GXOamAttr pipeShardPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 3)
};

static GXOamAttr starPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 0)
};

static GXOamAttr starPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr starPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr starPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 0)
};

static GXOamAttr starPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr shinePicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr shinePicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 0)
};

static GXOamAttr shinePicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr shinePicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr shinePicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 0)
};

static GXOamAttr shinePicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr glitterPicture19[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 18, 0)
};

static GXOamAttr glitterPicture18[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 17, 0)
};

static GXOamAttr glitterPicture17[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 16, 0)
};

static GXOamAttr glitterPicture16[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 15, 1)
};

static GXOamAttr glitterPicture15[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 14, 1)
};

static GXOamAttr glitterPicture14[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 13, 1)
};

static GXOamAttr glitterPicture13[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 12, 1)
};

static GXOamAttr glitterPicture12[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 11, 1)
};

static GXOamAttr glitterPicture11[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 10, 1)
};

static GXOamAttr glitterPicture10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 9, 1)
};

static GXOamAttr glitterPicture9[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 8, 1)
};

static GXOamAttr glitterPicture8[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 7, 1)
};

static GXOamAttr glitterPicture7[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 6, 1)
};

static GXOamAttr glitterPicture6[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 5, 1)
};

static GXOamAttr glitterPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 4, 1)
};

static GXOamAttr glitterPicture4[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 3, 1)
};

static GXOamAttr glitterPicture3[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 2, 1)
};

static GXOamAttr glitterPicture2[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 1, 1)
};

static GXOamAttr glitterPicture1[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8, 0, 1)
};

GXOamAttr* const Effect::pipeShardPictures[2] = { pipeShardPicture1, pipeShardPicture2 };
GXOamAttr* const Effect::starPictures[5] = { starPicture1, starPicture2, starPicture3, starPicture4, starPicture5 };

GXOamAttr* const Effect::shinePictures[6] = {
    shinePicture1, shinePicture2, shinePicture3, shinePicture4, shinePicture5, shinePicture6
};

GXOamAttr* const Effect::redNumberPictures[8] = {
    redNumberPicture1, redNumberPicture2, redNumberPicture3, redNumberPicture4, redNumberPicture5,
    redNumberPicture6, redNumberPicture7, redNumberPicture8
};

GXOamAttr* const Effect::glitterPictures[] = {
    glitterPicture1, glitterPicture2, glitterPicture3, glitterPicture4, glitterPicture5, glitterPicture6,
    glitterPicture7, glitterPicture8, glitterPicture9, glitterPicture10, glitterPicture11, glitterPicture12,
    glitterPicture13, glitterPicture14, glitterPicture15, glitterPicture16, glitterPicture17, glitterPicture18,
    glitterPicture19
};

GXOamAttr* const Effect::brickPictures[8][4] = {
    { brickPicture1, brickPicture2, brickPicture3, brickPicture4 },
    { brickPicture5, brickPicture6, brickPicture7, brickPicture8 },
    { brickPicture9, brickPicture10, brickPicture11, brickPicture12 },
    { brickPicture13, brickPicture14, brickPicture15, brickPicture16 },
    { brickPicture17, brickPicture18, brickPicture19, brickPicture20 },
    { brickPicture21, brickPicture22, brickPicture23, brickPicture24 },
    { brickPicture25, brickPicture26, brickPicture27, brickPicture28 },
    { brickPicture29, brickPicture30, brickPicture31, brickPicture32 }
};
