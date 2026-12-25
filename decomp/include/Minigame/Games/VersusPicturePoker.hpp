#pragma once

#include "Minigame/Betting.hpp"
#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

// Object 372, ov129: Picture Poker for two to four players. Everybody gets five cards and sees only their own. One after the
// other they may exchange some of them once, then all are shown. The best hand wins coins from each of the others, more for a
// better one. After 3, 5 or 7 rounds, or when somebody has no coins left, whoever has the most coins wins.
class VersusPicturePoker : public VersusGame3D {
public:
    typedef void (VersusPicturePoker::*StateFunction)();

    enum { HAND_SIZE = 5, MAX_FLYING_COINS = 32 };

    // What is on a card, from the worst to the best.
    enum PictureNumber { CLOUD, MUSHROOM, FLOWER, LUIGI, MARIO, STAR, PICTURE_COUNT };

    // In the order of the banners from Banner::JUNK on.
    enum Rank {
        JUNK,
        ONE_PAIR,
        TWO_PAIRS,
        THREE_OF_A_KIND,
        FULL_HOUSE,
        FOUR_OF_A_KIND,
        FIVE_OF_A_KIND,
        RANK_COUNT
    };

    class Hand;

    class Card {
    public:
        enum State {
            NONE,
            DEALT,                      // comes from the deck
            DOWN,                       // in the hand
            CHOSEN,                     // to be exchanged: a bit higher
            THROWN,
            REPLACED,                   // the new one comes
            GONE,                       // thrown away, waits for the new one
            SORTING,
            SORTED,
            SHOWN,
            LEAVING                     // to the left
        };

        Vec2 position;                  // in the hand, the upper left corner
        Vec2 home;                      // its place in the hand
        Vec2 speed;                     // from the deck
        Vec2 destination;               // while it is SORTING or LEAVING
        fx32 turned;                    // 0 to FX32(4): face up
        Hand* hand;
        s32 blinks;                     // it decided who has the better hand
        s16 delay;                      // frames until it moves
        u8 picture;                     // PictureNumber
        u8 unk43[2];
        u8 state;                       // State
        u8 faceUp;
        u8 matched;                     // one of a pair or more

        Card() {}
        ~Card() {}
        virtual void draw(Vec2 offset);
        virtual void update();
        virtual fx32 getDeckY();        // where it comes from

        void setup(const Vec2& home, Hand* hand);
        void reset();
        void leave();
        void sortTo(s32 place);         // in the hand

        // The deck, which all players share.
        static void resetDeck(s32 count);       // of each picture
        static u8 drawFromDeck();               // PictureNumber
        static s32 deck[PICTURE_COUNT];
        static s32 discards[PICTURE_COUNT];     // go back into the deck when it is empty

        // For all cards of a hand.
        static s32 find(const Card* cards, s32 state);          // the first one, or -1
        static s32 count(const Card* cards, s32 state);
        static bool areAll(const Card* cards, s32 state);
        static bool areAllTurned(const Card* cards);            // face up
        static s32 compare(Card* cards, Card* others);          // 1: cards are better, 0: the same, -1. Those of the better
                                                                // hand that decided it blink from now on
        static s32 rate(const Card* cards, s16* pictures);      // Rank; pictures: of the pairs or more, up to two
        static bool sort(Card* cards);                          // pairs to the front; false: they already were
        static void show(Card* cards);

    private:
        void startFromDeck();
        bool moveHome();                // true once it is there
    };
    CHECK_SIZEOF(Card, 0x48);

    class Hand {
    public:
        Card* cards;
        Vec2 position;                  // in pixels, of its screen
        Vec2 target;
        s32 exchanging;                 // the button has been touched: the chosen cards go
        s32 decided;                    // the same
        s32 folded;                     // never set
        s32 canChoose;                  // the player's turn has begun
        s32 shown;                      // to the others
        s32 lost;
        s32 side;                       // ScreenSide: this console's is ON_LOWER, the others are ON_UPPER
        s16 dealtCards;                 // new ones from Luigi that have still to come
        u8 player;
        u8 rank;                        // Rank, once they are shown
        s16 pictures[2];                // see Card::rate()

        Hand() : cards(NULL), position(0, 0), target(0, 0) {}
        ~Hand() {}
        void setup(Card* cards, u8 player);
        void reset();
        void update();
        void draw();
        void leave();
        bool areAll(s32 state);         // Card::State
        bool isComplete();              // all face up
        void deal(s32 count);           // the card with this number is the next one, from 1
        bool checkButton();             // "Draw" or "Hold": true when the player touches it
        bool exchange(CasinoLuigi& luigi);      // true once the new cards are there
        bool sort();
        void show();
        s32 rate();
        s32 compare(const Hand& other);         // 1: this one is better, 0, -1
        s32 getWinningPictures();       // of the blinking cards, a bit for each
    };
    CHECK_SIZEOF(Hand, 0x40);

    // A player's name and coins: next to the hand, and they move around at the end of a round and of the game.
    class Purse : public Bettor {
    public:
        const Vec2* handPosition;
        Vec2 offset;
        Vec2 targetOffset;
        fx32 speed;

        Purse() : offset(0, 0) {}
        ~Purse() {}
        virtual void setup(s32 coins, s32 player);
        virtual Vec2 getCoinsPosition();
        virtual Vec2 getRaisePosition();
        virtual Vec2 getBetPosition();
        virtual Vec2 getNamePosition();

        void moveTo(Vec2 place);        // of the name, in 32 frames

        // For all players' together.
        static bool payWinners(Purse* purses, s16& coinDelay, s16& slideDelay);        // true once all is paid
        static bool move(Purse* purses);        // true once all are there
    };
    CHECK_SIZEOF(Purse, 0x94);

    StateFunction updateFunction;
    s32 unk984[2];
    FlyingCoin coins[MAX_FLYING_COINS];
    FlyingCoins flyingCoins;
    CasinoLuigi luigi;
    StarterRoulette roulette;
    Card cards[4 * HAND_SIZE];
    Hand hands[4];
    Purse purses[4];
    s32 unk1F10;                        // 1 in this console's turn and at the end; never read
    s32 winningPictures;                // a bit for each: they blink in the list
    s32 roundCount;
    s16 playedRounds;
    s16 round;                          // from 0
    s16 roundVisible;
    s16 coinDelay;                      // see Purse::payWinners()
    s16 slideDelay;
    s16 timer;                          // of the current state, in frames
    s16 unk1F28;
    s16 dealtCards;                     // to each player
    s16 unk1F2C[4];
    s16 frames;                         // never read
    s16 unk1F36;
    s16 gainVisible[4];
    s16 gains[4];                       // coins that a player wins or loses in this round

    VersusPicturePoker() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusPicturePoker() {}
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual void onShuffle();

    static Object* create();

    void drawButton();
    void drawPictureList();
    bool isChoosing();                  // somebody has the turn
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
    void updateSorting();
    void startSorting();
    void updateShowdown();
    void startShowdown();
    void updateTurnsOver();
    void startTurnsOver();
    void updateExchange();
    void startExchange();
    void updateTurn();
    void startTurn();
    void updateDealing();
    void startDealing();
    void updateRoulette();
    void startRoulette();

    static void loadFoldButton();
    static void loadDrawButton();

    static s32 unk02121D98;             // 0
    static s32 turn;                    // the players' turns so far in this round, also of those who aren't there

private:
    bool hasMostCoins(s32 player);
    void showLuigi();                   // on the upper screen, instead of the table with the other players' cards
    void showTable();
};
CHECK_SIZEOF(VersusPicturePoker, 0x1F48);

extern GameProfile versusPicturePokerProfile;

}
