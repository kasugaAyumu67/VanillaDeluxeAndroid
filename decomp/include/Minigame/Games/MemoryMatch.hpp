#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Object 340, ov128: Memory Match. Luigi deals pairs of cards face down; the player turns over two at a time. Two of a
// kind go away, two others are turned back and cost a coin. All pairs found: the reward and a star, and with more stars
// there are more cards, some of which are shown for a moment at first. Three wrong pairs, or fewer without the coins:
// lost.
class MemoryMatch : public OnePlayerGame3D {
public:
    typedef void (MemoryMatch::*StateFunction)();
    typedef void (MemoryMatch::*IndexFunction)(s32 index);

    enum {
        MAX_CARDS = 20,
        MAX_SHOWN_CARDS = 12,
        MAX_COLUMNS = 5,
        MAX_FALSE_PAIRS = 3,
        REWARD = 9,                     // coins
        LEVEL_COUNT = 4,
        NO_CARD = 0xFF
    };

    enum State {
        PREPARE,
        DEAL,
        PLAY,
        END,
        FINISHED,                       // restart() comes next
        STATE_COUNT
    };

    enum DealStep {                     // step in DEAL
        SHUFFLE,
        DEAL_ROW_1,
        DEAL_ROW_2,
        DEAL_ROW_3,
        DEAL_ROW_4,
        SHOW_CARDS,
        HIDE_CARDS,
        WAIT_FOR_HIDDEN,
        WAIT_FOR_CARDS,
        BRING_COINS,                    // never used
        DEAL_STEP_COUNT
    };

    enum EndStep {                      // step in END
        END_SEQUENCE,
        PAY,
        TURN_ALL,
        WAIT_FOR_TOUCH,
        END_STEP_COUNT
    };

    enum CardState {
        CARD_DEALT,                     // on its way to its place
        CARD_THERE,
        CARD_HIDDEN,                    // can be touched
        CARD_TURNS_UP,
        CARD_OPEN,
        CARD_TURNS_DOWN,
        CARD_SWEPT,                     // to the left out of the screen, and takes the others of its row along
        CARD_STATE_COUNT
    };

    enum CardKind {
        NO_KIND,
        FLOWER,
        MUSHROOM,
        STAR_CARD,
        CLOUD,
        MARIO,
        LUIGI,
        GOOMBA,
        BOWSER,
        BOO,
        YOSHI,
        KIND_COUNT
    };

    enum CardFrame { BACK, BACK_TURNED, EDGE, FRONT_TURNED, FRONT, FRAME_COUNT };

    enum CoinState { COIN_WAITS, COIN_FLIES, COIN_THERE, COIN_STATE_COUNT };

    struct Card {
        fx32 x;                         // pixels on the lower screen
        fx32 y;
        fx32 speed;                     // CARD_DEALT
        u16 angle;
        u16 timer;
        u8 kind;                        // CardKind
        u8 unk11;                       // 0
        u8 visible;
        u8 inPlay;                      // it has been dealt and its pair isn't found yet
        u8 state;                       // CardState
        u8 frame;                       // CardFrame
        u8 pushing;                     // CARD_SWEPT: it has the next one before it already
    };

    struct FlyingCoin {                 // see BRING_COINS
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 angle;
        u16 delay;
        u8 active;
        u8 visible;
        u8 state;                       // CoinState
    };

    struct TouchHint {                  // drawn as the common one, which blinks by itself
        fx32 x;
        fx32 y;
        u16 timer;
        u16 unkA;
        u8 active;
        u8 frame;
        u8 visible;
    };

    struct Place {                      // of a card, pixels
        u16 x;
        u16 y;
    };

    CasinoLuigi luigi;
    Card cards[MAX_CARDS];
    FlyingCoin flyingCoins[3];
    TouchHint hint;
    s32 state;                          // State
    s32 step;                           // DealStep or EndStep
    s32 unk3380;
    u16 unk3384;                        // 0
    u16 timer;
    u16 endTimer;
    s16 dealtCards;                     // counted by Luigi: rows here
    s16 cardsInPlay;
    u16 pairCount;
    u16 showTimer;                      // HIDE_CARDS
    u8 chosenKinds[2];
    u8 chosenCards[2];
    u8 kindCounts[KIND_COUNT];
    u8 shownCards[MAX_SHOWN_CARDS];     // that the player sees before the game; NO_CARD: none or done
    u8 pairsFound;
    u8 chosenCount;
    u8 unk33AF;                         // 0
    u8 falsePairs;
    u8 maxFalsePairs;
    u8 level;                           // 0..3
    u8 starsVisible;
    u8 coinsSaved;                      // since the first card of this game

    MemoryMatch() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MemoryMatch();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual void onShuffle();

    static Object* create();

    void drawTheStars();
    void drawHint();
    void updateHint();
    void showHint();
    void hideHint();
    void bringCoins();
    void updateCoinThere(s32 index);
    void updateCoinFlying(s32 index);
    void updateCoinWaiting(s32 index);

    void checkEnd();
    void checkPair();
    void drawCards();
    void updateCards();
    void updateSwept(s32 index);
    void updateTurnDown(s32 index);
    void updateOpen(s32 index);
    void updateTurnUp(s32 index);
    void updateHidden(s32 index);
    void updateThere(s32 index);
    void updateDealt(s32 index);

    void updateWaitForTouch();
    void updateTurnAll();
    void updatePay();
    void updateEndSequence();

    void updateBringCoins();
    void updateWaitForCards();
    void updateWaitForHidden();
    void updateHideCards();
    void updateShowCards();
    void updateRow4();
    void updateRow3();
    void updateRow2();
    void updateRow1();
    void updateShuffle();

    void prepareCards();
    void chooseShownCards();
    void reset();
    void chooseLevel();
    void updateFinished();
    void updateEnd();
    void updatePlay();
    void updateDeal();
    void updatePrepare();

    static const IndexFunction coinFunctions[COIN_STATE_COUNT];
    static const StateFunction endFunctions[END_STEP_COUNT];
    static const StateFunction stateFunctions[STATE_COUNT];
    static const IndexFunction cardFunctions[CARD_STATE_COUNT];
    static const StateFunction dealFunctions[DEAL_STEP_COUNT];

private:
    void placeCards(s32 count);
    void chooseKinds(s32 count, s32 kinds);
    void dealNextCard();
    bool areAllCardsThere() const;
};
CHECK_SIZEOF(MemoryMatch, 0x33B8);

extern GameProfile memoryMatchProfile;

}
