#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayingCard.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusRanking.hpp"

namespace Minigame {

// Object 373, ov129: the card game Speed for two to four players. Everybody has a deck of 26 cards, holds four of them and
// puts them on the piles in the middle as fast as possible: a card fits on one whose number is the next higher or lower.
// When nobody has one that fits, everybody turns up a new card at the same time. Who has got rid of all cards first wins.
class VersusSpeed : public VersusGame3D {
public:
    typedef void (VersusSpeed::*StateFunction)();

    enum {
        CARDS_PER_PLAYER = CARD_NUMBER_COUNT * 2,
        MAX_CARDS = CARDS_PER_PLAYER * 4,
        HAND_SIZE = 4
    };

    enum CardState {
        CARD_HIDDEN,
        CARD_TO_DECK,
        CARD_IN_DECK,
        CARD_TO_HAND,
        CARD_IN_HAND,
        CARD_HELD,                      // by the stylus
        CARD_TO_PILE,
        CARD_ON_PILE
    };

    // position is where its owner sees the card. The consoles of the others show it somewhere else, on the upper screen:
    // everybody sees the other players on the opposite side of the table.
    class Card : public PlayingCard {
    public:
        s32 state;                      // CardState
        Card* below;                    // on a pile, for as long as it can be seen
        Vec2 lastTouch;                 // whole pixels
        Vec2 savedPosition;             // where it goes back to when it isn't put on a pile
        Vec2 savedOtherPosition;
        Vec2 otherPosition;
        s32 otherMoveFrames;
        Vec2 otherStep;
        Vec2 otherTarget;

        Card();
        ~Card();
        virtual Vec2 getPosition();
        virtual void onSetup();
        virtual void onUpdate();

        void moveOtherTo(const Vec2& target, s32 frames);
        void goBack();
        void drag();
        void pickUp();
    };
    CHECK_SIZEOF(Card, 0xA8);

    CasinoLuigi luigi;
    Card cards[MAX_CARDS];
    Card* decks[4][MAX_CARDS];          // the next one first, NULL at the end
    Card* hands[4][HAND_SIZE];
    Card* piles[4];                     // one for each player, the uppermost card
    Card* heldCards[4];                 // by the stylus, or NULL
    s32 chosenCards[4];                 // number in the hand: for a new pile when the deck has none left, or -1
    u8 cardChosen[4];                   // the player is ready for the new piles
    u8 finished[4];                     // has no cards left
    s32 heldNumbers[4];                 // of heldCards in the hand, or -1
    s32 times[4];                       // frames
    s32 places[4];                      // 0 to 3
    s32 finishedCount;
    s16 dealtCount;                     // the players' decks that Luigi has given out
    s16 cardCount;
    s32 unk585C;
    s32 countdown;                      // frames
    s32 decksShown;                     // up to dealtCount
    s32 idleTimers[4];                  // since the last touch
    s32 finishTimer;
    s32 passTimer;                      // this console's player has no card that fits,
    s32 stuckTimer;                     // nobody has
    u8 tableShown;                      // the table in place of Luigi
    u8 namesVisible[4];
    VersusRanking ranking;
    StateFunction updateFunction;

    VersusSpeed() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusSpeed();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual void onShuffle();

    static Object* create();

    bool canAnybodyPlay();
    bool canPlay(s32 player);
    bool hasNoCards(s32 player);
    void shuffle(Card** cards, s32 count);
    bool fits(const Card* card, const Card* pile);
    s32 countHand(s32 player);
    s32 countDeck(s32 player);

    static Vec2 getPilePosition(s32 player);
    static Vec2 getOtherHandPosition(s32 player, s32 number);       // as this console shows it, also for its own player
    static Vec2 getHandPosition(s32 player, s32 number);            // as the player sees it
    static Vec2 getDeckPosition(s32 player);

    // The states, from the last to the first.
    void updateNothing();
    void endGame();
    void updateRanking();
    void startRanking();
    void updateFinish();
    void finish();
    void updatePlaying();
    void startPlaying();
    void updateCountdown();
    void startCountdown();
    void updateChoosing();
    void startChoosing();
    void updateDealing();
    void startDealing();

    Card* takeCard(s32 player);         // from the deck; NULL if it is empty
    void drawHints();
    void drawCards();
    void drawCountdown();
    void updateCards();
    void prepareDecks();

    static const GXOamAttr* const hintPicture;              // an arrow

private:
    void letGo(s32 player);
    void dropHeldCard(s32 player);
    void raiseCard(s32 player, s32 number);
    void putOnPile(s32 player, Card* card);
};
CHECK_SIZEOF(VersusSpeed, 0x5928);

inline bool isSet(const VersusSpeed::StateFunction& function) { return *(const u32*)&function != 0; }

extern GameProfile versusSpeedProfile;

}
