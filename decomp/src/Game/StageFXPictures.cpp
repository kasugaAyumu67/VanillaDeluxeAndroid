// ov054
#include "Game/StageFX.hpp"
#include "Graphics/SpriteList.hpp"

GXOamAttr MessagePictures::clear[] = {
    SPRITE(-112, -16, SPRITE_64X32, 0, 0),
    SPRITE(-48, -16, SPRITE_64X32, 8, 0),
    SPRITE(16, -16, SPRITE_64X32, 16, 0),
    LAST_SPRITE(80, -16, SPRITE_32X32, 24, 0)
};

GXOamAttr MessagePictures::timeUp[] = {
    SPRITE(-112, -16, SPRITE_64X32, 0, 4),
    SPRITE(-48, -16, SPRITE_64X32, 8, 4),
    SPRITE(16, -16, SPRITE_64X32, 16, 4),
    LAST_SPRITE(80, -16, SPRITE_32X32, 24, 4)
};
