// ov054
#include "Game/StageIntroScene.hpp"
#include "Graphics/SpriteList.hpp"

GXOamAttr StageIntroScene::marioLivesPicture[] = {
    SPRITE(22, -8, SPRITE_8X16, 9, 0),
    SPRITE(13, -8, SPRITE_8X16, 9, 0),
    SPRITE(-6, -8, SPRITE_16X16, 41, 0),
    SPRITE(-30, -12, SPRITE_16X16, 42, 2),
    SPRITE(-14, -12, SPRITE_8X16, 43, 2),
    SPRITE(-30, 4, SPRITE_16X8, 44, 2),
    LAST_SPRITE(-14, 4, SPRITE_8X8, 45, 2)
};

GXOamAttr StageIntroScene::luigiLivesPicture[] = {
    SPRITE(22, -8, SPRITE_8X16, 9, 0),
    SPRITE(13, -8, SPRITE_8X16, 9, 0),
    SPRITE(-6, -8, SPRITE_16X16, 41, 0),
    SPRITE(-30, -12, SPRITE_16X16, 46, 2),
    SPRITE(-14, -12, SPRITE_8X16, 47, 2),
    SPRITE(-30, 4, SPRITE_16X8, 48, 2),
    LAST_SPRITE(-14, 4, SPRITE_8X8, 49, 2)
};

GXOamAttr StageIntroScene::worldPicture[] = {
    SPRITE(16, -9, SPRITE_16X16, 26, 0),
    SPRITE(-69, -9, SPRITE_32X16, 27, 0),
    SPRITE(-37, -9, SPRITE_32X16, 29, 0),
    SPRITE(17, -8, SPRITE_16X16, 26, 1),
    SPRITE(-68, -8, SPRITE_32X16, 27, 1),
    SPRITE(-36, -8, SPRITE_32X16, 29, 1),
    SPRITE(-80, -8, SPRITE_32X16, 31, 0),
    SPRITE(-48, -8, SPRITE_32X16, 33, 0),
    SPRITE(-16, -8, SPRITE_32X16, 35, 0),
    SPRITE(16, -8, SPRITE_32X16, 37, 0),
    LAST_SPRITE(48, -8, SPRITE_32X16, 39, 0)
};
