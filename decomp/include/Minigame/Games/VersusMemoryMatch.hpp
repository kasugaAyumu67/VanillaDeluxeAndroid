#pragma once

#include "Minigame/CasinoLuigi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

// ov129, object 366: Memory Match for up to four players. As the one for a single player (Games/MemoryMatch.hpp, whose names
// this one has), but they take turns: a pair is two points and another turn. The game is over when all pairs are found. The
// levels are left from there, only the last one is used.
class VersusMemoryMatch : public VersusGame3D {
public:
    typedef void (VersusMemoryMatch::*StateFunction)();
    typedef void (VersusMemoryMatch::*IndexFunction)(s32 index);

    enum {
        MAX_CARDS = 20,
        PAIR_POINTS = 2,
        LEVEL_COUNT = 3,
        NO_CARD = 0xFF
    };

    enum State {
        PREPARE,
        DEAL,
        PLAY,
        END,
        FINISHED,                       // never used
        STATE_COUNT
    };

    enum DealStep {                     // step in DEAL
        SHUFFLE,                        // once it is clear who starts
        DEAL_ROW_1,
        DEAL_ROW_2,
        DEAL_ROW_3,
        DEAL_ROW_4,
        WAIT_FOR_CARDS,
        DEAL_STEP_COUNT
    };

    enum EndStep {                      // step in END
        END_SEQUENCE,
        END_DONE,
        END_STEP_COUNT
    };

    enum CardState {
        CARD_DEALT,                     // on its way to its place
        CARD_THERE,
        CARD_HIDDEN,                    // can be touched
        CARD_TURNS_UP,
        CARD_OPEN,
        CARD_TURNS_DOWN,
        CARD_SWEPT,                     // never used here
        CARD_STATE_COUNT
    };

    enum { NO_KIND, KIND_COUNT = 11 };  // MemoryMatch::CardKind
    enum CardFrame { BACK, BACK_TURNED, EDGE, FRONT_TURNED, FRONT, FRAME_COUNT };

    struct Card {
        fx32 x;                         // pixels on the lower screen
        fx32 y;
        fx32 speed;                     // CARD_DEALT
        u16 angle;
        u16 timer;
        u8 kind;                        // MemoryMatch::CardKind
        u8 unk11;                       // 0
        u8 visible;
        u8 inPlay;                      // it has been dealt and its pair isn't found yet
        u8 state;                       // CardState
        u8 frame;                       // CardFrame
        u8 pushing;                     // CARD_SWEPT: it has the next one before it already
        u8 player;                      // who has turned it up
    };
    CHECK_SIZEOF(Card, 0x18);

    struct FlyingCoin {                 // these two are only cleared
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 angle;
        u16 delay;
        u8 active;
        u8 visible;
        u8 state;
    };

    struct TouchHint {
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
    VersusScoreboard scoreboard;
    PlayerCursors cursors;              // where the player touches the first and the second card, for all to see
    StarterRoulette starterRoulette;
    Card cards[MAX_CARDS];
    FlyingCoin flyingCoins[3];
    TouchHint hint;
    s32 state;                          // State
    s32 step;                           // DealStep or EndStep
    s32 unk1070;
    u16 unk1074;                        // 0
    u16 timer;
    u16 endTimer;
    s16 dealtCards;                     // counted by Luigi: rows here
    s16 cardsInPlay;
    u16 pairCount;
    u16 unk1080;
    u8 chosenKinds[2];
    u8 chosenCards[2];
    u8 kindCounts[KIND_COUNT];
    u8 shownCards[8];                   // NO_CARD
    u8 touched[4];                      // in this frame, by each player
    u8 pairsFound;
    u8 chosenCount;
    u8 unk109F;                         // 0
    u8 level;                           // 2
    u8 currentPlayer;

    VersusMemoryMatch() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusMemoryMatch();
    virtual void restart(s32 step);

    static Object* create();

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

    void updateEndDone();
    void updateEndSequence();

    void updateWaitForCards();
    void updateRow4();
    void updateRow3();
    void updateRow2();
    void updateRow1();
    void updateShuffle();

    void prepareCards();
    void reset();
    void updateFinished();
    void updateEnd();
    void updatePlay();
    void updateDeal();
    void updatePrepare();
    void chooseLevel();

    static const u32 archives[];
    static GXOamAttr* cardFramePictures[];                      // the cards of one kind are next to each other here
    static const u16 cardFrames[KIND_COUNT][FRAME_COUNT];       // numbers in cardFramePictures[]
    static const u16 cardFrameTimes[FRAME_COUNT + 1];
    static const Place places0[16];     // where the cards lie, by level. The last one is dealt first
    static const Place places1[18];
    static const Place places2[20];
    static const Place* const places[LEVEL_COUNT];

    // By level. How many cards there are after each row; the last one is also the number of all cards.
    static const s32 columnCounts[LEVEL_COUNT];
    static const s32 cardsInRow1[LEVEL_COUNT];
    static const s32 cardsInRows2[LEVEL_COUNT];
    static const s32 cardsInRows3[LEVEL_COUNT];
    static const s32 cardsInRows4[LEVEL_COUNT];

    static const StateFunction endFunctions[END_STEP_COUNT];
    static const StateFunction stateFunctions[STATE_COUNT];
    static const StateFunction dealFunctions[DEAL_STEP_COUNT];
    static const IndexFunction cardFunctions[CARD_STATE_COUNT];

private:
    void placeCards(s32 count);
    void chooseKinds(s32 count, s32 kinds);
    void dealNextCard();
    bool areAllCardsThere() const;
    void startTurn();
};
CHECK_SIZEOF(VersusMemoryMatch, 0x10A4);

extern GameProfile versusMemoryMatchProfile;

}
