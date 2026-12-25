// ov054
#include "Game/StageIntroScene.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr introPipe[] = {
    SPRITE(-9, -9, SPRITE_16X16, 21, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 21, 0)
};

GXOamAttr* StageIntroPictures::all[32] = {
    StageIntroPictures::zero, StageIntroPictures::one, StageIntroPictures::two, StageIntroPictures::three,
    StageIntroPictures::four, StageIntroPictures::five, StageIntroPictures::six, StageIntroPictures::seven,
    StageIntroPictures::eight, StageIntroPictures::nine, StageIntroPictures::tower2, StageIntroPictures::nodeOne,
    StageIntroPictures::nodeTwo, StageIntroPictures::nodeThree, StageIntroPictures::nodeFour,
    StageIntroPictures::nodeFive, StageIntroPictures::nodeSix, StageIntroPictures::nodeSeven,
    StageIntroPictures::nodeEight, StageIntroPictures::castle, introPipe, StageIntroPictures::unknownNode,
    StageIntroPictures::ghostHouse, StageIntroPictures::warpCannon, StageIntroPictures::tower,
    StageIntroPictures::fortress, StageIntroScene::worldPicture, StageIntroScene::marioLivesPicture,
    StageIntroScene::luigiLivesPicture, StageIntroPictures::letterA, StageIntroPictures::letterB,
    StageIntroPictures::letterC
};

GXOamAttr StageIntroPictures::nine[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 9, 0)
};

GXOamAttr StageIntroPictures::one[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 1, 0)
};

GXOamAttr StageIntroPictures::six[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 6, 0)
};

GXOamAttr StageIntroPictures::three[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 3, 0)
};

GXOamAttr StageIntroPictures::four[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 4, 0)
};

GXOamAttr StageIntroPictures::two[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 2, 0)
};

GXOamAttr StageIntroPictures::five[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 5, 0)
};

GXOamAttr StageIntroPictures::eight[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 8, 0)
};

GXOamAttr StageIntroPictures::seven[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 7, 0)
};

GXOamAttr StageIntroPictures::zero[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16, 0, 0)
};

GXOamAttr StageIntroPictures::unknownNode[] = {
    SPRITE(-9, -9, SPRITE_16X16, 22, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 22, 1)
};

GXOamAttr StageIntroPictures::ghostHouse[] = {
    SPRITE(-9, -9, SPRITE_16X16, 23, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 23, 1)
};

GXOamAttr StageIntroPictures::letterA[] = {
    SPRITE(-9, -9, SPRITE_16X16, 50, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 50, 1)
};

GXOamAttr StageIntroPictures::letterB[] = {
    SPRITE(-9, -9, SPRITE_16X16, 51, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 51, 1)
};

GXOamAttr StageIntroPictures::nodeOne[] = {
    SPRITE(-9, -9, SPRITE_16X16, 12, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 12, 1)
};

GXOamAttr StageIntroPictures::nodeTwo[] = {
    SPRITE(-9, -9, SPRITE_16X16, 13, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 13, 1)
};

GXOamAttr StageIntroPictures::tower[] = {
    SPRITE(-9, -9, SPRITE_16X16, 11, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 11, 0)
};

GXOamAttr StageIntroPictures::nodeThree[] = {
    SPRITE(-9, -9, SPRITE_16X16, 14, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 14, 1)
};

GXOamAttr StageIntroPictures::nodeFour[] = {
    SPRITE(-9, -9, SPRITE_16X16, 15, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 15, 1)
};

GXOamAttr StageIntroPictures::fortress[] = {
    SPRITE(-9, -9, SPRITE_16X16, 25, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 25, 1)
};

GXOamAttr StageIntroPictures::nodeFive[] = {
    SPRITE(-9, -9, SPRITE_16X16, 16, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 16, 1)
};

GXOamAttr StageIntroPictures::warpCannon[] = {
    SPRITE(-9, -9, SPRITE_16X16, 24, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 24, 1)
};

GXOamAttr StageIntroPictures::nodeSix[] = {
    SPRITE(-9, -9, SPRITE_16X16, 17, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 17, 1)
};

GXOamAttr StageIntroPictures::letterC[] = {
    SPRITE(-9, -9, SPRITE_16X16, 52, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 52, 1)
};

GXOamAttr StageIntroPictures::nodeSeven[] = {
    SPRITE(-9, -9, SPRITE_16X16, 18, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 18, 1)
};

GXOamAttr StageIntroPictures::nodeEight[] = {
    SPRITE(-9, -9, SPRITE_16X16, 19, 1),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 19, 1)
};

GXOamAttr StageIntroPictures::castle[] = {
    SPRITE(-9, -9, SPRITE_16X16, 20, 3),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 1)
};

GXOamAttr StageIntroPictures::tower2[] = {
    SPRITE(5, -9, SPRITE_8X16, 10, 0),
    SPRITE(6, -8, SPRITE_8X16, 10, 0),
    SPRITE(-9, -9, SPRITE_16X16, 11, 0),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 11, 0)
};
