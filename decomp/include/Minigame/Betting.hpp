#pragma once

#include "Minigame/ScreenPicture.hpp"
#include "Minigame/SpritePool.hpp"
#include "Net/Net.hpp"

// ov129: the coins in the games with bets (Picture Poker, Luigi-Jack).
namespace Minigame {

#define MAX_RAISES 5
#define BET_LIMIT 9999

// Coins that fly from a player's own coins to the bet or back, one after the other.
class FlyingCoin : public PooledSprite {
public:
    struct Arguments {
        Vec2 position;
        s16 player;
        s16 count;
    };

    Vec2 start;
    Vec2 step;                          // not used: they fly with speed
    fx32 speed;
    s16 player;
    s16 count;                          // > 0: to the bet, with count - 1 more behind it; < 0: one to the player's coins

    FlyingCoin() {}
    ~FlyingCoin() {}
    virtual void spawn(const void* arguments);
    virtual void update();
    virtual void draw();
    virtual void setup(Vec2 position, s16 player, s16 count);

    static Vec2 getBetPosition(s32 player);     // these two as if everything were on the lower screen
    static Vec2 getCoinsPosition(s32 player);
};
CHECK_SIZEOF(FlyingCoin, 0x40);

class FlyingCoins : public SpritePool {
public:
    s32 timer;                          // until all have arrived

    FlyingCoins();
    ~FlyingCoins();
    void update();
    void spawn(Vec2 position, s16 player, s16 count);
    bool areAllThere() const { return timer == 0; }

    static FlyingCoins* current;

    // side: ScreenSide, where position is. The coins are counted as they arrive.
    static void flyToBet(Vec2 position, s16 player, s16 count, s32 side);
    static void flyToPlayer(Vec2 position, s16 player, s16 count, s32 side);
};
CHECK_SIZEOF(FlyingCoins, 0x110);

// A player's coins and bet, with the buttons for the player of this console. The games' own classes change the places.
class Bettor {
public:
    Vec2 raisePosition;                 // the button "BET!"
    Vec2 betPosition;
    Vec2 coinsPosition;
    Vec2 namePosition;
    fx32 slide;                         // the buttons come from above
    s32 active;                         // the game sets it when the player may bet, and clears done
    s32 done;                           // the bet is made
    s32 folded;
    s32 canFold;                        // there is a button for it, until the player raises
    s32 nameBlinks;
    s32 coinsBlink;
    s32 showsBet;
    s32 unk54;
    s32 coins;                          // can be less than 0
    s32 bet;
    s32 raises;
    s32 maxRaises;
    s32 side;                           // ScreenSide: where the player's things are
    s32 foldTimer;
    u8 player;

    virtual void setup(s32 coins, s32 player);
    virtual void fold(s32 minimumBet);
    virtual Vec2 getCoinsPosition();
    virtual Vec2 getRaisePosition();
    virtual Vec2 getBetPosition();
    virtual Vec2 getNamePosition();

    Bettor() {}
    ~Bettor() {}
    void reset();                       // for the next round: all but the coins
    void update();
    void draw();
    void pay(s32 count);                // coins fly to the bet
    void payOrBuzz(s32 count);          // a sound says when there are none left
    void takeFromBet(s32 count);        // these four change the numbers at once
    void addToBet(s32 count);
    void takeCoins(s32 count);
    void addCoins(s32 count);
    s32 getBet();
    s32 getCoins();

    bool canRaise() const
    {
        return doneCount < Net::connectedConsoleCount && highestBet < bet + coins && raises < maxRaises;
    }

    static s32 highestBet;              // the others have to pay as much
    static s32 pot;                     // all bets together
    static s32 doneCount;               // the players whose bet is made
    static s32 winners[4];              // of the round, 1 or 0
    static Bettor* players[4];
};
CHECK_SIZEOF(Bettor, 0x74);

extern GXOamAttr* raiseButtonPictures[3];               // "BET!" in two colors, and what is behind both
extern GXOamAttr* foldButtonPicture;
extern GXOamAttr* japaneseHoldButtonPicture;            // instead of smallDrawButtonPictures

}
