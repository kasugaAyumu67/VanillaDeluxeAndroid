#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Object 349, ov128: Picture Poker against Luigi. Both get five cards, Luigi's are face down. The player may exchange any
// of theirs once, then Luigi exchanges those that aren't part of a pair or more. The better hand wins, and pays more for
// a better one. The more stars, the higher is the first bet.
class PicturePoker : public OnePlayerGame3D {
public:
    enum { HAND_SIZE = 5 };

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

    enum Step {
        SETUP,
        SHUFFLE,
        DEAL,
        WAIT_FOR_CARDS,
        CHOOSE,                         // the player: which cards to exchange
        EXCHANGE,
        LUIGI_THROWS,
        LUIGI_EXCHANGES,
        START_SORT,
        SORT,
        WAIT_FOR_SORTED,
        SHOW,
        RATE,
        START_END,
        END_BANNER,                     // from here on in isEndingDone()
        PAY,
        WAIT_FOR_COINS,
        LEAVE,                          // the player has no coins left
        WAIT_FOR_LEAVING
    };

    // One of the player's.
    class Card {
    public:
        enum State {
            NONE,
            DEALT,                      // comes from the deck. Luigi's keep this one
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

        Vec2 position;                  // the upper left corner
        Vec2 home;                      // its place in the hand
        Vec2 speed;                     // from the deck
        Vec2 destination;               // while it is SORTING or LEAVING
        fx32 turned;                    // 0 to FX32(4): face up
        s16 delay;                      // frames until it moves
        u8 picture;                     // PictureNumber
        u8 state;                       // State
        u8 faceUp;
        u8 matched;                     // one of a pair or more

        Card() {}
        ~Card() {}
        virtual void draw();
        virtual void update();
        virtual fx32 getDeckY();        // where it comes from

        void setup(const Vec2& home);
        void reset();
        void leave();
        void sortTo(s32 place);         // in the hand

        // The deck of both.
        static void resetDeck(s32 count);       // of each picture
        static u8 drawFromDeck();               // PictureNumber
        static s32 deck[PICTURE_COUNT];

        // For all cards of a hand.
        static s32 find(const Card* cards, s32 state);          // the first one, or -1
        static s32 count(const Card* cards, s32 state);
        static bool areAll(const Card* cards, s32 state);
        static bool areAllTurned(const Card* cards);            // face up
        static s32 compare(const Card* cards, const Card* others);      // 1: cards are better, 0: the same, -1
        static s32 rate(const Card* cards, s16* pictures);      // Rank; pictures: of the pairs or more, up to two
        static void throwSingles(Card* cards);                  // those that aren't one of a pair or more
        static bool sort(Card* cards);                          // pairs to the front; false: they already were
        static void show(Card* cards);

    protected:
        void startFromDeck();
        bool moveHome();                // true once it is there
        void choose();                  // or not any more, when the player touches it
    };
    CHECK_SIZEOF(Card, 0x40);

    class LuigiCard : public Card {
    public:
        LuigiCard() {}
        ~LuigiCard() {}
        virtual void draw();
        virtual void update();
        virtual fx32 getDeckY();
    };
    CHECK_SIZEOF(LuigiCard, 0x40);

    CasinoLuigi luigi;
    Card cards[HAND_SIZE];
    LuigiCard luigiCards[HAND_SIZE];
    s16 step;                           // Step
    s16 timer;
    s16 dealtCards;                     // from Luigi. While cards are exchanged: those that have still to come
    s16 pictures[2];                    // that decide the game, see Card::rate(); PICTURE_COUNT: none
    s16 luigiPictures[2];
    s16 frames;                         // for all that blinks
    s16 mostStarsNow;                   // since the scene began
    u8 unk33DE;

    PicturePoker() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~PicturePoker();
    virtual void restart(s32 endStep);
    virtual bool isEndingDone(s32 endStep);
    virtual void onShuffle();

    static Object* create();

    void drawPictureList();             // and the button "Draw" or "Hold"
    void updateGame();

    static s32 exchanging;              // the button has been touched just now: the chosen cards go
    static s32 decided;                 // the player's cards stay as they are
    static s32 unk02105C18;             // only cleared
    static s32 exchangesLeft;

private:
    void exchange(Card* cards);
    void compareHands();
    void finishGame();
    static s32 getPay(s32 rank);        // with the bet
};
CHECK_SIZEOF(PicturePoker, 0x33E0);

extern GameProfile picturePokerProfile;

}
