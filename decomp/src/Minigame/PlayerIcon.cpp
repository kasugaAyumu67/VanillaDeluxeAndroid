// ov130
#include "Minigame/PlayerIcon.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define HALF_WIDTH 88
#define HALF_HEIGHT 16
#define BLINK_FRAMES 60
#define BLINK_FRAMES_DARK 36
#define PALETTE_BLINK_DARK 6
#define PALETTE_BLINK_BRIGHT 5
#define JOIN_SPEED FX32(32)
#define OUTSIDE_X 360                   // where the others come from

// By the number of players.
const u8 scorePlateDistances[NET_CONSOLE_COUNT] = { 0, 56, 44, 36 };
const u8 scorePlateTops[NET_CONSOLE_COUNT] = { 0, 42, 30, 18 };
const u8 iconRows[NET_CONSOLE_COUNT][NET_CONSOLE_COUNT] = {        // and the player; 208: below the screen
    { 96, 208, 208, 208 },
    { 48, 128, 208, 208 },
    { 32, 96, 160, 208 },
    { 24, 72, 120, 168 }
};

void ScorePlate::draw()
{
    if (showScore) {
        drawTopPicture(menuSprites[MENU_RANKS + place], x - 88, y + 8);
        s32 rest = points;
        bool hundreds = false;
        if (rest >= 100) {
            drawTopPicture(menuSprites[MENU_SMALL_DIGITS + rest / 100], x + 60, y + 4);
            rest %= 100;
            hundreds = true;
        }
        if (hundreds || rest >= 10)
            drawTopPicture(menuSprites[MENU_SMALL_DIGITS + rest / 10], x + 68, y + 4);
        drawTopPicture(menuSprites[MENU_SMALL_DIGITS + rest % 10], x + 76, y + 4);
    }
    PlayerPlate::draw();
}

void ScorePlate::setup(s32 player, s32 screen, u8 showScore)
{
    u8 row = 0;
    while (playersByPlace[row] != player)
        row++;
    s32 count = Net::connectedConsoleCount - 1;
    u8 y = row * scorePlateDistances[count] + scorePlateTops[count];
    if (showScore)
        PlayerPlate::setup(player, 120 + row * 12, y, screen);
    else
        PlayerPlate::setup(player, 128, y, screen);
    markLocalPlayer();
    points = matchPoints[playersByPlace[row]];
    place = playerPlaces[(u8)player];
    if (place >= Net::connectedConsoleCount - 1)
        place = Net::connectedConsoleCount - 1;
    this->showScore = showScore;
}

ScorePlate::~ScorePlate()
{
}

ScorePlate::ScorePlate()
{
}

void PlayerIcon::join()
{
    if (player != Net::localAid) {
        x = OUTSIDE_X;
        y = iconRows[Net::connectedConsoleCount - 1][player];
    }
    slideTo(Vec2(FX32(128), iconRows[Net::connectedConsoleCount - 1][player] << 12), JOIN_SPEED);
    TileText::drawNicknameSprites(Net::getConsoleGameInfo(player), TileText::SUB_SCREEN, player, 0, 0);
}

void PlayerIcon::setup(s32 player)
{
    PlayerPlate::setup(player, 384, 96, BOTTOM_SCREEN);
}

PlayerIcon::~PlayerIcon()
{
}

PlayerIcon::PlayerIcon()
{
}

void PlayerPlate::markLocalPlayer()
{
    if (player == Net::localAid) {
        blinking = true;
        blinkTimer = 0;
    }
}

void PlayerPlate::draw()
{
    s32 palette;
    if (blinking) {
        blinkTimer++;
        if (blinkTimer >= BLINK_FRAMES)
            blinkTimer = 0;
        palette = blinkTimer >= BLINK_FRAMES_DARK ? PALETTE_BLINK_BRIGHT : PALETTE_BLINK_DARK;
    } else {
        palette = OWN_PALETTE;
    }
    s16 x = this->x;
    s16 y = this->y;
    if (screen != BOTTOM_SCREEN) {
        drawTopPicture(menuSprites[MENU_FACES + player], x, y);
        drawTopPicture(menuSprites[picture], x, y, palette, OWN_PRIORITY);
    }
    if (screen != TOP_SCREEN) {
        drawBottomPicture(menuSprites[MENU_FACES + player], x, y);
        drawBottomPicture(menuSprites[picture], x, y, palette, OWN_PRIORITY);
    }
}

void PlayerPlate::setup(s32 player, s16 x, s16 y, s32 screen)
{
    SlidingSprite::setup(NEVER, x, y, HALF_WIDTH, HALF_HEIGHT);
    picture = MENU_PLAYER_PLATES + player;
    this->player = player;
    this->screen = screen;
    blinking = false;
    blinkTimer = 0;
    TileText::drawNicknameSprites(Net::getConsoleGameInfo(player), TileText::BOTH_SCREENS, player, 0, 0);
}

PlayerPlate::~PlayerPlate()
{
}

PlayerPlate::PlayerPlate()
{
}

}
