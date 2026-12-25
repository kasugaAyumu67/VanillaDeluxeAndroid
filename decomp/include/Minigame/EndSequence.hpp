#pragma once

#include "Types.hpp"

namespace Minigame {

// ov128: what comes after a game or a part of it: a text such as "Clear" or "Game Over", the list of the best results,
// the buttons "Play Again" and "Quit". A game starts it with OnePlayerGame::startEndSequence(). While a step waits, it
// asks the game's isEndingDone(); at the end the game's restart() runs. Both hear which step it was. The texts are
// Banners.
class EndSequence {
public:
    typedef void (EndSequence::*Function)();

    enum Step {
        NONE = -1,
        CLEAR,                          // "Clear"; the screens fade out and the next level begins
        NEXT_LEVEL,                     // the same without a text
        HIGH_SCORE,                     // the same with "High Score"
        SHORT_GAME_OVER,                // "Game Over" and the buttons, no list: for games that show it themselves
        WIN,                            // "You Win!"; the next game begins at once. For the games with coins
        LOSE,                           // "Too Bad"; the next game or, without coins, "Game Over" and out
        LOSE_AND_WAIT,                  // the same, but then stopped is set
        DRAW,                           // "Draw"; the next game
        NEXT_GAME,                      // the next game, as soon as this one says so
        CLEAR_ABOVE,                    // "Clear" on the upper screen; the next game
        GAME_OVER_ABOVE,                // "Game Over", then the buttons (QUIT_BUTTON)
        SHOW_POINTS,                    // the points in the middle; the screens fade out
        BUTTONS,                        // these two are the same: only the buttons
        BUTTONS_2,
        HIGH_SCORE_TIME,                // "High Score" and the points as a time; the screens fade out
        TIMES_UP,                       // "Time's Up"; the screens fade out
        SCORES,                         // the list of the best results, then the buttons
        NEW_RECORD,                     // the same, then "High Score" as well
        GAME_OVER,                      // "Game Over", then SCORES or NEW_RECORD
        CLEAR_ALL,                      // "Clear", then the same
        STEP_COUNT
    };

    Function startFunction;             // of the step
    Function updateFunction;            // these two change in the course of a step
    Function drawFunction;
    s32 step;                           // Step
    s32 timer;                          // counts down to 0
    s32 unk20;
    s32 stopped;                        // nothing gets updated or drawn anymore, the banners neither

    EndSequence();

    void start(s32 step);
    void update();                      // both every frame; nothing without a step
    void draw();

    static void resetPositions();       // of the texts and buttons
    static void moveTextsUp();          // those of the games with coins: to the lower end of the upper screen
    static void setNextBanner(s32 kind);        // Banner::Kind: takes the place of the next text
    static void setClearPosition(s32 x, s32 y) { clearX = x; clearY = y; }
    static void setGameOverPosition(s32 x, s32 y) { gameOverX = x; gameOverY = y; }     // of "Time's Up" too
    // "High Score" at the list. y < 0: on the upper screen, without the gap.
    static void setRecordPosition(s32 x, s32 y) { recordX = x; recordY = y; }
    static void setPerfect();           // "Perfect!"

    // The steps.
    void startClear();
    void updateClear();
    void startNextLevel();
    void updateNextLevel();
    void startHighScore();
    void updateHighScore();
    void startShortGameOver();
    void updateShortGameOver();
    void updateShortGameOverButtons();
    void startWin();
    void updateWin();
    void startLose();
    void updateLose();
    void updateNoCoins();               // "Game Over" and out
    void startLoseAndWait();
    void updateLoseAndWait();
    void updateLost();
    void startDraw();
    void startNextGame();
    void updateNextGame();
    void startClearAbove();
    void updateClearAbove();
    void startGameOverAbove();
    void updateGameOverAbove();
    void updateGameOverAboveButtons();
    void startShowPoints();
    void updateShowPoints();
    void drawPoints();
    void startButtons();
    void startButtons2();
    void updateButtons();
    void updatePlayAgain();             // the screens fade out, then the game begins again
    void startHighScoreTime();
    void updateFadeOut();
    void drawTime();
    void startTimesUp();
    void startScores();
    void updateScores();
    void drawScores();
    void startNewRecord();
    void updateNewRecord();
    void startGameOver();
    void updateGameOver();
    void startClearAll();
    void updateClearAll();

    // Where some of the texts are, for showBanner(ON_BOTH).
    static s32 recordY;
    static s32 clearX;
    static s32 clearY;
    static s32 recordX;
    static s32 gameOverY;
    static s32 gameOverX;

private:
    bool isGameDone() const;            // the game lets the sequence go on
    void finish();                      // begins the next game
    void finishWithMusic();
    void fadeOut();
    void pollButtons();
    void updateBeforeScores();
};
CHECK_SIZEOF(EndSequence, 0x28);

inline bool isSet(const EndSequence::Function& function) { return *(const u32*)&function != 0; }

}
