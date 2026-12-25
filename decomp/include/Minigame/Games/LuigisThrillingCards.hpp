#pragma once

#include "Minigame/Betting.hpp"
#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayingCard.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

// Object 379, ov129: Luigi's Thrilling Cards for two to four players. Everybody gets one playing card and sees only those of
// the others. The players take turns at betting coins or dropping out, then the highest card wins all bets. The ace is the
// highest number; the suit decides between two of the same. After 3, 5 or 7 rounds, or when somebody has no coins left,
// whoever has the most coins wins.
class LuigisThrillingCards : public VersusGame3D {
public:
    typedef void (LuigisThrillingCards::*StateFunction)();

    enum { CARD_COUNT = CARD_SUIT_COUNT * CARD_NUMBER_COUNT, MAX_FLYING_COINS = 32 };

    class Card {
    public:
        enum State {
            NONE,
            DEALT,                      // comes from the deck
            DOWN,
            CHOSEN,                     // these two are never used: only the cards of Picture Poker are chosen
            REPLACED,
            SHOWN = 6,                  // this console's own at the end of the round
            LEAVING                     // to the left
        };

        Vec2 position;                  // x of the middle, y of the upper edge
        Vec2 home;                      // where it goes
        Vec2 speed;                     // from the deck
        Vec2 destination;               // while it is LEAVING
        Vec2 offset;                    // the player's place on the upper screen
        fx32 turned;                    // 0 to FX32(4): face up
        s32 player;
        s16 delay;                      // frames until it moves
        u8 blinks;                      // it has won
        u8 card;                        // 0 to 51
        u8 number;                      // 0 (the ace) to 12
        u8 suitValue;                   // 0 to 3, the best
        u8 state;                       // State
        u8 faceUp;
        u8 shown;                       // to its player
        u8 unk51;                       // 0

        Card() {}
        ~Card() {}
        virtual void draw(const Vec2& offset);
        virtual void update();
        virtual fx32 getDeckY();        // where it comes from

        void setup(const Vec2& home, s32 player);
        void reset();
        void leave();
        s32 getValue() const { return number == 0 ? CARD_NUMBER_COUNT - 1 : number - 1; }

        // The deck, a bit for each card.
        static void resetDeck(s32 unused);      // the game has the 5 of Picture Poker here
        static u8 drawFromDeck();
        static u64 discards;            // go back into the deck when it is empty; there are never any
        static u64 deck;

    private:
        void startFromDeck();
        bool moveHome();                // true once it is there
        void pick();
    };
    CHECK_SIZEOF(Card, 0x54);

    // A player's name, coins and bet: they move at the end of the game.
    class Purse : public Bettor {
    public:
        Vec2 offset;
        Vec2 targetOffset;
        fx32 speed;

        Purse() {}
        ~Purse() {}
        virtual void setup(s32 coins, s32 player);
        virtual void fold(s32 minimumBet);
        virtual Vec2 getCoinsPosition();
        virtual Vec2 getRaisePosition();
        virtual Vec2 getBetPosition();
        virtual Vec2 getNamePosition();

        void moveTo(Vec2 place);        // of the name, in 32 frames

        // For all players' together.
        static bool payWinners(Purse* purses, s16& endDelay);   // true once all is paid
        static bool move(Purse* purses);        // true once all are there
    };
    CHECK_SIZEOF(Purse, 0x90);

    StateFunction updateFunction;
    s32 unk984[2];
    FlyingCoin coins[MAX_FLYING_COINS];
    FlyingCoins flyingCoins;
    StarterRoulette roulette;
    CasinoLuigi luigi;
    Card cards[5];                      // the last one isn't used
    Purse purses[4];
    s32 roundCount;
    Vec2 ownOffset;                     // of this console's card, which moves up at the end of the round
    s16 playedRounds;
    s16 round;                          // from 0
    s16 roundVisible;
    s16 timer;                          // of the current state, in frames
    s16 endDelay;                       // see Purse::payWinners()
    s16 unk1A1E;                        // 0
    s16 unk1A20;
    s16 dealtCards;                     // to each player
    s16 unk1A24[4];
    s16 frames;                         // never read
    s16 unk1A2E;
    s16 gainVisible;
    s16 gain;                           // coins that this console's player wins or loses in this round

    LuigisThrillingCards() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~LuigisThrillingCards() {}
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual void onShuffle();

    static Object* create();

    void drawTurnHint();
    bool isBettingOpen();               // somebody still has to bet or drop out
    bool hasNextRound();
    u8 getTurnPlayer() const { return firstPlayer + turn & 3; }
    bool isInState(StateFunction function) const { return updateFunction == function; }

    // The states, from the last to the first.
    void updateEnd();
    void startEnd();
    void updatePursesUp();
    void startPursesUp();
    void updateNothing();
    void endRound();
    void updatePaying();
    void startPaying();
    void updateRating();
    void startRating();
    void updateShowing();
    void startShowing();
    void updateShowdown();
    void startShowdown();
    void updateCardUp();
    void startCardUp();
    void updateTurn();
    bool startNextTurn();               // true: that was the last one
    void updateDealing();
    void startDealing();
    void updateRoulette();
    void startRoulette();

    static s32 turnCount;               // in this round
    static s32 turn;                    // the same from 0 to 3, also of those who aren't there
    static s32 turnBanner;              // Banner::Kind

private:
    bool hasMostCoins(s32 player);
    void showLuigi();                   // on the upper screen, instead of the table with the other players' cards
    void showTable();
};
CHECK_SIZEOF(LuigisThrillingCards, 0x1A34);

extern GameProfile luigisThrillingCardsProfile;

}
