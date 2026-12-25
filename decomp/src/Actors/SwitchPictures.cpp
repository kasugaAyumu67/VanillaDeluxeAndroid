// ov054
#include "Actors/Switch.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr switchPicture4[] = {
    LAST_SPRITE(-8, -32, SPRITE_16X32 | SPRITE_256_COLORS, 7, 4)
};

static GXOamAttr switchPicture12[] = {
    LAST_SPRITE(-16, -8, SPRITE_32X8 | SPRITE_256_COLORS, 33, 4)
};

static GXOamAttr switchPicture1[] = {
    LAST_SPRITE(-8, -32, SPRITE_16X32 | SPRITE_256_COLORS, 0, 4)
};

static GXOamAttr switchPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X8 | SPRITE_256_COLORS, 6, 4)
};

static GXOamAttr switchPicture7[] = {
    LAST_SPRITE(-8, -32, SPRITE_16X32 | SPRITE_256_COLORS, 14, 4)
};

static GXOamAttr switchPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X8 | SPRITE_256_COLORS, 13, 4)
};

static GXOamAttr switchPicture9[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X8 | SPRITE_256_COLORS, 20, 4)
};

static GXOamAttr switchPicture10[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X32 | SPRITE_256_COLORS, 21, 4)
};

static GXOamAttr switchPicture11[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X16 | SPRITE_256_COLORS, 29, 4)
};

static GXOamAttr switchPicture2[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_256_COLORS, 4, 4)
};

static GXOamAttr switchPicture8[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_256_COLORS, 18, 4)
};

static GXOamAttr switchPicture5[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_256_COLORS, 11, 4)
};

GXOamAttr* Switch::pictures[12] = {
    switchPicture1, switchPicture2, switchPicture3, switchPicture4, switchPicture5, switchPicture6,
    switchPicture7, switchPicture8, switchPicture9, switchPicture10, switchPicture11, switchPicture12
};
