// ov010
#include "Actors/Zoom.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"

const ActorProfile Zoom::profile = { Zoom::construct, 0x31, 0x3F, NULL };

s32 Zoom::onUpdate()
{
    if (destroyInactive(0))
        return 1;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player == NULL)
            continue;
        u8 playerID = player->linkedPlayerID;
        fx32 x = player->position.x;
        fx32 y = player->position.y;
        if (height != 0 && (y < position.y || y >= position.y + height))
            continue;
        if (playersAtLeft[i]) {
            if (x > rightX && (width == 0 || x < position.x + width)) {
                playersAtLeft[i] = false;
                Stage::setZoom(zoomRight, time, playerID, 1);
            }
        } else {
            if (x < leftX && (width == 0 || x > position.x - width)) {
                playersAtLeft[i] = true;
                Stage::setZoom(zoomLeft, time, playerID, 1);
            }
        }
    }
    return 1;
}

s32 Zoom::onRender()
{
    return 1;
}

void Zoom::onCleanupResources()
{
}

s32 Zoom::onDestroy()
{
    return 1;
}

s32 Zoom::onCreate()
{
    u32 bits = settings;
    zoomLeft = bits & SETTING_ZOOM_LEFT;
    zoomRight = (bits & SETTING_ZOOM_RIGHT) << 8;
    time = (bits & SETTING_TIME) >> 24 << 3;
    fx32 margin = ((bits & SETTING_MARGIN) >> 5) * TILE_SIZE;
    leftX = position.x - margin;
    rightX = position.x + margin;
    height = bits & SETTING_HEIGHT;
    width = ((bits & SETTING_WIDTH) >> 20) * TILE_SIZE;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            playersAtLeft[Game::PLAYER_MAX] = position.x > player->position.x;      // not [i]: past the array's end
    }
    return 1;
}

Object* Zoom::construct()
{
    return new Zoom;
}
