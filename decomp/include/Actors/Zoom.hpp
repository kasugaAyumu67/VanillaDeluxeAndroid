#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"

// Changes the camera's zoom when a player walks past it: one zoom for each side. Object 0x31.
class Zoom : public StageEntity {
public:
    enum Setting {
        SETTING_ZOOM_RIGHT = 0x1F,          // in 1/16
        SETTING_MARGIN = 0xE0,              // tiles
        SETTING_ZOOM_LEFT = 0x1F00,
        SETTING_HEIGHT = 0xF0000,           // tiles
        SETTING_WIDTH = 0xF00000,           // tiles
        SETTING_TIME = 0xF000000            // in units of 8 frames
    };

    fx32 zoomLeft;
    fx32 zoomRight;
    fx32 leftX;                             // who gets to the left of this
    fx32 rightX;                            // and to the right of this
    fx32 height;                            // above it; 0: everywhere
    fx32 width;                             // to both sides; 0: everywhere
    s32 time;
    u32 playersAtLeft[Game::PLAYER_MAX];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~Zoom() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(Zoom, 0x418);
