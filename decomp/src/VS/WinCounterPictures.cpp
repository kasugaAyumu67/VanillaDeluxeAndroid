// ov052
#include "Graphics/SpriteList.hpp"
#include "VS/VSStatus.hpp"

GXOamAttr VSStatus::WinCounter::luigiCoin[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 58, 6)
};

GXOamAttr VSStatus::WinCounter::marioCoin[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 54, 6)
};

GXOamAttr VSStatus::WinCounter::luigiName[] = {
    SPRITE(-32, -8, SPRITE_32X16, 18, 0),
    SPRITE(0, -8, SPRITE_32X16, 20, 0),
    SPRITE(-31, -7, SPRITE_32X16, 18, 0),
    LAST_SPRITE(1, -7, SPRITE_32X16, 20, 0)
};

GXOamAttr VSStatus::WinCounter::marioName[] = {
    SPRITE(-32, -8, SPRITE_32X16, 14, 0),
    SPRITE(0, -8, SPRITE_32X16, 16, 0),
    SPRITE(-31, -7, SPRITE_32X16, 14, 0),
    LAST_SPRITE(1, -7, SPRITE_32X16, 16, 0)
};

GXOamAttr VSStatus::WinCounter::luigiPanel[] = {
    SPRITE(15, -33, SPRITE_32X64, 25, 3),
    SPRITE(-17, -33, SPRITE_32X64, 33, 3),
    SPRITE(-49, -33, SPRITE_32X64, 41, 3),
    SPRITE(41, 1, SPRITE_8X32, 49, 2),
    SPRITE(41, -31, SPRITE_8X32, 50, 2),
    SPRITE(17, 25, SPRITE_32X8, 51, 2),
    SPRITE(-15, 25, SPRITE_32X8, 52, 2),
    LAST_SPRITE(-47, 25, SPRITE_32X8, 53, 2)
};

GXOamAttr VSStatus::WinCounter::marioPanel[] = {
    SPRITE(15, -33, SPRITE_32X64, 25, 2),
    SPRITE(-17, -33, SPRITE_32X64, 33, 2),
    SPRITE(-49, -33, SPRITE_32X64, 41, 2),
    SPRITE(41, 1, SPRITE_8X32, 49, 2),
    SPRITE(41, -31, SPRITE_8X32, 50, 2),
    SPRITE(17, 25, SPRITE_32X8, 51, 2),
    SPRITE(-15, 25, SPRITE_32X8, 52, 2),
    LAST_SPRITE(-47, 25, SPRITE_32X8, 53, 2)
};
