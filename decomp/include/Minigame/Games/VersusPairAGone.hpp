#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

#define PAIR_CARDS_PER_PLAYER 80        // room for them; there are never more than 60 in the game
#define PAIR_PLACES 20                  // on the table, in four rows
#define PAIR_PLACES_PER_ROW 5
#define PAIR_KINDS 8
#define PAIR_FRAME_COUNT 5              // from the back to the front
#define PAIR_PICTURE_COUNT 19           // the back, two that belong to all kinds and two of each kind

// ov129, object 383: Pair-a-Gone and On, for two. Each player has a table with cards and a pile: two of a kind that touch
// each other can be taken away, and go to the other player's pile. Who has fewer cards when the time is up wins.
class VersusPairAGone : public VersusGame3D {
public:
    typedef void (VersusPairAGone::*StateFunction)();

    class Board;

    // One card: on the table, in the pile or on its way to one. A list of cards is what lies on a table, another the pile, a
    // third what flies to the pile. The table without the upper left corner of the screen; the other player's is upside down
    // on the upper screen.
    class Card {
    public:
        enum State {
            IN_PILE,                    // until the timer runs out, then it goes to its place
            DRAWN,                      // from the pile to the table, during the game
            LYING,
            SELECTED,                   // blinks
            MOVING,                     // to another place, or from the pile at the start
            UNUSED_STATE,               // leaves the screen on the left
            TO_PILE                     // to the pile on the upper or lower screen
        };

        Card* previous;
        Card* next;
        Board* board;
        Vec2 position;                  // the upper left corner of its place, in pixels
        Vec2 target;
        Vec2 speed;                     // always positive
        fx32 turn;                      // 0 the back to 4 the front, the pictures between them
        s16 timer;
        s16 place;                      // PAIR_PLACES and more: not on the table
        u8 kind;                        // 0 to PAIR_KINDS - 1
        u8 state;                       // State
        u8 visible;
        u8 upsideDown;                  // the other player's

        Card();
        ~Card();

        virtual void draw();
        virtual void update(s32 place); // place: where it is in the list now

        void append(Card* card);        // behind this one, with all that follow it
        void unlink();
        bool isTouched() const;         // since this frame, by its player
        bool matches(const Card* other) const;      // the same kind, side by side or corner to corner
        void moveToPile(Board* to, s32 frames);
        void moveTo(s32 place);
        void reset(s32 place);

    private:
        void leavePile();
        void startMoving(fx32 part);

        static const u16 frames[PAIR_KINDS + 1][PAIR_FRAME_COUNT];  // by kind, the back's first; numbers in pictures[]
        static GXOamAttr* pictures[PAIR_PICTURE_COUNT * 2];         // then upside down, for the upper screen
    };
    CHECK_SIZEOF(Card, 0x40);

    // A player's cards.
    class Board {
    public:
        Board* other;
        s32 kindCounts[PAIR_KINDS];     // the cards in the pile. What a card is comes out when it is drawn
        Card* firstCard;                // on the table
        Card* lastCard;
        Card* firstPileCard;
        Card* firstArriving;            // those that fly to the pile
        Card* lastArriving;
        Card* selectedCard;
        Card* selectedCard2;            // the pair is found
        s32 player;
        s32 full;                       // false: it gets new cards from the pile
        s32 playable;                   // all cards lie still and there is a pair
        s32 unk4C;
        s32 stopped;
        s32 movingCards;
        s32 cardCount;                  // of the player, all together
        s32 pileCount;                  // the number at the pile
        fx32 shownCards;                // places on the table that get cards, goes up to the number there is
        fx32 dealSpeed;                 // of shownCards
        s16 timer;                      // from the second card on until the pair goes

        bool removeLastCard();          // back into the pile, at the end; true: there is none
        void drawArriving();
        void drawCards();
        void update();
        void refill();
        void putIntoPile(Card* card);
        void addArriving(Card* card);
        u8 drawKind();                  // a random one of those in the pile
        void setup(Card* cards);
        void setupLike(const Card* otherCards, Card* cards);        // the same cards on the table
        bool hasPair() const;
        bool isStill() const;           // no card is on its way and no pair is chosen
        bool isBusy() const;            // the opposite

        bool isPairSelected() const { return selectedCard != NULL && selectedCard2 != NULL; }
        s16 getTableCount() const;      // the cards that should be on the table
        void clearLists(Card* cards);
        void linkCards(Card* cards);

        static s32 cardsPerKind;        // at the start
        static s32 kinds;
    };
    CHECK_SIZEOF(Board, 0x6C);

    StateFunction updateFunction;
    CasinoLuigi luigi;
    Card cards[PAIR_CARDS_PER_PLAYER];
    Card cards2[PAIR_CARDS_PER_PLAYER];
    Board boards[2];
    Vec2 pilePosition;                  // this console's player's, for the pile and its number
    s32 timeLeft;                       // seconds
    s32 countdown;                      // 3 to 1 are shown
    s32 refillTime;                     // seconds until the next cards
    s32 frames;                         // of the second
    s16 unk35E8;
    s16 timer;
    s16 unk35EC;
    s16 dealtRows;                      // Luigi counts them, from 1 for the first

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusPairAGone();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);

    static Object* create();

    static const u32 archives[];

    void drawPileCounts();
    void drawPiles();

    // The states.
    void updateNothing();
    void finish();
    void updateResult();
    void startResult();
    void updateClearing();
    void startClearing();
    void updateLastCards();
    void stopPlaying();
    void updatePlaying();
    void startPlaying();
    void updateDealing();
    void startDealing();
};
CHECK_SIZEOF(VersusPairAGone, 0x35F0);

extern GameProfile versusPairAGoneProfile;

}
