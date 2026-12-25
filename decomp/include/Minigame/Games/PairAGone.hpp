#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Object 351, ov128: Pair-a-Gone. Twenty cards of the deck lie open on the table, in rows of five; two of a kind that
// touch each other, also at a corner, go away. The others move up and new ones come from the deck. All cards gone: the
// reward and a star. No pair left: every card that is still there costs a coin.
class PairAGone : public OnePlayerGame3D {
public:
    enum {
        MAX_CARDS = 80,
        TABLE_CARDS = 20,
        COLUMNS = 5,
        KIND_COUNT = 8,
        FRAME_COUNT = 5
    };

    enum Step {
        NO_STEP,
        BEGIN,
        DEAL,
        PLAY,
        OVER,
        PAY,
        COUNT_CARDS,                    // the cards that are left go away, one for each coin
        CLEAR_TABLE,
        CLEARED
    };

    // A list in the order of the deck: only the first cards are on the table.
    class Card {
    public:
        enum State {
            IN_DECK,
            COMES,                      // from the deck, once others have made room
            LIES,
            CHOSEN,                     // blinks
            MOVES,                      // to another place, or there for the first time
            LEAVES
        };

        Card* prev;
        Card* next;
        Vec2 position;                  // the upper left corner
        Vec2 target;
        Vec2 speed;
        fx32 frame;                     // FX32(4): it is open
        s16 delay;
        s16 index;                      // its place
        u8 kind;                        // 0 to KIND_COUNT - 1: MemoryMatch::CardKind without NO_KIND
        u8 state;                       // State
        u8 visible;

        Card();
        ~Card();

        virtual void draw();
        virtual void update(s32 index);         // index: where it is in the list now

        bool isTouched() const;
        bool isPair(const Card* other) const;
        void leave(s32 index);
        void moveTo(s32 index);
        void setup(s32 index);

        static void updateAll();
        static void clearTable();
        static u8 drawKind();                   // one of those that are left
        static bool isReady();                  // everything has come to rest
        static bool isBusy();                   // the opposite
        static bool hasPair();
        static void deal(Card* cards);          // more and more cards with the stars
        static void drawDeck();                 // how many cards it still has

        static s32 touchable;                   // the player's turn
        static s32 reward;                      // coins
        static fx32 shownCards;                 // the cards that get updated: at first they come one after the other
        static s32 deckCards;
        static s32 cardsLeft;                   // with those on the table
        static s32 kindsLeft[KIND_COUNT];       // the cards of each kind that drawKind() has not given away
        static s16 vanishTimer;                 // of the chosen pair
        static Card* lastCard;                  // on the table
        static s32 kindCount;
        static Card* secondCard;                // chosen ones
        static Card* firstCard;
        static s32 cardsPerKind;
        static Card* cards;                     // the list
        static s32 movingCards;

    private:
        void append(Card* list);
        void remove();

        static const u16 frames[KIND_COUNT + 1][FRAME_COUNT];
        static GXOamAttr* pictures[];
    };
    CHECK_SIZEOF(Card, 0x3C);

    CasinoLuigi luigi;
    Card cards[MAX_CARDS];
    s16 step;                           // Step
    s16 timer;
    s16 unk4410;
    s16 dealtCards;                     // counted by Luigi: rows here; COUNT_CARDS: the cards that are gone

    PairAGone() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~PairAGone();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);

    static Object* create();
};
CHECK_SIZEOF(PairAGone, 0x4414);

extern GameProfile pairAGoneProfile;

}
