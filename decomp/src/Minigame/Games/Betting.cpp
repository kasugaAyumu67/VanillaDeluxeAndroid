// ov129
#include "Minigame/Betting.hpp"
#include "System/App.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FLIGHT_FRAMES 32
#define COIN_DISTANCE 4                 // how many frames later the next one flies

#define BUTTON_X 128                    // of the two lower buttons
#define BUTTON_WIDTH 72                 // half of it, like the others
#define BUTTON_HEIGHT 16
#define DONE_BUTTON_Y 56
#define FOLD_BUTTON_Y 93
#define RAISE_BUTTON_WIDTH 32
#define RAISE_BUTTON_HEIGHT 18

#define FOLD_FRAMES 90
#define BLINK 0x10                      // of Math::frameCounter
#define MAX_LARGE_NUMBER 99

s32 Bettor::highestBet;
FlyingCoins* FlyingCoins::current;
s32 Bettor::pot;
s32 Bettor::doneCount;
s32 Bettor::winners[4];
Bettor* Bettor::players[4];

// ---------------------------------------------------------------- the flying coins

void FlyingCoins::update()
{
    SpritePool::update();
    Math::stepFx<s32>(timer, 0, 1);
}

void FlyingCoins::flyToPlayer(Vec2 position, s16 player, s16 count, s32 side)
{
    if (side == ON_UPPER)
        position.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
    current->spawn(position, player, -count);
    current->timer = FLIGHT_FRAMES + 1;
}

void FlyingCoins::flyToBet(Vec2 position, s16 player, s16 count, s32 side)
{
    if (side == ON_UPPER)
        position.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
    current->spawn(position, player, count);
    current->timer = FLIGHT_FRAMES + count;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_BET);
}

void FlyingCoins::spawn(Vec2 position, s16 player, s16 count)
{
    FlyingCoin::Arguments arguments;
    arguments.position = position;
    arguments.player = player;
    arguments.count = count;
    SpritePool::spawn(&arguments);
}

FlyingCoins::~FlyingCoins()
{
    current = NULL;
}

FlyingCoins::FlyingCoins()
{
    timer = 0;
    current = this;
}

void FlyingCoin::draw()
{
    Vec2 place = position;
    VersusGame::drawCoin(place.x >> 12, place.y >> 12, ON_BOTH, OWN_PRIORITY);
}

void FlyingCoin::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        if (count > 0)
            Bettor::players[player]->addToBet(1);
        else
            Bettor::players[player]->addCoins(1);
        remove();
        used = false;
    }
    if (count > 1 && timer == FLIGHT_FRAMES - COIN_DISTANCE) {
        FlyingCoins::current->spawn(start, player, count - 1);
        FlyingCoins::current->timer = FLIGHT_FRAMES + 1;
        Sound::playGameSFX(Sound::SFX_MGM_COIN_BET);
    }
    if (count >= 0)
        Math::lerp(position, getBetPosition(player), speed);
    else
        Math::lerp(position, getCoinsPosition(player), speed);
}

void FlyingCoin::setup(Vec2 position, s16 player, s16 count)
{
    start = position;
    this->position.x = position.x;
    this->position.y = position.y;
    this->player = player;
    this->count = count;
    used = true;
    timer = FLIGHT_FRAMES;
    Vec2 distance;
    if (count >= 0)
        distance = getBetPosition(this->player).sub(this->position);
    else
        distance = getCoinsPosition(this->player).sub(this->position);
    step = distance.div(FX32(FLIGHT_FRAMES));
    speed = FX_Div(distance.length(), FX32(FLIGHT_FRAMES));
}

void FlyingCoin::spawn(const void* arguments)
{
    const Arguments* values = (const Arguments*)arguments;
    setup(values->position, values->player, values->count);
}

Vec2 FlyingCoin::getBetPosition(s32 player)
{
    Vec2 position = Bettor::players[player]->getBetPosition();
    if (Bettor::players[player]->side == ON_UPPER)
        position.y -= FX32(getScreenGap()) + FX32(GX_LCD_HEIGHT);
    return position;
}

Vec2 FlyingCoin::getCoinsPosition(s32 player)
{
    Vec2 position = Bettor::players[player]->getCoinsPosition();
    if (Bettor::players[player]->side == ON_UPPER)
        position.y -= FX32(getScreenGap()) + FX32(GX_LCD_HEIGHT);
    return position;
}

// ---------------------------------------------------------------- a player

Vec2 Bettor::getNamePosition()
{
    return namePosition;
}

Vec2 Bettor::getBetPosition()
{
    return betPosition;
}

Vec2 Bettor::getRaisePosition()
{
    Vec2 position = raisePosition;
    position.y += slide;
    return position;
}

Vec2 Bettor::getCoinsPosition()
{
    return coinsPosition;
}

void Bettor::fold(s32 minimumBet)
{
    if (bet < minimumBet) {
        s32 missing = minimumBet - bet;
        bet += missing;
        pot += missing;
        coins -= missing;
    }
    if (bet > highestBet)
        highestBet = bet;
    folded = true;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN);
}

void Bettor::pay(s32 count)
{
    if (count > coins)
        count = coins;
    FlyingCoins::flyToBet(getCoinsPosition(), player, count, side);
    coins -= count;
}

void Bettor::payOrBuzz(s32 count)
{
    if (coins == 0) {
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        return;
    }
    if (count > coins)
        count = coins;
    FlyingCoins::flyToBet(getCoinsPosition(), player, count, side);
    coins -= count;
}

void Bettor::takeFromBet(s32 count)
{
    Math::stepFx<s32>(bet, 0, count);
    Math::stepFx<s32>(pot, 0, count);
}

void Bettor::addToBet(s32 count)
{
    Math::stepFx<s32>(bet, BET_LIMIT, count);
    Math::stepFx<s32>(pot, BET_LIMIT, count);
    if (bet > highestBet)
        highestBet = bet;
}

void Bettor::takeCoins(s32 count)
{
    Math::stepFx<s32>(coins, -BET_LIMIT, count);
}

void Bettor::addCoins(s32 count)
{
    Math::stepFx<s32>(coins, BET_LIMIT, count);
}

s32 Bettor::getBet()
{
    return bet;
}

s32 Bettor::getCoins()
{
    return coins;
}

void Bettor::draw()
{
    Vec2 coinsPlace = getCoinsPosition();
    s32 coinsX = coinsPlace.x >> 12;
    s32 coinsY = coinsPlace.y >> 12;
    Vec2 betPlace = getBetPosition();
    s32 betX = betPlace.x >> 12;
    s32 betY = betPlace.y >> 12;
    Vec2 namePlace = getNamePosition();
    s32 nameX = namePlace.x >> 12;
    s32 nameY = namePlace.y >> 12;

    if (!nameBlinks || (Math::frameCounter & BLINK))
        VersusGame::drawPlayerName(player, nameX, nameY, side, OWN_PRIORITY);

    if (active && !folded && player == Net::localAid) {
        if (canRaise()) {
            Vec2 raisePlace = getRaisePosition();
            s32 x = raisePlace.x >> 12;
            s32 y = raisePlace.y >> 12;
            if (Math::frameCounter & BLINK)
                drawPictureOnLower(raiseButtonPictures[0], x, y, OWN_PALETTE, OWN_PRIORITY);
            else
                drawPictureOnLower(raiseButtonPictures[1], x, y, OWN_PALETTE, OWN_PRIORITY);
            drawPictureOnLower(raiseButtonPictures[2], x, y, OWN_PALETTE, OWN_PRIORITY);
        }
        const GXOamAttr* doneButton;
        if (App::region == 'J')
            doneButton = japaneseHoldButtonPicture;
        else
            doneButton = canFold ? smallDrawButtonPictures[0] : smallDrawButtonPictures[1];
        drawPictureOnLower(doneButton, BUTTON_X, (slide >> 12) + DONE_BUTTON_Y, OWN_PALETTE, OWN_PRIORITY);
        if (canFold) {
            drawPictureOnLower(foldButtonPicture, BUTTON_X, (slide >> 12) + FOLD_BUTTON_Y, OWN_PALETTE,
                               OWN_PRIORITY);
        }
    }

    if (showsBet) {
        VersusGame::drawCoin(betX, betY, side, OWN_PRIORITY);
        if (bet <= MAX_LARGE_NUMBER) {
            VersusGame::drawNumber(betX + 18, betY, bet, side, OWN_PRIORITY, VersusGame::LEFT_ALIGNED,
                                   VersusGame::YELLOW_DIGITS);
        } else {
            VersusGame::drawSmallNumber(betX + 12, betY, bet, side, OWN_PRIORITY, VersusGame::LEFT_ALIGNED,
                                        VersusGame::YELLOW_SMALL_DIGITS);
        }
    }

    if (!coinsBlink || (Math::frameCounter & BLINK)) {
        VersusGame::drawCoin(coinsX, coinsY, side, OWN_PRIORITY);
        if (coins > MAX_LARGE_NUMBER) {
            VersusGame::drawSmallNumber(coinsX + 12, coinsY, coins, side, OWN_PRIORITY, VersusGame::LEFT_ALIGNED,
                                        VersusGame::YELLOW_SMALL_DIGITS);
        } else if (coins >= 0) {
            VersusGame::drawNumber(coinsX + 18, coinsY, coins, side, OWN_PRIORITY, VersusGame::LEFT_ALIGNED,
                                   VersusGame::YELLOW_DIGITS);
        } else {
            drawSpriteOn(VersusGame::pictures[VersusGame::YELLOW_MINUS], coinsX + 14, coinsY, side, OWN_PRIORITY);
            VersusGame::drawNumber(coinsX + 26, coinsY, -coins, side, OWN_PRIORITY, VersusGame::LEFT_ALIGNED,
                                   VersusGame::YELLOW_DIGITS);
        }
    }
}

static inline bool isWithin(s32 distance, s32 size)
{
    return (distance < 0 ? -distance : distance) < size;
}

void Bettor::update()
{
    if (!active || !Math::stepFx<s32>(slide, 0, FX32(8)))
        return;
    if (folded) {
        if (Math::stepFx<s32>(foldTimer, 0, 1)) {
            doneCount++;
            done = true;
        }
        return;
    }

    if (!Touch::isPressed(Touch::consoles[player]))
        return;
    s32 x = Touch::consoles[player].x;
    s32 y = Touch::consoles[player].y;
    if (canRaise() && isWithin(x - (raisePosition.x >> 12), RAISE_BUTTON_WIDTH)
        && isWithin(y - (raisePosition.y >> 12), RAISE_BUTTON_HEIGHT)) {
        highestBet++;
        Sound::playGameSFX(Sound::SFX_MGM_COIN_BET);
        raises++;
        canFold = false;
        if (getCoins() == 0 || raises == maxRaises) {
            doneCount++;
            payOrBuzz(highestBet - bet);
            done = true;
        }
    } else if (isWithin(x - BUTTON_X, BUTTON_WIDTH) && isWithin(y - DONE_BUTTON_Y, BUTTON_HEIGHT)) {
        if (highestBet > bet && FlyingCoins::current->areAllThere())
            payOrBuzz(highestBet - bet);
        doneCount++;
        done = true;
    } else if (canFold && isWithin(x - BUTTON_X, BUTTON_WIDTH) && isWithin(y - FOLD_BUTTON_Y, BUTTON_HEIGHT)) {
        fold(1);
        showBanner(Banner::OUT, 128, getCoinsPosition().y >> 12, side, OWN_PRIORITY, Banner::SLIDE_IN);
        foldTimer = FOLD_FRAMES;
    }
}

void Bettor::reset()
{
    bet = 0;
    maxRaises = MAX_RAISES;
    folded = false;
    side = ON_LOWER;
    nameBlinks = false;
    coinsBlink = false;
    active = false;
    canFold = false;
}

void Bettor::setup(s32 coins, s32 player)
{
    players[player] = this;
    this->player = player;
    this->coins = coins;
    bet = 0;
    nameBlinks = false;
    coinsBlink = false;
    active = false;
    showsBet = true;
}

}
