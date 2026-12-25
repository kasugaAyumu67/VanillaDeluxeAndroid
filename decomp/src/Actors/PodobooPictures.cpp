// ov054
#include "Actors/Podoboo.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr podobooPicture11[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 2)
};

static GXOamAttr podobooPicture9[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 2)
};

static GXOamAttr podobooPicture10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 2)
};

static GXOamAttr podobooPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr podobooPicture7[] = {
    LAST_SPRITE(-7, -9, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture6[] = {
    LAST_SPRITE(-9, -9, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture5[] = {
    LAST_SPRITE(-6, -7, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture4[] = {
    LAST_SPRITE(-7, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture3[] = {
    LAST_SPRITE(-10, -7, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture2[] = {
    LAST_SPRITE(-9, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr podobooPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

GXOamAttr* const Podoboo::pictures[11] = {
    podobooPicture1, podobooPicture2, podobooPicture3, podobooPicture4, podobooPicture5, podobooPicture6,
    podobooPicture7, podobooPicture8, podobooPicture9, podobooPicture10, podobooPicture11
};
