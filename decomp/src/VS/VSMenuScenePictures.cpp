// ov052
#include "Graphics/SpriteList.hpp"
#include "VS/VSMenuScene.hpp"

GXOamAttr VSMenuScene::marioLivesLabel[] = {
    LAST_SPRITE(-32, -16, SPRITE_64X32, 324, 0)
};

GXOamAttr VSMenuScene::winsLabel[] = {
    LAST_SPRITE(-32, -16, SPRITE_64X32, 260, 0)
};

GXOamAttr VSMenuScene::rightArrow[] = {
    LAST_SPRITE(-8, -16, SPRITE_16X32, 24, 0)
};

GXOamAttr VSMenuScene::luigiLivesLabel[] = {
    LAST_SPRITE(-32, -16, SPRITE_64X32, 356, 0)
};

GXOamAttr VSMenuScene::backButton[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 0, 0)
};

GXOamAttr VSMenuScene::round1[] = {
    SPRITE(-9, -9, SPRITE_16X16, 248, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 248, 0)
};

GXOamAttr VSMenuScene::round2[] = {
    SPRITE(-9, -9, SPRITE_16X16, 252, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 252, 0)
};

GXOamAttr VSMenuScene::round4[] = {
    SPRITE(-9, -9, SPRITE_16X16, 472, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 472, 0)
};

GXOamAttr VSMenuScene::lives3[] = {
    SPRITE(-9, -9, SPRITE_16X16, 256, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 256, 0)
};

GXOamAttr VSMenuScene::lives5[] = {
    SPRITE(-9, -9, SPRITE_16X16, 316, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 316, 0)
};

GXOamAttr VSMenuScene::wins2[] = {
    SPRITE(-9, -9, SPRITE_16X16, 252, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 252, 0)
};

GXOamAttr VSMenuScene::round5[] = {
    SPRITE(-9, -9, SPRITE_16X16, 316, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 316, 0)
};

GXOamAttr VSMenuScene::wins3[] = {
    SPRITE(-9, -9, SPRITE_16X16, 256, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 256, 0)
};

GXOamAttr VSMenuScene::starsLabel[] = {
    SPRITE(-24, -16, SPRITE_32X32, 292, 0),
    LAST_SPRITE(8, -16, SPRITE_16X32, 308, 0)
};

GXOamAttr VSMenuScene::courseLabel[] = {
    SPRITE(-32, -8, SPRITE_32X16, 412, 0),
    LAST_SPRITE(0, -8, SPRITE_32X16, 420, 0)
};

GXOamAttr VSMenuScene::wins1[] = {
    SPRITE(-9, -9, SPRITE_16X16, 248, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 248, 0)
};

GXOamAttr VSMenuScene::stars3[] = {
    SPRITE(-9, -9, SPRITE_16X16, 256, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 256, 0)
};

GXOamAttr VSMenuScene::round3[] = {
    SPRITE(-9, -9, SPRITE_16X16, 256, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 256, 0)
};

GXOamAttr VSMenuScene::stars5[] = {
    SPRITE(-9, -9, SPRITE_16X16, 316, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 316, 0)
};

GXOamAttr VSMenuScene::leftArrow[] = {
    SPRITE(-8, 0, SPRITE_16X16, 16, 0),
    LAST_SPRITE(-8, -16, SPRITE_16X16, 20, 0)
};

GXOamAttr VSMenuScene::stars10[] = {
    SPRITE(-3, -9, SPRITE_16X16, 320, 0),
    SPRITE(-14, -9, SPRITE_16X16, 248, 0),
    SPRITE(-2, -8, SPRITE_16X16, 320, 0),
    LAST_SPRITE(-13, -8, SPRITE_16X16, 248, 0)
};

GXOamAttr VSMenuScene::pipePicture[] = {
    SPRITE(-24, -24, SPRITE_32X32, 144, 9),
    SPRITE(8, -24, SPRITE_16X32, 160, 9),
    SPRITE(-24, 8, SPRITE_32X16, 168, 9),
    LAST_SPRITE(8, 8, SPRITE_16X16, 176, 9)
};

GXOamAttr VSMenuScene::fortPicture[] = {
    SPRITE(-24, -24, SPRITE_32X32, 180, 11),
    SPRITE(8, -24, SPRITE_16X32, 196, 11),
    SPRITE(-24, 8, SPRITE_32X16, 204, 11),
    LAST_SPRITE(8, 8, SPRITE_16X16, 212, 11)
};

GXOamAttr VSMenuScene::okLabel[] = {
    SPRITE(-25, -9, SPRITE_32X16, 216, 0),
    SPRITE(7, -9, SPRITE_16X16, 224, 0),
    SPRITE(-24, -8, SPRITE_32X16, 216, 0),
    LAST_SPRITE(8, -8, SPRITE_16X16, 224, 0)
};

GXOamAttr VSMenuScene::icePicture[] = {
    SPRITE(-24, -24, SPRITE_32X32, 108, 7),
    SPRITE(8, -24, SPRITE_16X32, 124, 7),
    SPRITE(-24, 8, SPRITE_32X16, 132, 7),
    LAST_SPRITE(8, 8, SPRITE_16X16, 140, 7)
};

GXOamAttr VSMenuScene::basementPicture[] = {
    SPRITE(-24, -24, SPRITE_32X32, 72, 5),
    SPRITE(8, -24, SPRITE_16X32, 88, 5),
    SPRITE(-24, 8, SPRITE_32X16, 96, 5),
    LAST_SPRITE(8, 8, SPRITE_16X16, 104, 5)
};

GXOamAttr VSMenuScene::fieldPicture[] = {
    SPRITE(-24, -24, SPRITE_32X32, 36, 3),
    SPRITE(8, -24, SPRITE_16X32, 52, 3),
    SPRITE(-24, 8, SPRITE_32X16, 60, 3),
    LAST_SPRITE(8, 8, SPRITE_16X16, 68, 3)
};

GXOamAttr VSMenuScene::chooseChoice[] = {
    SPRITE(-49, -9, SPRITE_32X16, 448, 0),
    SPRITE(-17, -9, SPRITE_32X16, 456, 0),
    SPRITE(15, -9, SPRITE_32X16, 464, 0),
    SPRITE(-48, -8, SPRITE_32X16, 448, 0),
    SPRITE(-16, -8, SPRITE_32X16, 456, 0),
    LAST_SPRITE(16, -8, SPRITE_32X16, 464, 0)
};

GXOamAttr VSMenuScene::roundLabel[] = {
    SPRITE(-41, -9, SPRITE_32X16, 228, 0),
    SPRITE(-9, -9, SPRITE_32X16, 236, 0),
    SPRITE(23, -9, SPRITE_16X16, 244, 0),
    SPRITE(-40, -8, SPRITE_32X16, 228, 0),
    SPRITE(-8, -8, SPRITE_32X16, 236, 0),
    LAST_SPRITE(24, -8, SPRITE_16X16, 244, 0)
};

GXOamAttr VSMenuScene::endlessChoice[] = {
    SPRITE(-49, -9, SPRITE_32X16, 388, 0),
    SPRITE(-17, -9, SPRITE_32X16, 396, 0),
    SPRITE(15, -9, SPRITE_32X16, 404, 0),
    SPRITE(-48, -8, SPRITE_32X16, 388, 0),
    SPRITE(-16, -8, SPRITE_32X16, 396, 0),
    LAST_SPRITE(16, -8, SPRITE_32X16, 404, 0)
};

GXOamAttr VSMenuScene::randomChoice[] = {
    SPRITE(-41, -9, SPRITE_32X16, 428, 0),
    SPRITE(-9, -9, SPRITE_32X16, 436, 0),
    SPRITE(23, -9, SPRITE_16X16, 444, 0),
    SPRITE(-40, -8, SPRITE_32X16, 428, 0),
    SPRITE(-8, -8, SPRITE_32X16, 436, 0),
    LAST_SPRITE(24, -8, SPRITE_16X16, 444, 0)
};
