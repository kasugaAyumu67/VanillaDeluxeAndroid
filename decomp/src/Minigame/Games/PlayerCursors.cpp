// ov129
#include "Minigame/PlayerCursors.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameScene.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define HAND_TILE 0x214
#define HAND_PALETTE 13
#define CROSS_TILE 0x292

const s32 crossPalettes[4] = { 10, 11, 8, 12 };

void PlayerCursors::updateTouch()
{
    for (s32 i = 0; i < 4; i++) {
        Cursor* cursor = &cursors[i];
        if (!cursor->enabled || (cursor->mode != FOLLOW_TOUCH && cursor->mode != FOLLOW_TOUCH_ACROSS))
            continue;
        if (cursor->visible) {
            if (!Touch::consoles[i].down) {
                cursor->visible = false;
            } else {
                s32 dx = Touch::consoles[i].x - cursor->lastX;
                s32 dy = Touch::consoles[i].y - cursor->lastY;
                if (Math::sqrt64((s64)dy * dy + (s64)dx * dx) >= 2) {
                    cursor->x = Touch::consoles[i].x;
                    cursor->y = Touch::consoles[i].y;
                    cursor->lastX = cursor->x;
                    cursor->lastY = cursor->y;
                }
            }
        } else if (Touch::consoles[i].down) {
            cursor->visible = true;
            cursor->x = Touch::consoles[i].x;
            cursor->y = Touch::consoles[i].y;
            cursor->lastX = cursor->x;
            cursor->lastY = cursor->y;
        }
    }
}

void PlayerCursors::disableAll()
{
    for (s32 i = 0; i < 4; i++) {
        cursors[i].x = 0;
        cursors[i].y = 0;
        cursors[i].enabled = false;
        cursors[i].visible = false;
    }
}

void PlayerCursors::followTouchAcross(s32 player)
{
    if (player != ALL_PLAYERS) {
        cursors[player].look = CROSS;
        cursors[player].mode = FOLLOW_TOUCH_ACROSS;
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        cursors[i].look = CROSS;
        cursors[i].mode = FOLLOW_TOUCH_ACROSS;
    }
}

void PlayerCursors::followTouch(s32 player)
{
    if (player != ALL_PLAYERS) {
        cursors[player].look = CROSS;
        cursors[player].mode = FOLLOW_TOUCH;
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        cursors[i].look = CROSS;
        cursors[i].mode = FOLLOW_TOUCH;
    }
}

void PlayerCursors::disable(s32 player)
{
    if (player != ALL_PLAYERS) {
        cursors[player].enabled = false;
        cursors[player].visible = false;
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        cursors[i].enabled = false;
        cursors[i].visible = false;
    }
}

void PlayerCursors::enable(s32 player)
{
    if (player != ALL_PLAYERS) {
        if (Net::consoleStates[player] & Net::CONSOLE_PAIRED) {
            cursors[player].enabled = true;
            cursors[player].visible = true;
        }
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED) && i != Net::localAid) {
            cursors[i].enabled = true;
            cursors[i].visible = true;
        }
    }
}

void PlayerCursors::setPosition(s32 player, s32 x, s32 y)
{
    cursors[player].x = x;
    cursors[player].y = y;
    if (player != Net::localAid) {
        cursors[player].enabled = true;
        cursors[player].visible = true;
    }
}

void PlayerCursors::setLook(s32 look)
{
    for (s32 i = 0; i < 4; i++)
        cursors[i].look = look;
}

void PlayerCursors::draw()
{
    for (s32 i = 0; i < 4; i++) {
        Cursor* cursor = &cursors[i];
        if (!cursor->visible)
            continue;
        s32 x = cursor->x;
        s32 y = cursor->y;
        s32 tile, palette;
        if (cursor->look == HAND || cursor->look == HAND_WITH_NAME) {
            tile = HAND_TILE;
            palette = HAND_PALETTE;
        } else {
            tile = CROSS_TILE;
            palette = crossPalettes[i];
        }
        s32 onUpper;
        if (cursor->mode == FOLLOW_TOUCH_ACROSS) {
            x = GX_LCD_WIDTH - 1 - x;
            y = GX_LCD_HEIGHT - y;
            onUpper = !cursor->onUpper;
        } else {
            onUpper = cursor->onUpper;
        }

        // With 3D pictures on both screens there are sprites only in the lower screen's frames.
        bool drawn = false;
        if (mainSpritesOnly == true && screen3D == 0)
            drawn = true;
        if (mainSpritesOnly == false)
            drawn = true;
        if (!drawn)
            continue;
        if (cursor->look == HAND_WITH_NAME) {
            if (onUpper == 0)
                drawBottomPicture(playerNamePictures[i], x, y - 16);
            else
                drawTopPicture(playerNamePictures[i], x, y - 16);
        }
        drawSprite(onUpper == 0 ? BOTTOM_SCREEN : TOP_SCREEN, x, y, tile, palette, SPRITE_16X16, 0);
    }
}

void PlayerCursors::update()
{
    updateTouch();
}

void PlayerCursors::reset()
{
    disableAll();
}

void PlayerCursors::init()
{
    reset();
    for (s32 i = 0; i < 4; i++) {
        cursors[i].mode = MOVED_BY_GAME;
        cursors[i].onUpper = false;
        cursors[i].look = HAND;
    }
}

}
