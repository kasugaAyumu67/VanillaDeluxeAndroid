#pragma once

#include "Actors/Lift.hpp"
#include "Actors/MushroomPictures.hpp"
#include "Game/Game.hpp"

// A mushroom that throws players up. Object 0xC2.
class BouncyMushroom : public LiftBase {
public:
    enum Setting {
        SETTING_HEIGHT = 7,                 // in 16 pixels, less 1 1/4
        SETTING_PLACE = 0x30,               // 1 or 2: half a tile to the left or right
        SETTING_LEDGE_RIGHT = 0x100,        // Platform::LEDGE_RIGHT, and 4 pixels shorter there
        SETTING_LEDGE_LEFT = 0x1000
    };

    struct PlayerBounce {
        u8 timer;                           // frames left to press the jump button
        u8 jumps;                           // it was pressed
    };

    RotatingPlatform platform;
    BouncyMushroomPicture picture;
    PlayerBounce bounces[Game::PLAYER_MAX];
    Vec3 pictureOrigin;                     // its middle. The position is its foot
    fx32 bulge;
    fx32 swing;                             // how far the bulge goes
    u16 swingAngle;

    BouncyMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~BouncyMushroom() {}
    virtual bool updateMain();

    void bouncePlayers();
    void updateBulge();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(BouncyMushroom, 0x600);
