#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayingCard.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

#define JACK_CARD_COUNT 208                     // four times 52 cards
#define JACK_LIMIT 21                           // more than that is a bust
#define JACK_BUST_COINS 5                       // what a player who is bust pays to the winners; the others the difference

// ov129, object 374: Luigi-Jack, which is Blackjack among the players. Everybody gets two cards, then those whose turn it
// is take more or stand. The players with the best hand get coins from all others. Three, five or seven rounds, or until
// somebody has no coins left.
class VersusLuigiJack : public VersusGame3D {
public:
    typedef void (VersusLuigiJack::*StateFunction)();

    // One that lies somewhere else on each console: its owner has it on the lower screen, the others above.
    class Card : public PlayingCard {
    public:
        Vec2 shownPosition;             // for the others
        s32 shownMoveFrames;
        Vec2 shownStep;
        Vec2 shownTarget;

        Card();
        ~Card();
        virtual Vec2 getPosition();
        virtual void onSetup();
        virtual void onUpdate();

        void moveShownTo(const Vec2& target, s32 frames);
    };
    CHECK_SIZEOF(Card, 0x7C);

    class Coin {                        // on its way from one player to another
    public:
        Vec2 position;
        Vec2 step;
        s32 frames;
        bool active;

        Coin() {}
        ~Coin() {}
        bool start(const Vec2& from, const Vec2& to, s32 frames);       // true
        void draw();
        void update();
        void clear();
    };
    CHECK_SIZEOF(Coin, 0x20);

    CasinoLuigi luigi;
    Card cards[JACK_CARD_COUNT];
    Card* deck[JACK_CARD_COUNT];                // shuffled; the next one comes first, NULL after the last one
    Card* hands[JACK_CARD_COUNT][4];            // by number and player, NULL after the last one
    Coin coin;
    StarterRoulette starterRoulette;
    s32 round;                          // from 0
    s32 cardCounts[4];                  // each player's
    s32 givenCards;                     // that have come to the players since luigi began to deal
    s16 dealtCards;                     // how many luigi has dealt
    s16 createdCards;
    s32 unk823C;                        // 4: a player that has no buttons
    s32 showTimer;                      // while all cards turn up
    s32 turn;                           // the player whose turn it is
    s32 shownTurn;
    s32 turnTimer;                      // until the next player's turn
    s32 coins[4];
    s32 payments[4][4];                 // what the first player gets from the second
    s32 payer;                          // of the coin on its way; -1: there is none
    s32 payee;
    s32 timer;                          // of several states
    s32 roundsWon[4];                   // whether each player has won this round
    s32 bannerTimer;                    // for "Round 1"
    s32 roundEndTimer;
    s32 blinkTimer;                     // while the winners' cards blink
    s32 resultFrames;                   // since the results are shown, 0: they aren't
    Vec2 playerPositions[4];            // of the names and coins
    s32 gameEndTimer;
    s16 roundCount;                     // rounds played
    fx32 totalX[4];                     // where each hand's total is
    fx32 totalTargetX[4];
    s32 standTimers[4];                 // with 21 or more: until the player stands without being asked
    bool stands[4];                     // the player takes no more cards
    bool showsTotal[4];
    bool showsHand[4];
    bool showsOthers;                   // the names and coins of the others, on the upper screen; without luigi
    bool draw;                          // nobody has won the round
    bool showsRound;
    s16 unk8344;                        // 1 while earnings is set
    s16 earnings;                       // what this console's player gets for the round, or pays when it is negative
    StateFunction updateFunction;

    VersusLuigiJack() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();            // 1
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusLuigiJack() {}
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual void onShuffle();           // empty

    void showTurn(s32 player);          // "It's your turn"
    void giveCard(s32 player);
    bool isStandPressed(s32 player);
    bool isHitPressed(s32 player);
    bool canPlay(s32 player);
    fx32 getRowY(s32 player);           // of the player's cards
    void drawEarnings();                // everybody's but this console's player's, on the upper screen
    void drawNoEarnings();
    void drawResults();                 // how much this console's player gets from the others, and why
    void drawRoundEnd();
    void drawCoins();
    void drawButtons();
    void drawPlayers();
    void drawHands();
    void updateCoins();
    void updateCards();
    Card* takeCard();
    s32 getTotal(s32 player);           // an ace counts 11 or 1
    bool isLuigiJack(s32 player);       // 21 with two cards
    void shuffleDeck(Card** cards, s32 count);
    void clearCoins();
    void setupCards();
    bool isAnotherRound();

    // The states: each start...() goes on with the update...() of the same name in the next frame.
    void updateNothing();
    void showWinner();
    void updateLastWait();
    void startLastWait();
    void updateGameEnd();
    void startGameEnd();
    void updateRoundEnd();
    void startRoundEnd();
    void updateReturning();
    void startReturning();
    void updatePaying();
    void startPaying();
    void updateMeeting();
    void startMeeting();
    void updateResults();
    void startResults();
    void updateBlinking();
    void startBlinking();
    void playResult();
    void findWinners();
    void updateShowing();
    void startShowing();
    void updatePlaying();
    void startPlaying();
    void updateDealing();
    void startDealing();
    void updateStarter();
    void startStarter();

    static Object* create();

    static const u32 archives[];

private:
    void moveCard(Card* card, s32 player, s32 x);
    bool isEveryoneDone();
    void stand();
    bool isButtonPressed(s32 player, s32 y);
    void drawTimes(s32 x, s32 y, s32 winner);
};
CHECK_SIZEOF(VersusLuigiJack, 0x8350);

inline bool isSet(const VersusLuigiJack::StateFunction& function) { return *(const u32*)&function != 0; }

extern GameProfile versusLuigiJackProfile;

}
