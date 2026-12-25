#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// ov129, object 375: Puzzle Panel. A touched panel turns over, and with it the ones around it. Everybody has the same panels
// and the same goal on the upper screen, and one touch to get there: the first one gets a point, a wrong touch costs one.
// The next round comes for as long as the 60 seconds last. A player's panels turn only on the own console; of the others
// one sees which panel they have touched. See PuzzlePanel, which has much of this too.
class VersusPuzzlePanel : public VersusGame {
public:
    typedef void (VersusPuzzlePanel::*StateFunction)();
    typedef void (VersusPuzzlePanel::*PanelFunction)(s32 panel);

    enum {
        MAX_PANELS = 36,                // 6 x 6, but no level here has more than 5 x 5
        MAX_DUST = 64,
        REMEMBERED_PUZZLES = 5,
        REMEMBERED_TURNS = 10,          // of each
        GAME_SECONDS = 60
    };

    enum State {
        START,                          // after restart(); at first onCreate() does the same
        SHOW_GOAL,                      // the panels turn up on the upper screen
        PLAY,
        SHOW_MISTAKES,                  // the wrong panels blink,
        TAKE_BACK,                      // then all touches are undone
        ROUND_OVER,                     // somebody has solved it, or the time is up
        SHOW_SOLUTION,                  // to those who haven't
        SOLVED,                         // the own panels blink
        WAIT_FOR_OTHERS,
        GAME_OVER
    };

    enum PanelState { PANEL_STILL, PANEL_TURN, PANEL_BLINK, PANEL_FALL };

    // How many turns there are, as in PuzzlePanel. Nobody sets signActive in this game.
    enum SignState { SIGN_START, SIGN_COME_IN, SIGN_WAIT, SIGN_LEAVE, SIGN_IN_CORNER };

    enum SurpriseState { SURPRISE_NONE, SURPRISE_HOP, SURPRISE_HOP_AGAIN };

    // "P1 +1" where the player has solved it.
    class PlusPoint : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        PlusPoint();
        ~PlusPoint();
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(PlusPoint, 0x30);

    // "P1 -1" at a mistake.
    class MinusPoint : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        MinusPoint();
        ~MinusPoint();
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(MinusPoint, 0x30);

    struct Surprise {                   // the sphinxes with wide open eyes, a background of their own
        s32 unk0;
        s32 y;
        u16 timer;
        u8 active;
        u8 state;                       // SurpriseState
    };
    CHECK_SIZEOF(Surprise, 0xC);

    struct Dust {
        fx32 x;                         // for drawPictureOnBoth()
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u8 active;
        u8 still;                       // it doesn't fly
        u8 picture;                     // always 0
        u8 frame;                       // nobody draws it
        u8 timer;
        u8 visible;
        u8 unk16;
    };
    CHECK_SIZEOF(Dust, 0x18);

    Net::PacketByte solvedPacket;       // each console tells the others: 1, this player has solved it,
    Net::PacketByte readyPacket;        // 1, the touches of a mistake are undone,
    Net::PacketByte mistakePacket;      // 1, this player has made a mistake
    VersusScoreboard scoreboard;
    PlayerCursors cursors;              // at the panels that the players have touched
    PlusPoint plusPoints[NET_CONSOLE_COUNT];
    MinusPoint minusPoints[NET_CONSOLE_COUNT];
    SpritePool plusPool;
    SpritePool minusPool;
    fx32 signX;
    fx32 signY;
    fx32 signSpeed;
    s32 unk5B8;
    s16 signTimer;
    s16 unk5BE;
    u8 signActive;
    u8 signState;                       // SignState
    u8 signVisible;
    u8 turnsLeft;
    Surprise surprises[1];
    fx32 sphinxX;                       // how far the background with the sphinxes has moved
    fx32 sphinxY;
    s32 unk5D8;
    fx32 sphinxSpeed;
    u8 sphinxesActive;
    u8 sphinxesFlying;                  // false: they shake
    u8 sphinxTimer;
    u8 dustDelay;                       // until the next dust
    Dust dust[MAX_DUST];
    s32 state;                          // State
    s32 goalStep;                       // of SHOW_GOAL: != 0, the panels are there
    s32 keepsGoal;                      // always 0; 1: a level without a goal of its own has that of the round before
    s32 goal;                           // in goals[]
    s32 panelCount;
    s32 size;                           // panels in a row and in a column
    s32 turnCount;                      // for this level
    fx32 panelX[MAX_PANELS];
    fx32 panelY[MAX_PANELS];
    s32 unkD20;
    u16 turnFrames[MAX_PANELS];         // in turning pictures
    u16 panelTimers[MAX_PANELS];
    s16 turnDelays[MAX_PANELS];         // the touched panel first, then the others
    u16 timer;                          // of the state
    s16 unkDFE;
    s16 waitTimer;                      // until the next touch is undone
    u16 blinkTimer;                     // of SOLVED
    u16 seconds;
    u16 frames;                         // of the second
    u8 lastSolutions[REMEMBERED_PUZZLES][REMEMBERED_TURNS];     // the newest first
    u8 panelStates[MAX_PANELS];         // PanelState
    u8 panelSides[MAX_PANELS];          // 0 the mushroom, 1 the feather
    u8 goalSides[MAX_PANELS];
    u8 panelsVisible[MAX_PANELS];
    u8 panelsDone[MAX_PANELS];          // TURN: the panel turns fast; FALL: it has pushed the one below
    u8 touchedBy[MAX_PANELS];           // the player + 1
    u8 solution[32];                    // the panels to touch
    u8 touches[16];                     // the panels that this console's player has touched
    u8 solutionLength;
    u8 unkF43;                          // 1 after a mistake; nobody reads it
    u8 unkF44;
    u8 usedTurns;
    u8 unkF46;
    u8 touchCount;                      // like usedTurns; TAKE_BACK counts it down
    u8 unkF48;
    u8 solvedHere;                      // this player was the first one
    u8 goalTimer;
    u8 goalFrame;                       // of the panels on the upper screen, 2 to 0
    u8 busy;                            // != 0: panels are turning
    u8 unkF4D;
    u8 hitTimer;                        // from the last touch to the sound for a solved puzzle
    u8 clockRunning;
    u8 clockVisible;
    u8 solved;                          // by this player

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusPuzzlePanel();
    virtual void restart(s32 step);

    void handleMistakes();              // of all players
    void releasePanels();               // of those who have undone their touches
    void stopClockWhenSolved();
    bool checkRoundOver();

    void drawClock();
    void updateClock();
    void startClock();
    void stopClock();
    void resetClock();

    void drawDust();
    void updateDust();
    void addDust(fx32 x, fx32 y, s32 still);
    void clearDust();

    void updateSphinxes();
    void startSphinxes();
    void resetSphinxes();

    void startSurprise();
    void updateSurpriseHopAgain(s32 index);
    void updateSurpriseHop(s32 index);
    void updateNoSurprise(s32 index);
    void updateSurprise();
    void showSurprise();                // switches it on; nothing is seen before startSurprise()
    void hideSurprise();

    void resetTurnsLeft();
    void countTurn();
    void showSign();
    void updateSignInCorner();
    void updateSignLeave();
    void updateSignWait();
    void updateSignComeIn();
    void updateSignStart();
    void updateSign();

    void checkMistake();                // all turns used
    void takeBackTouch();
    void drawPanels();
    void blinkMistakes();
    void checkSolved();
    void updateHitSound();
    void checkTouches();
    void showPanels();
    void flipAround(s32 panel);         // at once
    void makePuzzle();
    void setupLevel();
    bool rememberSolution();            // false: it is one of the last ones
    void forgetSolutions();
    void clear();
    void showSolution();

    void updatePanelFall(s32 panel);
    void updatePanelBlink(s32 panel);
    void updatePanelTurn(s32 panel);
    void updatePanelStill(s32 panel);

    void updateGameOver();
    void updateWaitForOthers();
    void updateSolved();
    void updateShowSolution();
    void updateRoundOver();
    void updateTakeBack();
    void updateShowMistakes();
    void updatePlay();
    void updateShowGoal();
    void updateStart();

    static Object* create();

    static const StateFunction stateFunctions[];        // by State and so on
    static const PanelFunction panelFunctions[];
    static const StateFunction signFunctions[];
    static const PanelFunction surpriseFunctions[];

private:
    // The panel and those around it.
    struct Area {
        s32 left;
        s32 top;
        s32 width;
        s32 height;
    };

    Area getArea(s32 panel) const;
    void turnAround(s32 panel, bool fast);
    void updatePanels();
    bool isTurning() const;
    bool isGoalReached() const;
    Vec2 getCursorPosition(s32 player) const;
};
CHECK_SIZEOF(VersusPuzzlePanel, 0xF54);

// Where the player's cursor is, for a PlusPoint or a MinusPoint.
inline Vec2 VersusPuzzlePanel::getCursorPosition(s32 player) const
{
    return Vec2((u16)cursors.cursors[player].x << 12, (u16)cursors.cursors[player].y << 12);
}

extern GameProfile versusPuzzlePanelProfile;

}
