// ov129
#include "Minigame/Games/VersusLuigiJack.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_RESULT_SCREEN 0xCD04               // the background behind drawResults()
#define FILE_RESULT_PALETTE 0xCD05
#define FILE_RESULT_TILES 0xCD13
#define FILE_PLAYING_CARD_PALETTE 0xE100
#define FILE_PLAYING_CARD_TILES 0xE101

#define FIRST_COINS 30
#define DECK_COUNT 4                            // of 52 cards
#define LAST_WIDE_CARD 4                        // with more than five the cards lie closer
#define WIDE_SPACING 32
#define NARROW_SPACING 16
#define HAND_X 64                               // of the first card
#define DEAL_FRAMES 16
#define MAX_TOTAL_X 232

#define BUTTON_X 128
#define HIT_Y 32
#define STAND_Y 72
#define BUTTON_WIDTH 64                         // to each side
#define BUTTON_HEIGHT 16

#define FRAMES_PER_RESULT 30                    // each player's line comes after the one before it
#define RESULT_HEIGHT 18

static GXOamAttr result0[] = {
    SPRITE(-10, -8, SPRITE_16X16, 322, 0),
    LAST_SPRITE(1, -8, SPRITE_8X16, 258, 0)
};

static GXOamAttr result1[] = {
    SPRITE(-10, -8, SPRITE_16X16, 324, 1),
    LAST_SPRITE(1, -8, SPRITE_8X16, 259, 1)
};

static GXOamAttr result2[] = {
    SPRITE(-10, -8, SPRITE_16X16, 329, 0),
    LAST_SPRITE(1, -8, SPRITE_8X16, 260, 0)
};

static GXOamAttr result3[] = {
    SPRITE(-10, -8, SPRITE_16X16, 331, 1),
    LAST_SPRITE(1, -8, SPRITE_8X16, 261, 1)
};

static GXOamAttr result4[] = {
    SPRITE(-24, -8, SPRITE_32X16, 333, 0),
    LAST_SPRITE(8, -8, SPRITE_16X16, 337, 0)
};

static GXOamAttr result5[] = {
    SPRITE(72, 0, SPRITE_16X8, 222, 1),
    SPRITE(-88, 0, SPRITE_32X8, 220, 1),
    SPRITE(-56, 0, SPRITE_32X8, 220, 1),
    SPRITE(40, 0, SPRITE_32X8, 220, 1),
    SPRITE(8, 0, SPRITE_32X8, 220, 1),
    LAST_SPRITE(-24, 0, SPRITE_32X8, 220, 1)
};

enum ResultPicture {
    BUST = 4,                                   // after "P1" to "P4"
    LINE                                        // above the sum
};
static GXOamAttr* const resultPictures[6] = { result0, result1, result2, result3, result4, result5 };

// "Luigi-Jack!"
static GXOamAttr luigiJackPicture[] = {
    SPRITE(-4, -8, SPRITE_32X16, 465, 0),
    SPRITE(28, -8, SPRITE_32X16, 469, 0),
    SPRITE(-61, -8, SPRITE_32X16, 401, 0),
    LAST_SPRITE(-29, -8, SPRITE_32X16, 405, 0)
};

static GXOamAttr choice0[] = {
    SPRITE(-48, -8, SPRITE_32X16, 206, 0),
    SPRITE(-16, -8, SPRITE_32X16, 210, 0),
    SPRITE(16, -8, SPRITE_32X16, 214, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};

static GXOamAttr choice1[] = {
    SPRITE(-48, -8, SPRITE_32X16, 192, 0),
    SPRITE(-16, -8, SPRITE_32X16, 196, 0),
    SPRITE(16, -8, SPRITE_32X16, 200, 0),
    SPRITE(-56, -16, SPRITE_8X32, 262, 0),
    SPRITE(48, -16, SPRITE_8X32, 264, 0),
    SPRITE(-24, -16, SPRITE_8X32, 263, 0),
    SPRITE(-16, -16, SPRITE_8X32, 263, 0),
    SPRITE(-8, -16, SPRITE_8X32, 263, 0),
    SPRITE(0, -16, SPRITE_8X32, 263, 0),
    SPRITE(8, -16, SPRITE_8X32, 263, 0),
    SPRITE(16, -16, SPRITE_8X32, 263, 0),
    SPRITE(24, -16, SPRITE_8X32, 263, 0),
    SPRITE(32, -16, SPRITE_8X32, 263, 0),
    SPRITE(40, -16, SPRITE_8X32, 263, 0),
    SPRITE(-32, -16, SPRITE_8X32, 263, 0),
    SPRITE(-40, -16, SPRITE_8X32, 263, 0),
    LAST_SPRITE(-48, -16, SPRITE_8X32, 263, 0)
};

enum ChoicePicture { STAND, HIT };              // the buttons "Stand" and "Hit me!"
static GXOamAttr* const choicePictures[2] = { choice0, choice1 };

const u32 VersusLuigiJack::archives[] = { 0x12, 0xE, 0xD, 0x21, 0x2F };
GameProfile versusLuigiJackProfile = {
    VersusLuigiJack::create, SCENE_VS_LUIGI_JACK, SCENE_VS_LUIGI_JACK, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    VersusLuigiJack::archives
};

static inline bool isPaired(s32 player) { return Net::consoleStates[player] & Net::CONSOLE_PAIRED; }

// ---------------------------------------------------------------- playing

void VersusLuigiJack::showTurn(s32 player)
{
    if (player == shownTurn)
        return;
    shownTurn = player;
    removeBanners(Banner::ALL_KINDS);
    showBanner(Banner::TURN + player, 128, 104, ON_LOWER, -1, Banner::FROM_RIGHT);
}

inline void VersusLuigiJack::moveCard(Card* card, s32 player, s32 x)
{
    card->moveTo(Vec2(x << 12, getRowY(player)), DEAL_FRAMES);
    card->moveShownTo(Vec2(x << 12, getRowY(player)), DEAL_FRAMES);
}

void VersusLuigiJack::giveCard(s32 player)
{
    hands[cardCounts[player]][player] = takeCard();
    s32 number = cardCounts[player];
    Card* card = hands[number][player];
    if (number > LAST_WIDE_CARD + 1) {
        moveCard(card, player, HAND_X + cardCounts[player] * NARROW_SPACING);
    } else if (number == LAST_WIDE_CARD + 1) {
        for (s32 i = 0; i <= LAST_WIDE_CARD; i++)
            moveCard(hands[i][player], player, HAND_X + i * NARROW_SPACING);
        moveCard(card, player, HAND_X + cardCounts[player] * NARROW_SPACING);
    } else {
        moveCard(card, player, HAND_X + cardCounts[player] * WIDE_SPACING);
    }
    card->show();
    card->owner = player;
    if (cardCounts[player] < 2)                 // the others see only what comes later
        card->turnDown();
    else
        card->turnUp();
    if (player == Net::localAid)
        card->turnUpForOwner();
    cardCounts[player]++;
    givenCards++;
    if (cardCounts[player] > LAST_WIDE_CARD + 1)
        totalTargetX[player] = (HAND_X + 8 + cardCounts[player] * NARROW_SPACING) << 12;
    else
        totalTargetX[player] = (HAND_X - 8 + cardCounts[player] * WIDE_SPACING) << 12;
}

inline bool VersusLuigiJack::isButtonPressed(s32 player, s32 y)
{
    if (!Touch::isPressed(Touch::consoles[player]))
        return false;
    if (!canPlay(player))
        return false;
    s32 distanceX = Touch::consoles[player].x - BUTTON_X;
    s32 distanceY = Touch::consoles[player].y - y;
    return distanceX >= -BUTTON_WIDTH && distanceX <= BUTTON_WIDTH && distanceY >= -BUTTON_HEIGHT &&
           distanceY <= BUTTON_HEIGHT;
}

bool VersusLuigiJack::isStandPressed(s32 player)
{
    return isButtonPressed(player, STAND_Y);
}

bool VersusLuigiJack::isHitPressed(s32 player)
{
    return isButtonPressed(player, HIT_Y);
}

bool VersusLuigiJack::canPlay(s32 player)
{
    return updateFunction == &VersusLuigiJack::updatePlaying && player == turn && luigi.isWaiting();
}

fx32 VersusLuigiJack::getRowY(s32 player)
{
    if (player == Net::localAid)
        return FX32(144);
    if (player < Net::localAid)
        return (-(Net::connectedConsoleCount - 1 - player) * 64 + 32) << 12;
    return (-(Net::connectedConsoleCount - 1 - player) * 64 - 32) << 12;
}

// ---------------------------------------------------------------- drawing

// "+ 5": where a sum of coins goes, with its last digit at x.
static inline s32 getSignX(s32 x, s32 coins) { return coins < 10 ? x - 16 : x - 32; }

void VersusLuigiJack::drawEarnings()
{
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i) || i == Net::localAid)
            continue;
        s32 sum = 0;
        for (s32 other = 0; other < 4; other++) {
            if (isPaired(other) && i != other)
                sum = sum + payments[i][other] - payments[other][i];
        }
        s32 y = getRowY(i) / FX32(1) + 16;
        drawCoin(200, y, ON_BOTH, -1);
        const GXOamAttr* sign = pictures[YELLOW_PLUS];
        if (sum < 0) {
            sum = -sum;
            sign = pictures[YELLOW_MINUS];
        }
        drawSpriteOnBoth(sign, getSignX(248, sum), y, NULL);
        drawNumber(248, y, sum, ON_BOTH, -1, RIGHT_ALIGNED, YELLOW_DIGITS);
    }
}

void VersusLuigiJack::drawNoEarnings()
{
    drawCoin(112, 60, ON_BOTH, -1);
    drawSpriteOnBoth(pictures[YELLOW_PLUS], 128, 60, NULL);
    drawNumber(144, 60, 0, ON_BOTH, -1, RIGHT_ALIGNED, YELLOW_DIGITS);
}

// The winner gets twice the coins for 21, three times for a Luigi-Jack.
inline void VersusLuigiJack::drawTimes(s32 x, s32 y, s32 winner)
{
    drawSpriteOnLower(pictures[YELLOW_TIMES], x, y, NULL);
    if (isLuigiJack(winner))
        drawNumber(x + 16, y, 3, ON_LOWER, 0, RIGHT_ALIGNED, YELLOW_DIGITS);
    else
        drawNumber(x + 16, y, 2, ON_LOWER, 0, RIGHT_ALIGNED, YELLOW_DIGITS);
}

void VersusLuigiJack::drawResults()
{
    s32 shownCount = resultFrames / FRAMES_PER_RESULT + 1;
    s32 count = 0;
    s32 y = 60;
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i) || i == Net::localAid)
            continue;
        s32 won = roundsWon[Net::localAid];
        if ((won == 1 && roundsWon[i] == 0) || (won == 0 && roundsWon[i] == 1)) {
            s32 lineCoins;
            if ((won == 1 && getTotal(i) <= JACK_LIMIT) ||
                (roundsWon[Net::localAid] == 0 && getTotal(Net::localAid) <= JACK_LIMIT)) {
                drawNumber(48, y, getTotal(Net::localAid), ON_LOWER, 0, RIGHT_ALIGNED, WHITE_DIGITS);
                drawSpriteOnLower(pictures[WHITE_MINUS], 64, y, NULL);
                drawPictureOnLower(resultPictures[i], 80, y, -1, -1);
                drawNumber(112, y, getTotal(i), ON_LOWER, 0, RIGHT_ALIGNED, WHITE_DIGITS);
                drawSpriteOnLower(pictures[EQUALS], 128, y, NULL);
                lineCoins = getTotal(Net::localAid) - getTotal(i);
                if (lineCoins < 0)
                    lineCoins = -lineCoins;
            } else {
                if (getTotal(i) > JACK_LIMIT)
                    drawPictureOnLower(resultPictures[i], 64, y, -1, -1);
                else
                    drawPictureOnLower(resultPictures[Net::localAid], 64, y, -1, -1);
                drawPictureOnLower(resultPictures[BUST], 104, y, -1, -1);
                lineCoins = JACK_BUST_COINS;
            }
            s32 signOffset = lineCoins < 10 ? 16 : 0;
            drawCoin(144, y, ON_BOTH, -1);
            if (roundsWon[Net::localAid] == 1)
                drawSpriteOnLower(pictures[YELLOW_PLUS], 160 + signOffset, y, NULL);
            else
                drawSpriteOnLower(pictures[YELLOW_MINUS], 160 + signOffset, y, NULL);
            drawNumber(192, y, lineCoins, ON_LOWER, 0, RIGHT_ALIGNED, YELLOW_DIGITS);
            if (roundsWon[Net::localAid] == 1 && getTotal(Net::localAid) == JACK_LIMIT)
                drawTimes(208, y, Net::localAid);
            else if (roundsWon[i] == 1 && getTotal(i) == JACK_LIMIT)
                drawTimes(208, y, i);
            y += RESULT_HEIGHT;
            count++;
        }
        if (count >= shownCount)
            break;
    }
    if (count < 2 || count >= shownCount)
        return;

    drawPictureOnLower(resultPictures[LINE], 128, y - 10, -1, -1);
    drawCoin(144, y + 4, ON_BOTH, -1);
    s32 sum = earnings;
    const GXOamAttr* sign = pictures[YELLOW_PLUS];
    if (sum < 0) {
        sum = -sum;
        sign = pictures[YELLOW_MINUS];
    }
    drawSpriteOnLower(sign, getSignX(192, sum), y + 4, NULL);
    drawNumber(192, y + 4, sum, ON_LOWER, -1, RIGHT_ALIGNED, YELLOW_DIGITS);
}

void VersusLuigiJack::drawRoundEnd()
{
    if (resultFrames <= 0)
        return;
    if (draw)
        drawNoEarnings();
    else
        drawResults();
    drawEarnings();
}

void VersusLuigiJack::drawCoins()
{
    for (s32 i = 0; i < 4; i++)                 // there is only one
        coin.draw();
}

void VersusLuigiJack::drawButtons()
{
    if (unk823C == Net::localAid || !canPlay(Net::localAid) || turn != Net::localAid)
        return;
    if (turnTimer > 0 || standTimers[turn] > 0 || stands[turn])
        return;
    drawPictureOnLower(choicePictures[HIT], BUTTON_X, HIT_Y, -1, -1);
    drawPictureOnLower(choicePictures[STAND], BUTTON_X, STAND_Y, -1, -1);
}

void VersusLuigiJack::drawPlayers()
{
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i) || (i != Net::localAid && !showsOthers))
            continue;
        s32 x = playerPositions[i].x >> 12;
        s32 y = playerPositions[i].y >> 12;
        drawPlayerName(i, x, y, ON_BOTH, -1);
        drawCoin(x - 8, y + 24, ON_BOTH, -1);
        s32 numberX = x + 8;
        s32 number = coins[i];
        if (number < 0) {
            drawSpriteOnBoth(pictures[YELLOW_MINUS], numberX, y + 24, NULL);
            numberX += 16;
            number = -number;
        }
        drawNumber(numberX, y + 24, number, ON_BOTH, -1, LEFT_ALIGNED, YELLOW_DIGITS);
    }
}

void VersusLuigiJack::drawHands()
{
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        if (showsTotal[i] && cardCounts[i] >= 1) {
            s32 x = totalX[i] / FX32(1);
            if (x >= MAX_TOTAL_X)
                x = MAX_TOTAL_X;
            if (isLuigiJack(i)) {
                drawPictureOnBoth(luigiJackPicture, x + 64, getRowY(i) >> 12, -1, -1);
            } else {
                s32 y = getRowY(i) >> 12;
                drawNumber(x, y, getTotal(i), ON_BOTH, 1, LEFT_ALIGNED, WHITE_DIGITS);
            }
        }
        if (showsHand[i]) {
            for (s32 k = JACK_CARD_COUNT - 1; k >= 0; k--) {
                if (hands[k][i] != NULL)
                    hands[k][i]->draw();
            }
        }
    }
}

s32 VersusLuigiJack::onRender()
{
    CasinoLuigi::setupCamera(&camera);
    luigi.draw();
    drawCoins();
    starterRoulette.draw();
    if (showsRound)
        drawRound(round, 222, 36, ON_BOTH, 1);
    drawButtons();
    drawPlayers();
    drawHands();
    drawRoundEnd();
    return 1;
}

// ---------------------------------------------------------------- every frame

void VersusLuigiJack::updateCoins()
{
    for (s32 i = 0; i < 4; i++)
        coin.update();
}

void VersusLuigiJack::updateCards()
{
    for (s32 i = 0; i < JACK_CARD_COUNT; i++)
        cards[i].update();
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i))
            Math::stepFx(totalX[i], totalTargetX[i], FX32(4));
    }
}

s32 VersusLuigiJack::onUpdate()
{
    starterRoulette.update();
    luigi.update();
    if (isSet(updateFunction))
        (this->*updateFunction)();
    updateCards();
    updateCoins();
    return 1;
}

void VersusLuigiJack::onShuffle()
{
}

// ---------------------------------------------------------------- the cards

VersusLuigiJack::Card* VersusLuigiJack::takeCard()
{
    Card* card = deck[0];
    for (s32 i = 0; i < JACK_CARD_COUNT - 1; i++) {
        deck[i] = deck[i + 1];
        if (deck[i] == NULL)
            break;
    }
    return card;
}

s32 VersusLuigiJack::getTotal(s32 player)
{
    s32 total = 0;
    s32 aces = 0;
    for (s32 i = 0; i < cardCounts[player]; i++) {
        s32 number = hands[i][player]->number;
        if (number == 1) {
            total += 11;
            aces++;
        } else if (number <= 10) {
            total += number;
        } else {
            total += 10;
        }
    }
    for (; total > JACK_LIMIT && aces > 0; aces--)
        total -= 10;
    return total;
}

bool VersusLuigiJack::isLuigiJack(s32 player)
{
    return cardCounts[player] == 2 && getTotal(player) == JACK_LIMIT;
}

void VersusLuigiJack::shuffleDeck(Card** cards, s32 count)
{
    for (s32 i = 0; i < count; i++) {
        u32 a = getSharedRandomBelow(count);
        u32 b = getSharedRandomBelow(count);
        Card* card = cards[a];
        cards[a] = cards[b];
        cards[b] = card;
    }
}

void VersusLuigiJack::clearCoins()
{
    for (s32 i = 0; i < 4; i++)
        coin.clear();
}

void VersusLuigiJack::setupCards()
{
    createdCards = 0;
    for (s32 i = 0; i < JACK_CARD_COUNT; i++) {
        deck[i] = NULL;
        for (s32 player = 0; player < 4; player++)
            hands[i][player] = NULL;
    }
    for (s32 i = 0; i < 4; i++)
        cardCounts[i] = 0;

    Vec2 position(FX32(128), -FX32(288));       // above the upper screen
    for (s32 i = 0; i < DECK_COUNT; i++) {
        for (s32 suit = 0; suit < CARD_SUIT_COUNT; suit++) {
            for (s32 number = 0; number < CARD_NUMBER_COUNT; number++) {
                cards[createdCards].setup(position, suit, number + 1, false);
                deck[createdCards] = &cards[createdCards];
                createdCards++;
            }
        }
    }
    shuffleDeck(deck, JACK_CARD_COUNT);
}

// ---------------------------------------------------------------- the game

bool VersusLuigiJack::isEndingDone(s32 step)
{
    if (Math::inRange(step, VersusEndSequence::FIRST, VersusEndSequence::LAST) || step == VersusEndSequence::DRAW)
        return true;
    if (updateFunction == &VersusLuigiJack::updateRoundEnd) {
        if (isAnotherRound())
            return true;
        startGameEnd();
    }
    return false;
}

bool VersusLuigiJack::isAnotherRound()
{
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i) && coins[i] <= 0)
            return false;
    }
    u32 count = 3;
    switch (gameLevel) {
    case 1:
        count = 5;
        break;
    case 2:
        count = 7;
        break;
    }
    return u32(roundCount) < count;
}

void VersusLuigiJack::restart(s32 step)
{
    dealtCards = 0;
    updateFunction = &VersusLuigiJack::startStarter;
    givenCards = 0;
    unk823C = 4;
    for (s32 i = 0; i < 4; i++) {
        stands[i] = false;
        showsTotal[i] = false;
        totalX[i] = FX32(120);
        totalTargetX[i] = FX32(120);
        showsHand[i] = true;
        roundsWon[i] = 0;
    }
    showTimer = 0;
    turn = firstPlayer;
    shownTurn = firstPlayer - 1;
    turnTimer = 0;
    roundEndTimer = 0;
    showsOthers = false;
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        playerPositions[i].x = FX32(16);
        if (i == Net::localAid)
            playerPositions[i].y = FX32(16);
        else
            playerPositions[i].y = getRowY(i) - FX32(16);
    }
    clearCoins();
    setupCards();
}

s32 VersusLuigiJack::onCreate()
{
    loadCasinoBackgroundAbove();
    loadCasinoBackground();

    void* tiles = FS::loadExtFile(FILE_RESULT_TILES);
    void* palette = FS::loadExtFile(FILE_RESULT_PALETTE);
    void* screen = FS::loadExtFile(FILE_RESULT_SCREEN);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 4, 4, 0));
    MI_UncompressLZ16(tiles, G2S_GetBG2CharPtr());
    GXS_LoadBGPltt(palette, 0x1C0, 0x40);
    GXS_LoadBG2Scr(screen, 0, 0x800);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    FS::unloadFile(screen);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, -40);
    setSubBG2Offset(0, -40);
    G2S_SetBG2Priority(0);
    G2S_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG3 | GX_PLANE_OBJ, 14, 4);
    G2S_SetBG3Priority(1);
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;

    tiles = FS::loadExtFile(FILE_PLAYING_CARD_TILES);
    palette = FS::loadExtFile(FILE_PLAYING_CARD_PALETTE);
    void* subTiles = FS::loadExtFile(FILE_PLAYING_CARD_TILES);
    void* subPalette = FS::loadExtFile(FILE_PLAYING_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, 0x100);
    MI_UncompressLZ16(subTiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(subPalette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    FS::unloadFile(subTiles);
    FS::unloadFile(subPalette);

    G2_SetBG0Priority(1);
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    for (s32 i = 0; i < 4; i++)
        coins[i] = FIRST_COINS;
    roundCount = 0;
    round = 0;
    showsRound = true;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    starterRoulette.start(firstPlayer);
    restart(VersusEndSequence::NONE);
    return 1;
}

s32 VersusLuigiJack::onDestroy()
{
    return 1;
}

Object* VersusLuigiJack::create()
{
    return new VersusLuigiJack;
}

// ---------------------------------------------------------------- a card and a coin

void VersusLuigiJack::Card::moveShownTo(const Vec2& target, s32 frames)
{
    shownTarget.x = target.x;
    shownTarget.y = target.y;
    shownMoveFrames = frames;
    shownStep.y = (shownTarget.y - shownPosition.y) / shownMoveFrames;
    shownStep.x = (shownTarget.x - shownPosition.x) / shownMoveFrames;
}

void VersusLuigiJack::Card::onUpdate()
{
    if (shownMoveFrames <= 0)
        return;
    shownMoveFrames--;
    if (shownMoveFrames == 0) {
        shownPosition = shownTarget;
        shownStep.x = 0;
        shownStep.y = 0;
    } else {
        shownPosition.x += shownStep.x;
        shownPosition.y += shownStep.y;
    }
}

VersusLuigiJack::Card::Card()
{
}

VersusLuigiJack::Card::~Card()
{
}

void VersusLuigiJack::Card::onSetup()
{
    turnSpeed = FX32(0.25);
    shownPosition = position;
    shownMoveFrames = 0;
    shownStep.x = 0;
    shownStep.y = 0;
    shownTarget = position;
    priority = 1;
}

Vec2 VersusLuigiJack::Card::getPosition()
{
    if (owner == Net::localAid)
        return position;
    return shownPosition;
}

bool VersusLuigiJack::Coin::start(const Vec2& from, const Vec2& to, s32 frames)
{
    position = from;
    step.y = (to.y - from.y) / frames;
    step.x = (to.x - from.x) / frames;
    this->frames = frames;
    active = true;
    return true;
}

void VersusLuigiJack::Coin::draw()
{
    if (active)
        drawCoin(position.x / FX32(1), position.y / FX32(1), ON_BOTH, -1);
}

void VersusLuigiJack::Coin::update()
{
    if (!active)
        return;
    position.x += step.x;
    position.y += step.y;
    frames--;
    if (frames <= 0)
        active = false;
}

void VersusLuigiJack::Coin::clear()
{
    active = false;
}

}
