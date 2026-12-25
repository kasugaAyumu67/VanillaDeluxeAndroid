// ov009
#include "Graphics/SpriteFiles.hpp"
#include "Graphics/SpriteList.hpp"
#include "Title/TitlePictures.hpp"

static GXOamAttr wholeLogoTilted[] = {
    SPRITE(-45, -61, SPRITE_64X32, 0, 3),
    SPRITE(19, -61, SPRITE_64X32, 8, 3),
    SPRITE(-45, -29, SPRITE_32X16, 16, 3),
    SPRITE(-13, -29, SPRITE_32X16, 18, 3),
    SPRITE(19, -29, SPRITE_32X16, 20, 3),
    SPRITE(51, -29, SPRITE_32X16, 22, 3),
    SPRITE(-128, -32, SPRITE_64X64, 24, 3),
    SPRITE(-64, -32, SPRITE_64X64, 40, 3),
    SPRITE(0, -32, SPRITE_64X64, 56, 3),
    SPRITE(64, -32, SPRITE_64X64, 72, 3),
    SPRITE(-128, 32, SPRITE_32X8, 88, 3),
    SPRITE(-96, 32, SPRITE_32X8, 89, 3),
    SPRITE(-64, 32, SPRITE_32X8, 90, 3),
    SPRITE(-32, 32, SPRITE_32X8, 91, 3),
    SPRITE(0, 32, SPRITE_32X8, 92, 3),
    SPRITE(32, 32, SPRITE_32X8, 93, 3),
    SPRITE(64, 32, SPRITE_32X8, 94, 3),
    LAST_SPRITE(96, 32, SPRITE_32X8, 95, 3)
};

static GXOamAttr titleUnusedMark[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 179, 0)
};

static GXOamAttr wholeLogo[] = {
    SPRITE(112, -8, SPRITE_32X32, 98, 2),
    SPRITE(-104, -72, SPRITE_64X64, 102, 2),
    SPRITE(-40, -72, SPRITE_64X64, 118, 2),
    SPRITE(24, -72, SPRITE_64X64, 134, 2),
    SPRITE(88, -40, SPRITE_16X32, 150, 2),
    SPRITE(-104, -8, SPRITE_64X32, 152, 2),
    SPRITE(-40, -8, SPRITE_64X32, 160, 2),
    SPRITE(24, -8, SPRITE_64X32, 168, 2),
    SPRITE(88, -8, SPRITE_16X32, 176, 2),
    SPRITE(104, -8, SPRITE_8X32, 178, 2),
    SPRITE(-92, -86, SPRITE_64X64, 0, 1),
    SPRITE(-28, -86, SPRITE_8X32, 16, 1),
    SPRITE(-28, -54, SPRITE_8X32, 17, 1),
    SPRITE(-97, -36, SPRITE_64X64, 31, 0),
    SPRITE(-33, -36, SPRITE_64X64, 47, 0),
    SPRITE(31, -36, SPRITE_64X64, 63, 0),
    LAST_SPRITE(95, -36, SPRITE_32X64, 79, 0)
};

GXOamAttr* SpriteFiles::titleLogoTiltedPictures[3] = {
    TitlePictures::superTiltedPicture, TitlePictures::marioBrosTiltedPicture, wholeLogoTilted
};

OAM::File SpriteFiles::titleLogo[] = { { 0x7A2, SpriteFiles::titleLogoPictures, 8, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };

OAM::File SpriteFiles::titleLogoTilted[] = {
    { 0x777, SpriteFiles::titleLogoTiltedPictures, 3, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

GXOamAttr* SpriteFiles::titleLogoPictures[8] = {
    TitlePictures::newPicture, TitlePictures::superPicture, TitlePictures::marioBrosPicture,
    TitlePictures::copyrightPicture, TitlePictures::emptyPicture, TitlePictures::logoPicture, wholeLogo,
    titleUnusedMark
};
