// ov011
#include "Game/Fireball.hpp"
#include "Graphics/SpriteList.hpp"

static GXOamAttr fireballPicture3[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16 | SPRITE_256_COLORS, 4, 2)
};

static GXOamAttr fireballPicture8[] = {
    LAST_SPRITE(-4, -2, SPRITE_8X8 | SPRITE_256_COLORS, 11, 2)
};

static GXOamAttr fireballPicture7[] = {
    LAST_SPRITE(-4, -3, SPRITE_8X8 | SPRITE_256_COLORS, 10, 2)
};

static GXOamAttr fireballPicture6[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8 | SPRITE_256_COLORS, 9, 2)
};

static GXOamAttr fireballPicture5[] = {
    LAST_SPRITE(-4, -4, SPRITE_8X8 | SPRITE_256_COLORS, 8, 2)
};

static GXOamAttr fireballPicture4[] = {
    LAST_SPRITE(-10, -8, SPRITE_16X16 | SPRITE_256_COLORS, 6, 2)
};

static GXOamAttr fireballPicture2[] = {
    LAST_SPRITE(-7, -8, SPRITE_16X16 | SPRITE_256_COLORS, 2, 2)
};

static GXOamAttr fireballPicture1[] = {
    LAST_SPRITE(-8, -9, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static OAM::Anim::Frame fireballFlyFrames[] = {
    { fireballPicture1, 3, 0 },
    { fireballPicture2, 3, 0 },
    { fireballPicture3, 3, 0 },
    { fireballPicture4, 3, 0 }
};

static OAM::Anim::Frame fireballTrailFrames[] = {
    { fireballPicture5, 3, 0 },
    { fireballPicture6, 3, 0 },
    { fireballPicture7, 3, 0 },
    { fireballPicture8, 3, 0 }
};

const OAM::Anim::FrameEntry Fireball::animations[2] = { { fireballFlyFrames, 4 }, { fireballTrailFrames, 4 } };

GXOamAttr* const Fireball::pictures[8] = {
    fireballPicture1, fireballPicture2, fireballPicture3, fireballPicture4, fireballPicture5, fireballPicture6,
    fireballPicture7, fireballPicture8
};
