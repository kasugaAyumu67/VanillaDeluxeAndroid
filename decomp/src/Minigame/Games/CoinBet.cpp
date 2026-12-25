// ov128
#include "Minigame/CoinBet.hpp"
#include "Math/Math.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define COINS_X FX32(12)                // the player's coins
#define COINS_Y FX32(12)
#define COINS_RIGHT 64                  // where a touch bets one of them
#define COINS_BOTTOM 80
#define MIDDLE_X FX32(128)
#define BET_Y ((-getScreenGap() - 16) << 12)

#define HOP_FRAMES 20
#define WIN_COLUMNS 5                   // the coins come in rows
#define END_FRAMES 60

const s32 hopFrames = HOP_FRAMES;

// ---------------------------------------------------------------- BetCoin

inline void BetCoin::setSpeed(fx32 part)
{
    Vec2 step = target.sub(position).mul(part);
    speed.x = step.x;
    speed.y = step.y;
    if (speed.x < 0)
        speed.x = -speed.x;
    if (speed.y < 0)
        speed.y = -speed.y;
}

inline bool BetCoin::isThere()
{
    Vec2 way = target.sub(position);
    return way.x == 0 && way.y == 0;
}

void BetCoin::updateWin()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;
    updateMove();
    if (isThere() && Math::step<s16>(timer, 0, 1)) {
        Sound::playGameSFX(Sound::SFX_MGM_COIN_GET);
        OnePlayerGame::giveCoins(1);
        Math::stepFx<s32>(CoinBet::coinsToWin, 0, 1);
        remove();
    }
}

void BetCoin::startWin(const Vec2& from)
{
    position.x = from.x;
    position.y = from.y;
    timer = 0;
    visible = true;
    target.x = COINS_X;
    target.y = COINS_Y;
    setSpeed(FX32(1.0 / 16));
    updateFunction = &BetCoin::updateWin;
}

void BetCoin::updateReturn()
{
    updateMove();
    if (isThere()) {
        Math::stepFx<s32>(CoinBet::bet, 0, 1);
        OnePlayerGame::giveCoins(1);
        remove();
    }
}

void BetCoin::startReturn()
{
    target.x = COINS_X;
    target.y = COINS_Y;
    setSpeed(FX32(3.0 / 64));
    updateFunction = &BetCoin::updateReturn;
}

// Up, slower and slower.
inline void BetCoin::hop()
{
    position.y += FX_Mul(-((timer - hopFrames / 2) << 12) / hopFrames - FX32(0.375), FX32(4));
    if (Math::step<s16>(timer, 0, 1)) {
        Math::stepFx<s32>(CoinBet::bet, 0, 1);
        remove();
    }
}

void BetCoin::updateTakeEnd()
{
    hop();
}

void BetCoin::updateTake()
{
    updateMove();
    if (isThere())
        updateFunction = &BetCoin::updateTakeEnd;
}

void BetCoin::startTake()
{
    OnePlayerGame::takeCoins(1);
    visible = true;
    position.x = COINS_X;
    position.y = COINS_Y;
    target.x = MIDDLE_X;
    target.y = BET_Y;
    setSpeed(FX32(3.0 / 64));
    timer = HOP_FRAMES;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_LOST);
    updateFunction = &BetCoin::updateTake;
}

void BetCoin::updateLoseEnd()
{
    hop();
}

void BetCoin::updateLose()
{
    updateMove();
    if (isThere())
        updateFunction = &BetCoin::updateLoseEnd;
}

void BetCoin::startLose()
{
    target.x = MIDDLE_X;
    setSpeed(FX32(3.0 / 64));
    timer = HOP_FRAMES;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_LOST);
    updateFunction = &BetCoin::updateLose;
}

void BetCoin::startMove(const Vec2& target)
{
    visible = true;
    position.x = COINS_X;
    position.y = COINS_Y;
    this->target.x = target.x;
    this->target.y = target.y;
    setSpeed(FX32(1.0 / 16));
    if (updateFunction != &BetCoin::updateMoveBack)
        OnePlayerGame::takeCoins(1);
    updateFunction = &BetCoin::updateMove;
}

void BetCoin::hide()
{
    visible = false;
}

void BetCoin::updateMoveBack()
{
    updateMove();
    if (isThere()) {
        OnePlayerGame::giveCoins(1);
        hide();
        updateFunction = &BetCoin::updateMove;
    }
}

void BetCoin::updateMove()
{
    Math::stepFx<fx32>(position.x, target.x, speed.x);
    Math::stepFx<fx32>(position.y, target.y, speed.y);
}

void BetCoin::draw()
{
    if (visible)
        OnePlayerGame::drawCoin(position.x >> 12, position.y >> 12, ON_BOTH, OWN_PRIORITY);
}

void BetCoin::update()
{
    (this->*updateFunction)();
}

void BetCoin::remove()
{
    hide();
    timer = 0;
    updateFunction = &BetCoin::updateMove;
}

BetCoin::~BetCoin()
{
}

BetCoin::BetCoin()
{
}

// ---------------------------------------------------------------- CoinBet

namespace CoinBet {

#define USUAL_MAX_BET 5

s32 maxBet = USUAL_MAX_BET;
s32 showsChange = true;
u16 state;
s32 firstSound;                         // the coins that the player loses make one sound together
void (*updateFunction)();
s32 coinsToWin;
s32 timer;
s32 coinOnWay;                          // addCoin(): the next one has to wait
s32 lastLost;                           // the coin that has to be gone before it goes on
s32 bet;
s32 coinsLeft;                          // that have to start
s32 lastReturned;
s32 lastTaken;
s32 lastOne;
s32 locked;
s32 ante;
s32 changeVisible;
s32 change;                             // < 0: lost
s32 nextCoin;
BetCoin coins[MAX_BET_COINS];

static inline void finish()
{
    state = DONE;
    updateFunction = NULL;
}

void updateWinEnd()
{
    if (!Math::stepFx<s32>(timer, 0, 1))
        return;
    if (OnePlayerGame::getRecordKind() == RECORD_COINS)
        OnePlayerGame::setPoints(OnePlayerGame::getCoins());
    timer = 0;
    finish();
}

static inline void startWonCoins(bool first)
{
    s32 interval = 8;
    s32 count = coinsToWin;
    if (count > MAX_BET_COINS) {
        count = MAX_BET_COINS;
        interval /= 2;
    }
    s32 delay = 0;
    for (s32 i = 0; i < count; i++) {
        Vec2 from;
        s32 x = FX32(16) * (i % WIN_COLUMNS);
        s32 y = -FX32(16) * (i / WIN_COLUMNS);
        from.y = BET_Y;
        from.x = FX32(96);
        if (coinsToWin < WIN_COLUMNS)
            from.x = (128 - (coinsToWin - 1) * 8) << 12;
        from.x += x;
        from.y += y;
        coins[i].startWin(from);
        if (first)
            coins[i].timer += delay;    // the same: it is 0
        else
            coins[i].timer = delay;
        delay += interval;
    }
    timer = 0;
}

void updateMoreWins()
{
    for (s32 i = 0; i < MAX_BET_COINS; i++) {
        if (coins[i].visible)
            return;
    }
    if (coinsToWin > 0) {
        startWonCoins(false);
        return;
    }
    timer = END_FRAMES;
    updateFunction = updateWinEnd;
}

void updateWin()
{
    if (!Math::stepFx<s32>(timer, 0, 1))
        return;
    startWonCoins(true);
    updateFunction = updateMoreWins;
}

void win(s32 count)
{
    for (s32 i = 0; i < MAX_BET_COINS; i++)
        coins[i].hide();
    timer = 0;
    state = WINNING;
    coinsToWin = count;
    if (showsChange) {
        change = count;
        changeVisible = true;
    }
    updateFunction = updateWin;
}

void updateReturn()
{
    if (coinsLeft > 0) {
        if (!Math::stepFx<s32>(timer, 0, 1))
            return;
        coins[nextCoin].startReturn();
        lastReturned = nextCoin;
        Math::stepFx<s32>(nextCoin, 0, 1);
        if (!Math::stepFx<s32>(coinsLeft, 0, 1))
            timer = 12;
        return;
    }
    if (!coins[lastReturned].visible)
        finish();
}

void updateLoseEnd()
{
    if (Math::stepFx<s32>(timer, 0, 1))
        finish();
}

void updateLose()
{
    if (coinsLeft > 0 && OnePlayerGame::getCoins() != 0) {
        if (!Math::stepFx<s32>(timer, 0, 1))
            return;
        if (firstSound) {
            if (OnePlayerGame::getCoins() <= coinsLeft)
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN2);
            else
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN);
            firstSound = false;
        }
        coins[nextCoin].startTake();
        lastTaken = nextCoin;
        if (Math::stepFx<s32>(nextCoin, MAX_BET_COINS, 1))
            nextCoin = 0;
        if (!Math::stepFx<s32>(coinsLeft, 0, 1))
            timer = 16;
        return;
    }
    if (coins[lastTaken].visible)
        return;
    timer = END_FRAMES;
    updateFunction = updateLoseEnd;
}

void updateLoseBetEnd()
{
    if (Math::stepFx<s32>(timer, 0, 1))
        finish();
}

void updateLoseOne()
{
    if (coinsLeft > 0) {
        if (!Math::stepFx<s32>(timer, 0, 1))
            return;
        coins[nextCoin].startLose();
        if (firstSound) {
            if (OnePlayerGame::getCoins() == 0 && nextCoin == 0)
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN2);
            else
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN);
            firstSound = false;
        }
        lastOne = nextCoin;
        Math::stepFx<s32>(nextCoin, 0, 1);
        if (!Math::stepFx<s32>(coinsLeft, 0, 1))
            timer = 16;
        return;
    }
    if (coins[lastOne].visible)
        return;
    timer = END_FRAMES;
    updateFunction = updateLoseBetEnd;
}

void updateLoseBet()
{
    if (coinsLeft > 0) {
        if (!Math::stepFx<s32>(timer, 0, 1))
            return;
        coins[nextCoin].startLose();
        if (firstSound) {
            if (OnePlayerGame::getCoins() != 0)
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN);
            else
                Sound::playGameSFX(Sound::SFX_MGM_COIN_HYUN2);
            firstSound = false;
        }
        lastLost = nextCoin;
        Math::stepFx<s32>(nextCoin, 0, 1);
        if (!Math::stepFx<s32>(coinsLeft, 0, 1))
            timer = 16;
        return;
    }
    if (coins[lastLost].visible)
        return;
    timer = END_FRAMES;
    updateFunction = updateLoseBetEnd;
}

void returnBet()
{
    state = RETURNING;
    timer = 30;
    coinsLeft = bet;
    updateFunction = updateReturn;
}

void loseOne()
{
    state = LOSING;
    timer = 0;
    coinsLeft++;
    firstSound = true;
    updateFunction = updateLoseOne;
}

void lose(s32 count)
{
    state = LOSING;
    timer = 0;
    coinsLeft = count;
    if (showsChange) {
        change = -count;
        changeVisible = true;
    }
    firstSound = true;
    updateFunction = updateLose;
}

void loseBet()
{
    state = LOSING;
    timer = 0;
    coinsLeft = bet;
    if (showsChange) {
        change = -bet;
        changeVisible = true;
    }
    firstSound = true;
    updateFunction = updateLoseBet;
}

static inline Vec2 getPlace(s32 coin)
{
    return Vec2((coin * 16 + 8) << 12, BET_Y);
}

void updateBet()
{
    if (nextCoin >= bet)
        return;
    if (nextCoin < ante) {
        if (!Math::stepFx<s32>(timer, 0, 1))
            return;
        coins[nextCoin].startMove(getPlace(nextCoin));
        Sound::playGameSFX(Sound::SFX_MGM_COIN_AUTOBET);
        timer = 24;
        if (nextCoin == bet - 1) {
            coinOnWay = false;
            finish();
        } else {
            nextCoin++;
        }
        return;
    }
    coins[nextCoin].startMove(getPlace(nextCoin));
    coinOnWay = false;
    if (nextCoin == bet - 1)
        finish();
    else
        nextCoin++;
}

void updateRaise()
{
    if (nextCoin >= bet || !Math::stepFx<s32>(timer, 0, 1))
        return;
    coins[nextCoin].startMove(getPlace(nextCoin));
    Sound::playGameSFX(Sound::SFX_MGM_COIN_AUTOBET);
    if (nextCoin == bet - 1) {
        finish();
    } else {
        nextCoin++;
        timer = 24;
    }
}

void addCoin()
{
    if (OnePlayerGame::getCoins() == 0 || locked || bet >= maxBet) {
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        return;
    }
    if (coinOnWay)
        return;
    coinOnWay = true;
    Math::stepFx<s32>(bet, maxBet, 1);
    nextCoin = bet - 1;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_BET);
    updateFunction = updateBet;
}

void start(s32 ante)
{
    maxBet = USUAL_MAX_BET;
    Math::stepFx<s32>(bet, USUAL_MAX_BET, ante);
    nextCoin = 0;
    CoinBet::ante = ante;
    coinOnWay = true;
    timer = 0;
    updateFunction = updateBet;
}

void raise(s32 count)
{
    if (locked)
        return;
    s32 coins = OnePlayerGame::getCoins();
    if (count > coins)
        count = coins;
    bet += count;
    Sound::playGameSFX(Sound::SFX_MGM_COIN_AUTOBET);
    updateFunction = updateRaise;
    locked = true;
}

void drawChange(s32 change);            // in the middle of the lower screen

void draw()
{
    if (!locked && bet != 0) {
        if (Math::frameCounter & 0x10)
            drawPictureOnLower(betPictures[0], 20, 48, OWN_PALETTE, OWN_PRIORITY);
        else
            drawPictureOnLower(betPictures[1], 20, 48, OWN_PALETTE, OWN_PRIORITY);
        drawPictureOnLower(betPictures[2], 20, 48, OWN_PALETTE, OWN_PRIORITY);
    }
    if (changeVisible)
        drawChange(change);
    for (s32 i = 0; i < MAX_BET_COINS; i++)
        coins[i].draw();
}

void drawChange(s32 change)
{
    s32 count = change < 0 ? -change : change;
    const GXOamAttr* sign;
    s32 digits;
    if (change >= 0) {
        sign = OnePlayerGame::pictures[OnePlayerGame::RED_PLUS];
        digits = OnePlayerGame::RED_DIGITS;
    } else {
        sign = OnePlayerGame::pictures[OnePlayerGame::BLUE_MINUS];
        digits = OnePlayerGame::BLUE_DIGITS;
    }
    OnePlayerGame::drawCoin(110, 96, ON_LOWER, OWN_PRIORITY);
    drawSpriteOnLower(sign, 128, 96, NULL);
    OnePlayerGame::drawNumber(146, 96, count, ON_LOWER, OWN_PRIORITY, OnePlayerGame::LEFT_ALIGNED, digits);
}

void update()
{
    if (!locked && bet != 0) {
        const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
        if (Touch::isPressed(touch) && touch.x < COINS_RIGHT && touch.y < COINS_BOTTOM)
            addCoin();
    }
    for (s32 i = 0; i < MAX_BET_COINS; i++)
        coins[i].update();
    if (updateFunction != NULL)
        updateFunction();
}

void reset()
{
    for (s32 i = 0; i < MAX_BET_COINS; i++)
        coins[i].remove();
    nextCoin = 0;
    bet = 0;
    maxBet = USUAL_MAX_BET;
    coinsLeft = 0;
    coinsToWin = 0;
    timer = 0;
    state = IDLE;
    locked = false;
    coinOnWay = false;
    firstSound = false;
    change = 0;
    changeVisible = false;
    showsChange = false;
    updateFunction = NULL;
}

}

}
