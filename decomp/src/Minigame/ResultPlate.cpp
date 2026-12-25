// ov130
#include "Graphics/TileText.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/ResultScene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define PLATE_SPEED FX32(16)
#define MIDDLE_X 128
#define HIDDEN_LEFT_X (-128)
#define HIDDEN_RIGHT_X 384
#define PLATE_PRIORITY 1

#define BLINK_FRAMES 60
#define BLINK_LIGHT_FRAMES 36
#define BLINK_LIGHT_PALETTE 6
#define BLINK_DARK_PALETTE 5

u8 tryAgainPictures[] = { MENU_TRY_AGAIN, MENU_TRY_AGAIN_DISABLED };
u8 changeGamePictures[] = { MENU_CHANGE_GAME, MENU_CHANGE_GAME_DISABLED };
u8 resultPlateTops[] = { 0, 72, 60, 48 };               // for each number of players
u8 resultPlateDistances[] = { 0, 64, 48, 40 };

void ChangeGameButton::draw()
{
    drawBottomPicture(menuSprites[changeGamePictures[usable == 0] + pressed], x, y);
}

bool ChangeGameButton::isPressed(s32 console)
{
    bool touched = isTouched(console);
    if (touched) {
        press();
        enabled = false;
    }
    return touched;
}

void ChangeGameButton::setup()
{
    usable = isChooser();
    SlidingSprite::setup(ON_TOUCH, 384, 112, 80, 32);
}

ChangeGameButton::~ChangeGameButton()
{
}

ChangeGameButton::ChangeGameButton()
{
}

void TryAgainButton::draw()
{
    drawBottomPicture(menuSprites[tryAgainPictures[usable == 0] + pressed], x, y);
}

bool TryAgainButton::isPressed(s32 console)
{
    bool touched = isTouched(console);
    if (touched) {
        press();
        enabled = false;
    }
    return touched;
}

void TryAgainButton::setup()
{
    usable = isChooser();
    SlidingSprite::setup(ON_TOUCH, -128, 40, 80, 32);
}

TryAgainButton::~TryAgainButton()
{
}

TryAgainButton::TryAgainButton()
{
}

static inline s32 findPlayer(const u8* order, s32 player)
{
    s32 i = 0;
    while (order[i] != player)
        i++;
    return i;
}

// As many as there are players: the last one's number may be higher.
static inline s32 limitRank(s32 rank)
{
    s32 last = Net::connectedConsoleCount - 1;
    return rank >= last ? last : rank;
}

void ResultPlate::show(s16 y, s32 screen, s32 rankPosition)
{
    SlidingSprite::setup(NEVER, MIDDLE_X, y, 0, 0);
    this->screen = screen;
    showRank = true;
    this->rankPosition = rankPosition;
}

void ResultPlate::updateRank(const u8* order)
{
    findPlayer(order, player);
    rank = limitRank(playerPlaces[(u8)player]);
}

bool ResultPlate::isThere() const
{
    return destination.x == x << 12 && destination.y == y << 12;
}

void ResultPlate::slideIn(const u8* order)
{
    s32 i = findPlayer(order, player);
    s32 last = Net::connectedConsoleCount - 1;
    x = HIDDEN_RIGHT_X;
    y = i * resultPlateDistances[last] + resultPlateTops[last];
    destination.x = FX32(MIDDLE_X);
    destination.y = y << 12;
    slideTo(Vec2(destination), PLATE_SPEED);
}

void ResultPlate::slideToRank()
{
    u8 place = 0;
    while (playersByPlace[place] != player)
        place++;
    destination.x = (place * 12 + 120) << 12;
    destination.y = y << 12;
    slideLinearlyTo(destination, PLATE_SPEED);
}

void ResultPlate::slideOut()
{
    destination.x = FX32(HIDDEN_LEFT_X);
    destination.y = y << 12;
    slideLinearlyTo(destination, PLATE_SPEED);
}

void ResultPlate::slideToMiddle()
{
    destination.x = FX32(MIDDLE_X);
    destination.y = y << 12;
    slideTo(Vec2(destination), PLATE_SPEED);
}

void ResultPlate::countPoint()
{
    if (roundPoints == 0)
        return;
    matchPoints[(u8)player]++;
    points++;
    roundPoints--;
    if (rank == 0)
        countSound = Sound::runSound(countSound, Sound::SFX_ARCHIVE, Sound::SFX_VS_RES_INCREMENTPOINT_LV, 0);
}

static inline void drawPart(const GXOamAttr* picture, s32 x, s32 y)
{
    drawTopPicture(picture, x, y, OWN_PALETTE, PLATE_PRIORITY);
}

// Up to three digits, x: the first one's place. digits: the picture of the zero.
static inline void drawNumber(s32 number, s32 digits, s32 x, s32 y)
{
    bool started = false;
    if (number >= 100) {
        drawPart(menuSprites[digits + number / 100], x, y);
        number %= 100;
        started = true;
    }
    if (started || number >= 10) {
        drawPart(menuSprites[digits + number / 10], x + 8, y);
        number %= 10;
    }
    drawPart(menuSprites[digits + number % 10], x + 16, y);
}

static inline void drawBottomNumber(s32 number, s32 digits, s32 x, s32 y)
{
    bool started = false;
    if (number >= 100) {
        drawBottomPicture(menuSprites[digits + number / 100], x, y);
        number %= 100;
        started = true;
    }
    if (started || number >= 10) {
        drawBottomPicture(menuSprites[digits + number / 10], x + 8, y);
        number %= 10;
    }
    drawBottomPicture(menuSprites[digits + number % 10], x + 16, y);
}

void ResultPlate::draw()
{
    if (screen == NOWHERE)
        return;
    s32 palette = OWN_PALETTE;
    if (blinking) {
        blinkTimer++;
        if (blinkTimer >= BLINK_FRAMES)
            blinkTimer = 0;
        palette = blinkTimer >= BLINK_LIGHT_FRAMES ? BLINK_DARK_PALETTE : BLINK_LIGHT_PALETTE;
    }
    if (screen == ON_TOP) {
        if (showRank) {
            if (rankPosition == RANK_LEFT)
                drawPart(menuSprites[MENU_RANKS + rank], x - 88, y + 8);
            else
                drawPart(menuSprites[MENU_RANKS + rank], MIDDLE_X, y - 32);
        }
        drawNumber(points, MENU_SMALL_DIGITS, x + 60, y + 4);
        if (showRoundPoints == true) {
            drawPart(menuSprites[MENU_PLUS], x + 96, y + 4);
            drawNumber(roundPoints, MENU_SMALL_YELLOW_DIGITS, x + 104, y + 4);
        }
        drawPart(menuSprites[MENU_FACES + player], x, y);
        drawTopPicture(menuSprites[MENU_PLAYER_PLATES + player], x, y, palette, PLATE_PRIORITY);
        return;
    }
    if (showRank) {
        if (rankPosition == RANK_LEFT)
            drawBottomPicture(menuSprites[MENU_RANKS + rank], x - 88, y + 8);
        else
            drawBottomPicture(menuSprites[MENU_RANKS + rank], MIDDLE_X, y - 24);
    }
    drawBottomNumber(points, MENU_SMALL_DIGITS, x + 60, y + 4);
    drawBottomPicture(menuSprites[MENU_FACES + player], x, y);
    drawBottomPicture(menuSprites[MENU_PLAYER_PLATES + player], x, y, palette, OWN_PRIORITY);
}

void ResultPlate::setup(s32 player, s32 rank, s32 points, s32 roundPoints, const u8* order, bool nobodyWon)
{
    s32 i = findPlayer(order, player);
    this->player = player;
    screen = ON_TOP;
    this->nobodyWon = nobodyWon;
    showRank = !this->nobodyWon;
    showRoundPoints = false;
    this->points = points;
    this->roundPoints = roundPoints;
    rankPosition = RANK_LEFT;
    s32 last = Net::connectedConsoleCount - 1;
    this->rank = rank > last ? last : rank;
    blinking = player == Net::localAid;
    blinkTimer = 0;
    countSound = 0;
    u8 y = i * resultPlateDistances[last] + resultPlateTops[last];
    SlidingSprite::setup(NEVER, HIDDEN_RIGHT_X, y, 0, 0);
    TileText::drawNicknameSprites(Net::getConsoleGameInfo(player), TileText::BOTH_SCREENS, player, false, 0);
}

ResultPlate::~ResultPlate()
{
}

ResultPlate::ResultPlate()
{
}

}
