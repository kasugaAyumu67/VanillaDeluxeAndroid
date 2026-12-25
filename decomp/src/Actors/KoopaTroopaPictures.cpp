// ov011
#include "Actors/KoopaTroopa.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr koopaTroopaPicture14[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 52, 2)
};

static GXOamAttr koopaTroopaPicture42[] = {
    LAST_SPRITE(-7, -32, SPRITE_16X32 | SPRITE_256_COLORS, 166, 2)
};

static GXOamAttr koopaTroopaPicture26[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 85, 2)
};

static GXOamAttr koopaTroopaPicture23[] = {
    LAST_SPRITE(-8, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 70, 2)
};

static GXOamAttr koopaTroopaPicture22[] = {
    LAST_SPRITE(-7, -32, SPRITE_16X32 | SPRITE_256_COLORS, 74, 2)
};

static GXOamAttr koopaTroopaPicture21[] = {
    LAST_SPRITE(-8, -32, SPRITE_16X32 | SPRITE_256_COLORS, 70, 2)
};

static GXOamAttr koopaTroopaPicture20[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 66, 2)
};

static GXOamAttr koopaTroopaPicture19[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 68, 2)
};

static GXOamAttr koopaTroopaPicture18[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_256_COLORS, 66, 2)
};

static GXOamAttr koopaTroopaPicture17[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_256_COLORS, 64, 2)
};

static GXOamAttr koopaTroopaPicture16[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 60, 2)
};

static GXOamAttr koopaTroopaPicture15[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 56, 2)
};

static GXOamAttr koopaTroopaPicture13[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 48, 2)
};

static GXOamAttr koopaTroopaPicture12[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 44, 2)
};

static GXOamAttr koopaTroopaPicture11[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 40, 2)
};

static GXOamAttr koopaTroopaPicture10[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 36, 2)
};

static GXOamAttr koopaTroopaPicture9[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 32, 2)
};

static GXOamAttr koopaTroopaPicture8[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 28, 2)
};

static GXOamAttr koopaTroopaPicture7[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 24, 2)
};

static GXOamAttr koopaTroopaPicture6[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 20, 2)
};

static GXOamAttr koopaTroopaPicture5[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 16, 2)
};

static GXOamAttr koopaTroopaPicture4[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 12, 2)
};

static GXOamAttr koopaTroopaPicture3[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 2)
};

static GXOamAttr koopaTroopaPicture2[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 4, 2)
};

static GXOamAttr koopaTroopaPicture1[] = {
    LAST_SPRITE(-5, -32, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr koopaTroopaPicture25[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 81, 2)
};

static GXOamAttr koopaTroopaPicture24[] = {
    SPRITE(-7, -16, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 78, 2),
    LAST_SPRITE(-15, -16, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 80, 2)
};

static GXOamAttr koopaTroopaPicture28[] = {
    SPRITE(-3, -34, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 94, 2),
    LAST_SPRITE(-11, -34, SPRITE_8X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 98, 2)
};

static GXOamAttr koopaTroopaPicture38[] = {
    SPRITE(-8, -12, SPRITE_16X16 | SPRITE_256_COLORS, 152, 2),
    LAST_SPRITE(-16, -28, SPRITE_32X16 | SPRITE_256_COLORS, 154, 2)
};

static GXOamAttr koopaTroopaPicture39[] = {
    SPRITE(-9, -29, SPRITE_16X32 | SPRITE_256_COLORS, 158, 2),
    LAST_SPRITE(-16, -20, SPRITE_32X8 | SPRITE_256_COLORS, 162, 2)
};

static GXOamAttr koopaTroopaPicture40[] = {
    SPRITE(-7, -29, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 158, 2),
    LAST_SPRITE(-16, -21, SPRITE_32X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 164, 2)
};

static GXOamAttr koopaTroopaPicture41[] = {
    SPRITE(-8, -12, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 152, 2),
    LAST_SPRITE(-16, -28, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 154, 2)
};

static GXOamAttr koopaTroopaPicture29[] = {
    SPRITE(-6, -27, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 100, 2),
    SPRITE(-8, -18, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 102, 2),
    LAST_SPRITE(-8, -2, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 104, 2)
};

static GXOamAttr koopaTroopaPicture30[] = {
    SPRITE(-5, -29, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -17, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 107, 2),
    LAST_SPRITE(-12, -32, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 111, 2)
};

static GXOamAttr koopaTroopaPicture31[] = {
    SPRITE(-5, -30, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -18, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 113, 2),
    LAST_SPRITE(-15, -31, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 117, 2)
};

static GXOamAttr koopaTroopaPicture32[] = {
    SPRITE(-5, -31, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -19, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 119, 2),
    LAST_SPRITE(-15, -22, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 123, 2)
};

static GXOamAttr koopaTroopaPicture33[] = {
    SPRITE(-17, -24, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 124, 2),
    SPRITE(-5, -32, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    LAST_SPRITE(-9, -20, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 125, 2)
};

static GXOamAttr koopaTroopaPicture34[] = {
    SPRITE(-5, -31, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -19, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 129, 2),
    LAST_SPRITE(-16, -24, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 133, 2)
};

static GXOamAttr koopaTroopaPicture35[] = {
    SPRITE(-5, -30, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -18, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 134, 2),
    LAST_SPRITE(-12, -32, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 138, 2)
};

static GXOamAttr koopaTroopaPicture36[] = {
    SPRITE(-5, -29, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -17, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 140, 2),
    LAST_SPRITE(-12, -32, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 144, 2)
};

static GXOamAttr koopaTroopaPicture37[] = {
    SPRITE(-5, -28, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 105, 2),
    SPRITE(-9, -16, SPRITE_16X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 146, 2),
    LAST_SPRITE(-13, -31, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 150, 2)
};

static GXOamAttr koopaTroopaPicture27[] = {
    SPRITE(-4, -30, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 89, 2),
    SPRITE(-12, -30, SPRITE_8X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 91, 2),
    SPRITE(-4, -14, SPRITE_16X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 92, 2),
    LAST_SPRITE(-12, -14, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 93, 2)
};

static OAM::Anim::Frame koopaTroopaTurnFrames[] = {
    { koopaTroopaPicture21, 3, 0 },
    { koopaTroopaPicture22, 3, 0 },
    { koopaTroopaPicture23, 3, 0 }
};

static OAM::Anim::Frame koopaTroopaShellFrames[] = {
    { koopaTroopaPicture17, 3, 0 },
    { koopaTroopaPicture18, 3, 0 },
    { koopaTroopaPicture19, 3, 0 },
    { koopaTroopaPicture20, 2, 0 }
};

static OAM::Anim::Frame koopaTroopaFlyTurnFrames[] = {
    { koopaTroopaPicture38, 4, 0 },
    { koopaTroopaPicture39, 5, 0 },
    { koopaTroopaPicture40, 4, 0 },
    { koopaTroopaPicture41, 4, 0 }
};

static OAM::Anim::Frame koopaTroopaDanceFrames[] = {
    { koopaTroopaPicture23, 2, 0 },
    { koopaTroopaPicture22, 2, 0 },
    { koopaTroopaPicture42, 6, 0 },
    { koopaTroopaPicture22, 2, 0 },
    { koopaTroopaPicture23, 2, 0 }
};

static OAM::Anim::Frame koopaTroopaExitShellFrames[] = {
    { koopaTroopaPicture24, 3, 0 },
    { koopaTroopaPicture25, 3, 0 },
    { koopaTroopaPicture26, 3, 0 },
    { koopaTroopaPicture27, 2, 0 },
    { koopaTroopaPicture28, 3, 0 },
    { koopaTroopaPicture29, 6, 0 },
    { koopaTroopaPicture3, 3, 0 }
};

static OAM::Anim::Frame koopaTroopaFlyFrames[] = {
    { koopaTroopaPicture30, 3, 0 },
    { koopaTroopaPicture31, 3, 0 },
    { koopaTroopaPicture32, 3, 0 },
    { koopaTroopaPicture33, 3, 0 },
    { koopaTroopaPicture34, 3, 0 },
    { koopaTroopaPicture35, 3, 0 },
    { koopaTroopaPicture36, 3, 0 },
    { koopaTroopaPicture37, 3, 0 }
};

static OAM::Anim::Frame koopaTroopaWalkFrames[] = {
    { koopaTroopaPicture1, 3, 0 },
    { koopaTroopaPicture2, 3, 0 },
    { koopaTroopaPicture3, 3, 0 },
    { koopaTroopaPicture4, 3, 0 },
    { koopaTroopaPicture5, 3, 0 },
    { koopaTroopaPicture6, 3, 0 },
    { koopaTroopaPicture7, 3, 0 },
    { koopaTroopaPicture8, 3, 0 },
    { koopaTroopaPicture9, 3, 0 },
    { koopaTroopaPicture10, 3, 0 },
    { koopaTroopaPicture11, 3, 0 },
    { koopaTroopaPicture12, 3, 0 },
    { koopaTroopaPicture13, 3, 0 },
    { koopaTroopaPicture14, 3, 0 },
    { koopaTroopaPicture15, 3, 0 },
    { koopaTroopaPicture16, 3, 0 }
};

const OAM::Anim::FrameEntry KoopaTroopa::animations[7] = {
    { koopaTroopaWalkFrames, 16 },
    { koopaTroopaShellFrames, 4 },
    { koopaTroopaTurnFrames, 3 },
    { koopaTroopaExitShellFrames, 7 },
    { koopaTroopaFlyFrames, 8 },
    { koopaTroopaFlyTurnFrames, 4 },
    { koopaTroopaDanceFrames, 5 }
};

GXOamAttr* const KoopaTroopa::pictures[42] = {
    koopaTroopaPicture1, koopaTroopaPicture2, koopaTroopaPicture3, koopaTroopaPicture4, koopaTroopaPicture5,
    koopaTroopaPicture6, koopaTroopaPicture7, koopaTroopaPicture8, koopaTroopaPicture9, koopaTroopaPicture10,
    koopaTroopaPicture11, koopaTroopaPicture12, koopaTroopaPicture13, koopaTroopaPicture14, koopaTroopaPicture15,
    koopaTroopaPicture16, koopaTroopaPicture17, koopaTroopaPicture18, koopaTroopaPicture19, koopaTroopaPicture20,
    koopaTroopaPicture21, koopaTroopaPicture22, koopaTroopaPicture23, koopaTroopaPicture24, koopaTroopaPicture25,
    koopaTroopaPicture26, koopaTroopaPicture27, koopaTroopaPicture28, koopaTroopaPicture29, koopaTroopaPicture30,
    koopaTroopaPicture31, koopaTroopaPicture32, koopaTroopaPicture33, koopaTroopaPicture34, koopaTroopaPicture35,
    koopaTroopaPicture36, koopaTroopaPicture37, koopaTroopaPicture38, koopaTroopaPicture39, koopaTroopaPicture40,
    koopaTroopaPicture41, koopaTroopaPicture42
};
