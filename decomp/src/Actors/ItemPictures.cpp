// ov011
#include "Actors/EventBlock.hpp"
#include "Actors/Item.hpp"
#include "Game/MegaMeter.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr prizePicture4[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 56, 5),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 8, 5)
};

static GXOamAttr prizePicture5[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 64, 5),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 8, 5)
};

static GXOamAttr cardPicture1[] = {
    SPRITE(-16, -18, SPRITE_32X32 | SPRITE_256_COLORS, 0, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr cardPicture3[] = {
    SPRITE(-15, -9, SPRITE_32X16 | SPRITE_256_COLORS, 17, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr cardPicture4[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 21, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 8, 0)
};

static GXOamAttr prizePicture1[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 5),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 8, 5)
};

static GXOamAttr prizePicture2[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 40, 5),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 8, 5)
};

static GXOamAttr prizePicture3[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 48, 5),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 8, 5)
};

static GXOamAttr cardPicture2[] = {
    SPRITE(-8, 6, SPRITE_16X8 | SPRITE_256_COLORS, 16, 0),
    SPRITE(-16, -18, SPRITE_32X32 | SPRITE_256_COLORS, 0, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr prizePicture6[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 5)
};

static GXOamAttr prizePicture7[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 40, 5)
};

static GXOamAttr prizePicture8[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 48, 5)
};

static GXOamAttr prizePicture9[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 56, 5)
};

static GXOamAttr prizePicture10[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 64, 5)
};

static GXOamAttr prizePicture11[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 72, 5)
};

static GXOamAttr prizePicture12[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 104, 5)
};

static GXOamAttr prizePicture13[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 136, 5)
};

static GXOamAttr prizePicture14[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 168, 5)
};

static GXOamAttr prizePicture15[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 200, 5)
};

static GXOamAttr prizePicture16[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 232, 5)
};

static GXOamAttr prizePicture17[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 264, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 272, 6)
};

static GXOamAttr prizePicture18[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 304, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 272, 6)
};

static GXOamAttr prizePicture19[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 312, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 272, 6)
};

static GXOamAttr prizePicture20[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 320, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 272, 6)
};

static GXOamAttr prizePicture21[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 328, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 272, 6)
};

static GXOamAttr prizePicture22[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 264, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 336, 6)
};

static GXOamAttr prizePicture23[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 304, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 336, 6)
};

static GXOamAttr prizePicture24[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 312, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 336, 6)
};

static GXOamAttr prizePicture25[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 320, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 336, 6)
};

static GXOamAttr prizePicture26[] = {
    SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 328, 6),
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 336, 6)
};

static GXOamAttr prizePicture27[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64 | SPRITE_256_COLORS, 368, 6)
};

static GXOamAttr prizePicture28[] = {
    SPRITE(7, -8, SPRITE_16X16 | SPRITE_256_COLORS, 400, 6),
    SPRITE(-2, -8, SPRITE_16X16 | SPRITE_256_COLORS, 402, 6),
    LAST_SPRITE(-20, -8, SPRITE_16X16 | SPRITE_256_COLORS, 404, 6)
};

static GXOamAttr prizePicture29[] = {
    SPRITE(7, -8, SPRITE_16X16 | SPRITE_256_COLORS, 400, 6),
    SPRITE(-1, -8, SPRITE_16X16 | SPRITE_256_COLORS, 406, 6),
    LAST_SPRITE(-20, -8, SPRITE_16X16 | SPRITE_256_COLORS, 404, 6)
};

GXOamAttr* const Item::cardPictures[4] = { cardPicture1, cardPicture2, cardPicture3, cardPicture4 };
GXOamAttr* const Item::prizePictures[] = {
    prizePicture1, prizePicture2, prizePicture3, prizePicture4, prizePicture5,
    prizePicture6, prizePicture7, prizePicture8, prizePicture9, prizePicture10,
    prizePicture11, prizePicture12, prizePicture13, prizePicture14, prizePicture15,
    prizePicture16, prizePicture17, prizePicture18, prizePicture19, prizePicture20,
    prizePicture21, prizePicture22, prizePicture23, prizePicture24, prizePicture25,
    prizePicture26, prizePicture27, prizePicture28, prizePicture29
};

static GXOamAttr itemPicture4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 12, 1)
};

static GXOamAttr itemPicture3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 10, 1)
};

static GXOamAttr itemPicture2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 1)
};

static GXOamAttr itemPicture1[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr itemPicture5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 14, 0)
};

static GXOamAttr itemPicture21[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 28, 1)
};

static GXOamAttr itemPicture20[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

static GXOamAttr itemPicture19[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 26, 0)
};

static GXOamAttr itemPicture18[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 26, 0)
};

static GXOamAttr itemPicture17[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 26, 0)
};

static GXOamAttr itemPicture16[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 26, 0)
};

// The 1-Up: what a full part of Mega Mario's meter becomes, too.
#ifdef NSMB_PC
#define fullPart itemPicture15          // (as it was when config/pc_layout.txt was made: save states fit)
static GXOamAttr fullPart[] = {
#else
using MegaMeterPictures::fullPart;
GXOamAttr MegaMeterPictures::fullPart[] = {
#endif
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 1)
};

static GXOamAttr itemPicture14[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

static GXOamAttr itemPicture13[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

static GXOamAttr itemPicture12[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

static GXOamAttr itemPicture11[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 24, 1)
};

static GXOamAttr itemPicture10[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 22, 1)
};

static GXOamAttr itemPicture9[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 20, 1)
};

static GXOamAttr itemPicture8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 18, 0)
};

static GXOamAttr itemPicture7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

static GXOamAttr itemPicture6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 16, 15)
};

GXOamAttr* const Item::pictures[] = {
    itemPicture1, itemPicture2, itemPicture3, itemPicture4, itemPicture5, itemPicture6, itemPicture7,
    itemPicture8, itemPicture9, itemPicture10, itemPicture11, itemPicture12, itemPicture13, itemPicture14,
    fullPart, itemPicture16, itemPicture17, itemPicture18, itemPicture19, itemPicture20, itemPicture21
};

// The pictures of what the level is made of, for those that move.
static GXOamAttr tileSprite16[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 42, 0)
};

static GXOamAttr tileSprite20[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 50, 0)
};

static GXOamAttr tileSprite4[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 0)
};

static GXOamAttr tileSprite6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 10, 0)
};

static GXOamAttr tileSprite5[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 8, 0)
};

static GXOamAttr tileSprite11[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 32, 0)
};

static GXOamAttr tileSprite22[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 54, 1)
};

static GXOamAttr tileSprite8[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 14, 1)
};

static GXOamAttr tileSprite15[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 40, 1)
};

static GXOamAttr tileSprite1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr tileSprite10[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 24, 1)
};

static GXOamAttr tileSprite2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 0)
};

static GXOamAttr tileSprite14[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 38, 0)
};

static GXOamAttr tileSprite19[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 48, 0)
};

static GXOamAttr tileSprite13[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 36, 0)
};

static GXOamAttr tileSprite18[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 46, 0)
};

static GXOamAttr tileSprite17[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 44, 0)
};

static GXOamAttr tileSprite23[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 62, 1)
};

static GXOamAttr tileSprite12[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 34, 0)
};

static GXOamAttr tileSprite21[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 52, 0)
};

static GXOamAttr tileSprite7[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 12, 0)
};

static GXOamAttr tileSprite3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 4, 0)
};

static GXOamAttr tileSprite9[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 16, 1)
};

GXOamAttr* Stage::anmTilesOamTable[] = {
    tileSprite1, tileSprite2, tileSprite3, tileSprite4, tileSprite5, tileSprite6, tileSprite7, tileSprite8,
    tileSprite9, tileSprite10, tileSprite11, tileSprite12, tileSprite13, tileSprite14, tileSprite15, tileSprite16,
    tileSprite17, tileSprite18, tileSprite19, tileSprite20, tileSprite21, tileSprite22, tileSprite23
};
