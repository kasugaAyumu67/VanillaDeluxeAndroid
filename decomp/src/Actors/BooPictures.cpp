// ov054
#include "Actors/Boo.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr booPicture4[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 24, 3)
};

static GXOamAttr booPicture2[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 3)
};

static GXOamAttr booPicture7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 32, 3)
};

static GXOamAttr booPicture5[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 32, 3)
};

static GXOamAttr booPicture6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 40, 3)
};

static GXOamAttr booPicture3[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 16, 3)
};

static GXOamAttr booPicture1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 0, 3)
};

GXOamAttr* const Boo::pictures[7] = { booPicture1, booPicture2, booPicture3, booPicture4, booPicture5, booPicture6, booPicture7 };
