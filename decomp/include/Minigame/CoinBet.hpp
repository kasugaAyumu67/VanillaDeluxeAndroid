#pragma once

#include "Math/Vec.hpp"

// ov128: the coins that fly between the player's coins at the top left of the lower screen and the lower end of the
// upper screen, where the bet lies: in the three games about coins (Memory Match, Picture Poker, Pair-a-Gone). They
// change the current game's coins as they start or arrive.
namespace Minigame {

#define MAX_BET_COINS 20

class BetCoin {
public:
    typedef void (BetCoin::*Function)();

    Function updateFunction;
    Vec2 position;                      // for drawSpriteOn(ON_BOTH)
    Vec2 target;
    Vec2 speed;                         // per frame, > 0
    s16 timer;                          // win: until it starts; take and lose: of the hop at the end
    u8 visible;

    BetCoin();
    ~BetCoin();
    void update();                      // both every frame
    void draw();
    void hide();
    void remove();                      // hidden and nothing left to do

    void startMove(const Vec2& target); // from the player's coins to a place of the bet; costs a coin
    void updateMove();
    void updateMoveBack();              // to the player's coins; nothing starts it
    void startWin(const Vec2& from);    // to the player's coins
    void updateWin();
    void startReturn();                 // the bet: back to the player's coins
    void updateReturn();
    void startTake();                   // from the player's coins to the upper screen, where it is gone
    void updateTake();
    void updateTakeEnd();
    void startLose();                   // the bet: to the middle, where it is gone
    void updateLose();
    void updateLoseEnd();

private:
    void setSpeed(fx32 part);           // of the way
    bool isThere();
    void hop();
};
CHECK_SIZEOF(BetCoin, 0x30);

namespace CoinBet {

enum State {
    IDLE,
    DONE,                               // all coins have arrived: the game goes on
    LOSING,
    WINNING,
    RETURNING
};

extern u16 state;                       // State
extern s32 coinsToWin;                  // that haven't arrived yet
extern s32 bet;                         // how many coins
extern s32 locked;                      // the player can't bet any more
extern s32 showsChange;                 // win() and lose() show the number of coins in the middle; reset() clears it
extern s32 changeVisible;

void reset();                           // no bet, no coins
void update();                          // both every frame; a touch of the player's coins bets one more
void draw();

void start(s32 ante);                   // so many coins at once, then up to 5
void addCoin();                         // one more
void raise(s32 count);                  // so many more at once, as far as there are coins; then it is locked

void win(s32 count);
void lose(s32 count);                   // of the player's coins
void loseBet();
void loseOne();                         // the last coin of the bet
void returnBet();

}

}
