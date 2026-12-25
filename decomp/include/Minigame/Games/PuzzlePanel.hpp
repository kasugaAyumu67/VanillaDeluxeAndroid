#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// ov128, object 350: Puzzle Panel. A touched panel turns over, and with it the ones around it. The panels have to show the
// goal on the upper screen after as many touches as were needed to mix them up; every mistake costs one of three hearts.
// Two sphinxes that look like Yoshi watch, and fly off when a puzzle is solved.
class PuzzlePanel : public OnePlayerGame {
public:
    typedef void (PuzzlePanel::*StateFunction)();
    typedef void (PuzzlePanel::*PanelFunction)(s32 panel);

    enum {
        MAX_PANELS = 36,                // 6 x 6; the first levels have 4 x 4
        MAX_PANEL_DUST = 64,
        REMEMBERED_PUZZLES = 5,
        REMEMBERED_TURNS = 10           // of each
    };

    enum Phase {
        START,
        SHOW_GOAL,                      // the panels turn up on the upper screen
        PLAY,
        SHOW_MISTAKES,                  // the wrong panels blink,
        TAKE_BACK,                      // then all touches are undone
        SHOW_SOLUTION,                  // never begins: only a touch in this phase itself could start it
        FINISH,                         // solved, or no hearts left
        GAME_OVER                       // the panels fall down
    };

    enum PanelState {
        PANEL_STILL,
        PANEL_TURN,
        PANEL_BLINK,
        PANEL_FALL
    };

    enum SignState {                    // how many turns there are
        SIGN_START,
        SIGN_COME_IN,                   // from the right to the middle
        SIGN_WAIT,
        SIGN_LEAVE,                     // to the left
        SIGN_IN_CORNER                  // from now on the turns that are left
    };

    enum SurpriseState { SURPRISE_NONE, SURPRISE_HOP, SURPRISE_HOP_AGAIN };

    enum SolutionStep { WAIT_FOR_TOUCH, TURN_ALL, TURN_TO_START, TURN_SOLUTION };

    struct Surprise {                   // the sphinxes with wide open eyes, a background of their own
        s32 unk0;
        s32 y;
        u16 timer;
        u8 active;
        u8 state;                       // SurpriseState
    };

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

    fx32 signX;
    fx32 signY;
    fx32 signSpeed;
    s32 unk252C;
    s16 signTimer;
    s16 unk2532;
    u8 signActive;
    u8 signState;                       // SignState
    u8 signVisible;
    u8 turnsLeft;                       // what the sign says
    fx32 pointerX;                      // for SHOW_SOLUTION, points at a panel
    fx32 pointerY;
    s16 pointerTimer;
    u16 pointerStepTimer;
    u8 pointerActive;
    u8 pointerVisible;
    u8 pointerState;                    // 0: it goes up next, 1: down, 2: it stays
    Surprise surprises[1];
    fx32 sphinxX;                       // how far the background with the sphinxes has moved
    fx32 sphinxY;
    s32 unk255C;
    fx32 sphinxSpeed;
    u8 sphinxesActive;
    u8 sphinxesFlying;                  // false: they shake
    u8 sphinxTimer;
    u8 dustDelay;                       // until the next dust
    Dust dust[MAX_PANEL_DUST];
    s32 phase;                          // Phase
    s32 signDone;                       // != 0: the sign is in the corner, the goal can come
    s32 hasGoal;
    s32 goal;                           // in goals[]
    s32 panelCount;
    s32 size;                           // panels in a row and in a column
    s32 turnCount;                      // for this level
    fx32 panelX[MAX_PANELS];
    fx32 panelY[MAX_PANELS];
    s32 level;                          // what the tables of the levels were read with
    u16 turnFrames[MAX_PANELS];         // in turnPictures[]
    u16 panelTimers[MAX_PANELS];
    s16 turnDelays[MAX_PANELS];         // the touched panel first, then the others
    s16 finishTimer;
    s16 unk2D82;
    s16 waitTimer;                      // until the next step, for TAKE_BACK and SHOW_SOLUTION
    u16 unk2D86;
    u8 lastSolutions[REMEMBERED_PUZZLES][REMEMBERED_TURNS];     // the newest first
    u8 panelStates[MAX_PANELS];         // PanelState
    u8 panelSides[MAX_PANELS];          // 0 the mushroom, 1 the feather
    u8 goalSides[MAX_PANELS];
    u8 panelsVisible[MAX_PANELS];
    u8 panelsDone[MAX_PANELS];          // TURN: the panel turns fast; FALL: it has pushed the one below
    u8 solution[32];                    // the panels to touch
    u8 touches[16];                     // the panels that the player has touched
    u8 solutionLength;
    u8 solutionStep;                    // SolutionStep
    u8 usedTurns;
    u8 hearts;
    u8 heartsVisible;
    u8 touchCount;                      // like usedTurns; TAKE_BACK counts it down
    u8 shownTurns;                      // of the solution
    u8 solved;
    u8 goalTimer;
    u8 goalFrame;                       // of the panels on the upper screen, 2 to 0
    u8 busy;                            // != 0: panels are turning
    u8 hitTimer;                        // from the last touch to the sound for a solved puzzle

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~PuzzlePanel();
    virtual void restart(s32 step);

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

    void drawPointer();
    void updatePointerStill();
    void updatePointerDown();
    void updatePointerUp();
    void updatePointer();
    void startPointer(s32 panel);

    void drawHearts();

    void drawSign();
    void resetTurnsLeft();
    void countTurn();
    void hideSign();
    void showSign();
    void updateSignInCorner();
    void updateSignLeave();
    void updateSignWait();
    void updateSignComeIn();
    void updateSignStart();
    void updateSign();
    void startSign();

    void checkMistake();                // all turns used
    void turnSolution();
    void turnToStart();
    void turnAll();
    void waitForTouch();
    void updateSolution();
    void takeBackTouch();
    void drawPanels();
    void blinkMistakes();
    void checkSolved();
    void updateHitSound();
    void checkTouch();
    void showPanels();
    void flipAround(s32 panel);         // at once
    void makePuzzle();
    void setupLevel();
    bool rememberSolution();            // false: it is one of the last ones
    void forgetSolutions();
    void clear();
    void dropPanels();

    void updatePanelFall(s32 panel);
    void updatePanelBlink(s32 panel);
    void updatePanelTurn(s32 panel);
    void updatePanelStill(s32 panel);

    void updateGameOver();
    void updateFinish();
    void updateShowSolution();
    void updateTakeBack();
    void updateShowMistakes();
    void updatePlay();
    void updateShowGoal();
    void updateStart();

    static Object* create();

    static const StateFunction phaseFunctions[];        // by Phase and so on
    static const PanelFunction panelFunctions[];
    static const StateFunction signFunctions[];
    static const StateFunction solutionFunctions[];
    static const PanelFunction surpriseFunctions[];
    static const StateFunction pointerFunctions[];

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
    bool isWaiting();                   // counts waitTimer down
};
CHECK_SIZEOF(PuzzlePanel, 0x2EAC);

inline void PuzzlePanel::updatePanels()
{
    for (s32 i = 0; i < panelCount; i++)
        (this->*panelFunctions[panelStates[i]])(i);
}

extern GameProfile puzzlePanelProfile;

}
