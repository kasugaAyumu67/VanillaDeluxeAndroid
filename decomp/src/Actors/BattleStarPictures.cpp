// ov052
#include "Actors/BattleStar.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr battleStarPicture[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 7)
};

GXOamAttr* const BattleStar::pictures[PICTURE_COUNT] = { battleStarPicture };
