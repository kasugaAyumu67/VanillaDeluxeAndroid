#pragma once

#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Fx.hpp"
#include "System/Touch.hpp"

// ov128: the sling of Bob-omb Squad and Lakitu Launch, on the lower screen. Its rubber band is drawn into
// background 2, which GameScene::setupDrawing() has given a tile for every place. (Lakitu Launch 1-on-1 has two
// slings and its own code.)
namespace Minigame {

#define FILE_SLING_FRONT_SCREEN 0xEB00      // the sling and the top of the wall, in front of the sprites
#define FILE_AIRSHIP_SCREEN 0xEB01
#define FILE_AIRSHIP_TILES 0xEB02
#define FILE_SLING_LOWER_TILES 0xEB03
#define FILE_SLING_LOWER_PALETTE 0xEB04
#define FILE_SLING_LOWER_SCREEN 0xEB05
#define FILE_SLING_UPPER_TILES 0xEB06
#define FILE_SLING_UPPER_PALETTE 0xEB07
#define FILE_SLING_UPPER_SCREEN 0xEB08
#define FILE_SLING_SPRITE_TILES 0xDD00
#define FILE_SLING_SPRITE_PALETTE 0xDD01

// In pixels.
#define SLING_X 128                         // what the ball is shot through
#define SLING_Y 32
#define SLING_REACH 6                       // around it the band lets go of the ball
#define SLING_BALL_Y 40                     // where a ball waits
#define SLING_LEFT_POST_X 108
#define SLING_RIGHT_POST_X 148
#define SLING_POST_Y 34
#define SLING_MIN_X 8                       // how far a ball can be pulled
#define SLING_MAX_X 248
#define SLING_MIN_Y 8
#define SLING_MAX_Y 184
#define SLING_SHORT_PULL 16                 // pulled less far, the ball goes back
#define SLING_LONG_PULL 64                  // from here on with another sound
#define SLING_BAND_COLOR 2
#define SLING_BAND_SIZE 0x6000              // bytes, of the whole background

struct SlingBall {
    fx32 x;
    fx32 y;
    fx32 speedX;
    fx32 speedY;
    fx32 grabX;                             // from the stylus to the ball
    fx32 grabY;
    fx32 bandX;                             // where the band was drawn to
    fx32 bandY;
    fx32 speed;
    fx32 gravity;                           // it grows
    u32 soundID;
    s32 pull;                               // how far it was pulled last, in pixels

    s32 getDistanceX() const { return SLING_X - (x >> 12); }    // to the sling
    s32 getDistanceY() const { return SLING_Y - (y >> 12); }

    bool isAtSling() const
    {
        s32 distanceX = getDistanceX();
        s32 distanceY = getDistanceY();
        return distanceX >= -SLING_REACH && distanceX <= SLING_REACH && distanceY >= -SLING_REACH &&
               distanceY <= SLING_REACH;
    }

    void grab(const Touch::State& touch)
    {
        s32 distanceX = (x >> 12) - touch.x;
        s32 distanceY = (y >> 12) - touch.y;
        grabX = distanceX << 12;
        grabY = distanceY << 12;
    }

    void follow(const Touch::State& touch, bool isHeard = true);
};
CHECK_SIZEOF(SlingBall, 0x30);

// The ball goes with the stylus, within the screen.
inline void SlingBall::follow(const Touch::State& touch, bool isHeard)
{
    x = grabX + (touch.x << 12);
    y = grabY + (touch.y << 12);
    s32 newX = x >> 12;
    s32 newY = y >> 12;
    if (newX >= SLING_MAX_X)
        x = SLING_MAX_X << 12;
    if (newX <= SLING_MIN_X)
        x = SLING_MIN_X << 12;
    if (newY >= SLING_MAX_Y)
        y = SLING_MAX_Y << 12;
    if (newY <= SLING_MIN_Y)
        y = SLING_MIN_Y << 12;
    grab(touch);

    s32 distanceX = getDistanceX();
    s32 distanceY = getDistanceY();
    s32 lastPull = pull;
    pull = Math::sqrt64(distanceX * distanceX + distanceY * distanceY);
    if (isHeard && pull > lastPull) {
        s32 sound = pull > lastPull + 10 ? Sound::SFX_MGM_PCH_HIKU : Sound::SFX_MGM_PCH_TAME;
        soundID = Sound::runSound(soundID, Sound::SFX_ARCHIVE, sound, 0);
    }
}

inline void clearSlingBand()
{
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), SLING_BAND_SIZE);
}

// 2 x 2 pixels.
inline void drawSlingBandDot(s32 x, s32 y, u32 color)
{
    for (s32 i = 0; i < 2; i++) {
        s32 dotY = y - 1 + i;
        for (s32 j = 0; j < 2; j++) {
            s32 dotX = x - 1 + j;
            u8* tile = (u8*)G2S_GetBG2CharPtr() + (((dotY >> 3 << 5) + (dotX >> 3)) << 5);
            ((u32*)tile)[dotY & 7] |= color << ((dotX & 7) << 2);
        }
    }
}

// Lines from both posts to the ball, with the game's drawBandDot(). Nothing to do when it hasn't moved.
template <class Game>
void drawSlingBand(Game* game, SlingBall& ball)
{
    if (ball.x != ball.bandX || ball.y != ball.bandY) {
        clearSlingBand();
        for (s32 i = 0; i < 2; i++) {
            s32 x = i == 0 ? SLING_LEFT_POST_X : SLING_RIGHT_POST_X;
            s32 y = SLING_POST_Y;
            s32 endX = (ball.x >> 12) + (i == 0 ? -4 : 4);
            s32 endY = ball.y >> 12;
            if (endY >= SLING_POST_Y)
                endY += 4;
            else
                endY -= 4;
            s32 distanceX = endX - x;
            s32 distanceY = endY - y;
            s32 width = MATH_ABS(distanceX);
            s32 height = MATH_ABS(distanceY);
            if (width >= height) {
                game->lineError = width / 2;
                do {
                    if (distanceX != 0) {
                        x += distanceX > 0 ? 1 : -1;
                        game->lineError += height;
                        if (game->lineError > width) {
                            y += distanceY >= 0 ? 1 : -1;
                            game->lineError -= width;
                        }
                    }
                    game->drawBandDot(x, y, SLING_BAND_COLOR);
                } while (x != endX);
            } else {
                game->lineError = height / 2;
                do {
                    y += distanceY > 0 ? 1 : -1;
                    game->lineError += width;
                    if (game->lineError > height) {
                        x += distanceX >= 0 ? 1 : -1;
                        game->lineError -= height;
                    }
                    game->drawBandDot(x, y, SLING_BAND_COLOR);
                } while (y != endY);
            }
        }
    }
    ball.bandX = ball.x;
    ball.bandY = ball.y;
}

// ---------------------------------------------------------------- the backgrounds, for onCreate()

inline void loadSlingUpperBackground()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 4, 0));
    loadGraphics(FILE_SLING_UPPER_TILES, G2_GetBG3CharPtr);
    loadPalette(FILE_SLING_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadPalette(FILE_SLING_UPPER_SCREEN, GX_LoadBG3Scr, 0, 0x800);
}

inline void setupSlingBandBackground()
{
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 4, 6, 0));
}

inline void fillSlingBandScreen()           // like GameScene::setupDrawing()
{
    clearSlingBand();
    s32 tile = 0;
    for (s32 row = 0; row < 24; row++) {
        for (s32 column = 0; column < 32; column++)
            MIi_CpuClear16(tile++, (u16*)G2S_GetBG2ScrPtr() + row * 32 + column, sizeof(u16));
    }
}

inline void loadSlingLowerBackgrounds()
{
    G2S_SetBG3Priority(2);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 2, 0));
    loadGraphics(FILE_SLING_LOWER_TILES, G2S_GetBG3CharPtr);
    loadPalette(FILE_SLING_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadPalette(FILE_SLING_LOWER_SCREEN, GXS_LoadBG3Scr, 0, 0x800);
    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 6, 2, 0));
    loadPalette(FILE_SLING_FRONT_SCREEN, GXS_LoadBG0Scr, 0, 0x800);
}

}
