// ov054
#include "Actors/ToadHouseBlock.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr cardBlockPicture1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr cardBlockPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 0)
};

static GXOamAttr cardBlockPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr cardBlockPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr cardBlockPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 0)
};

GXOamAttr* const ToadHouseBlock::cardPictures[5] = {
    cardBlockPicture1, cardBlockPicture2, cardBlockPicture3, cardBlockPicture4, cardBlockPicture5
};
