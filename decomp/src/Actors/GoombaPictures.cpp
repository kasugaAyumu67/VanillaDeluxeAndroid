// ov011
#include "Actors/Goomba.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr goombaPicture17[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 120, 2)
};

static GXOamAttr goombaPicture16[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 112, 2)
};

static GXOamAttr goombaPicture15[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 104, 2)
};

static GXOamAttr goombaPicture14[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_256_COLORS, 96, 2)
};

static GXOamAttr goombaPicture12[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 88, 2)
};

static GXOamAttr goombaPicture11[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 80, 2)
};

static GXOamAttr goombaPicture10[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_256_COLORS, 72, 2)
};

static GXOamAttr goombaPicture9[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_256_COLORS, 64, 2)
};

static GXOamAttr goombaPicture8[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 56, 2)
};

static GXOamAttr goombaPicture7[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 48, 2)
};

static GXOamAttr goombaPicture2[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 2)
};

static GXOamAttr goombaPicture1[] = {
    LAST_SPRITE(-15, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr goombaPicture22[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 161, 2)
};

static GXOamAttr goombaPicture21[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 153, 2)
};

static GXOamAttr goombaPicture20[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 145, 2)
};

static GXOamAttr goombaPicture18[] = {
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 128, 2)
};

static GXOamAttr goombaPicture13[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_256_COLORS, 80, 2)
};

static GXOamAttr goombaPicture6[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 40, 2)
};

static GXOamAttr goombaPicture5[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 32, 2)
};

static GXOamAttr goombaPicture4[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 24, 2)
};

static GXOamAttr goombaPicture3[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 16, 2)
};

static GXOamAttr goombaPicture26[] = {
    LAST_SPRITE(-14, -30, SPRITE_32X32 | SPRITE_256_COLORS, 169, 2)
};

static GXOamAttr goombaPicture25[] = {
    LAST_SPRITE(-15, -30, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 186, 2)
};

static GXOamAttr goombaPicture23[] = {
    LAST_SPRITE(-17, -30, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 169, 2)
};

static GXOamAttr goombaPicture31[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 32, 2),
    LAST_SPRITE(-17, -24, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 210, 2)
};

static GXOamAttr goombaPicture32[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 40, 2),
    LAST_SPRITE(-17, -26, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 214, 2)
};

static GXOamAttr goombaPicture33[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 48, 2),
    LAST_SPRITE(-16, -27, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 218, 2)
};

static GXOamAttr goombaPicture34[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 56, 2),
    LAST_SPRITE(-16, -28, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 222, 2)
};

static GXOamAttr goombaPicture19[] = {
    SPRITE(-25, -13, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_256_COLORS, 136, 2),
    LAST_SPRITE(-17, -29, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 137, 2)
};

static GXOamAttr goombaPicture24[] = {
    SPRITE(13, -22, SPRITE_8X8 | SPRITE_256_COLORS, 177, 2),
    LAST_SPRITE(-19, -30, SPRITE_32X32 | SPRITE_256_COLORS, 178, 2)
};

static GXOamAttr goombaPicture27[] = {
    SPRITE(-15, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 2),
    LAST_SPRITE(-16, -27, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 194, 2)
};

static GXOamAttr goombaPicture28[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 2),
    LAST_SPRITE(-16, -27, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 198, 2)
};

static GXOamAttr goombaPicture29[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 16, 2),
    LAST_SPRITE(-18, -26, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 202, 2)
};

static GXOamAttr goombaPicture30[] = {
    SPRITE(-16, -32, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 24, 2),
    LAST_SPRITE(-17, -26, SPRITE_32X16 | SPRITE_FLIP_H | SPRITE_256_COLORS, 206, 2)
};

GXOamAttr* const Goomba::pictures[] = {
    goombaPicture1, goombaPicture2, goombaPicture3, goombaPicture4, goombaPicture5, goombaPicture6,
    goombaPicture7, goombaPicture8, goombaPicture9, goombaPicture10, goombaPicture11, goombaPicture12,
    goombaPicture13, goombaPicture14, goombaPicture15, goombaPicture16, goombaPicture17, goombaPicture18,
    goombaPicture19, goombaPicture20, goombaPicture21, goombaPicture22, goombaPicture23, goombaPicture24,
    goombaPicture25, goombaPicture26, goombaPicture27, goombaPicture28, goombaPicture29, goombaPicture30,
    goombaPicture31, goombaPicture32, goombaPicture33, goombaPicture34
};
