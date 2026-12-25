// ov052
#include "Game/StageHUD.hpp"
#include "Graphics/SpriteList.hpp"

GXOamAttr BattlePictures::fireFlower[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 118, 10)
};

GXOamAttr BattlePictures::miniMushroom[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 310, 12)
};

GXOamAttr BattlePictures::star[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 22, 5)
};

GXOamAttr BattlePictures::superMushroom[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 54, 9)
};

GXOamAttr BattlePictures::megaMushroom[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 246, 13)
};

GXOamAttr BattlePictures::blueShell[] = {
    LAST_SPRITE(-32, -32, SPRITE_64X64, 182, 11)
};

GXOamAttr BattlePictures::noItem[] = {
    SPRITE(-24, -4, SPRITE_32X8, 326, 6),
    LAST_SPRITE(8, -4, SPRITE_16X8, 330, 6)
};

GXOamAttr BattlePictures::frame[] = {
    SPRITE(0, 0, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V, 38, 3),
    SPRITE(-32, 0, SPRITE_32X32 | SPRITE_FLIP_V, 38, 3),
    SPRITE(0, -32, SPRITE_32X32 | SPRITE_FLIP_H, 38, 3),
    LAST_SPRITE(-32, -32, SPRITE_32X32, 38, 3)
};

GXOamAttr BattlePictures::touch[] = {
    SPRITE(-8, 8, SPRITE_16X8, 332, 6),
    SPRITE(-40, -8, SPRITE_32X16, 334, 6),
    SPRITE(-8, -8, SPRITE_32X16, 342, 6),
    LAST_SPRITE(24, -8, SPRITE_16X16, 350, 6)
};

GXOamAttr BattlePictures::luigiHead[] = {
    SPRITE(-12, 0, SPRITE_16X16, 13, 7),
    SPRITE(4, 0, SPRITE_8X16, 17, 7),
    SPRITE(-12, 16, SPRITE_16X8, 19, 7),
    SPRITE(4, 16, SPRITE_8X8, 21, 7),
    LAST_SPRITE(-8, -16, SPRITE_16X16 | SPRITE_FLIP_V, 0, 1)
};

GXOamAttr BattlePictures::marioHead[] = {
    SPRITE(-8, 0, SPRITE_16X16, 0, 1),
    SPRITE(-12, -24, SPRITE_16X16, 4, 7),
    SPRITE(4, -24, SPRITE_8X16, 8, 7),
    SPRITE(-12, -8, SPRITE_16X8, 10, 7),
    LAST_SPRITE(4, -8, SPRITE_8X8, 12, 7)
};

GXOamAttr BattlePictures::button[] = {
    SPRITE(-48, -8, SPRITE_32X16, 354, 5),
    SPRITE(-16, -8, SPRITE_32X16, 362, 5),
    SPRITE(16, -8, SPRITE_32X16, 370, 5),
    SPRITE(-47, -7, SPRITE_32X16, 354, 5),
    SPRITE(-15, -7, SPRITE_32X16, 362, 5),
    SPRITE(17, -7, SPRITE_32X16, 370, 5),
    SPRITE(96, -16, SPRITE_8X32, 378, 5),
    SPRITE(64, -16, SPRITE_32X32, 382, 5),
    SPRITE(32, -16, SPRITE_32X32, 398, 5),
    SPRITE(0, -16, SPRITE_32X32, 398, 5),
    SPRITE(-32, -16, SPRITE_32X32, 398, 5),
    SPRITE(-64, -16, SPRITE_32X32, 398, 5),
    LAST_SPRITE(-96, -16, SPRITE_32X32, 414, 5)
};
