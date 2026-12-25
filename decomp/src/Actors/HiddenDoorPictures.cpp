// ov054
#include "Actors/HiddenDoor.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr hiddenDoorPicture[] = {
    SPRITE(-16, -48, SPRITE_32X32 | SPRITE_256_COLORS, 0, 1),
    LAST_SPRITE(-16, -16, SPRITE_32X16 | SPRITE_256_COLORS, 8, 1)
};

GXOamAttr* HiddenDoor::picture = hiddenDoorPicture;
