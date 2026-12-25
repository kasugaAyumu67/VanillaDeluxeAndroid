#pragma once

#include "Minigame/ScreenPicture.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// ov129: what comes after a game of several players or one of its rounds: the texts ("You Win!", "P1 & P2 Win!") with their
// music, and then the next round or the results of the match. A game starts it with VersusGame::startEndSequence(). Each
// console starts the step that goes for its own player, but all of them one of the same group: they wait for each other.
// While a step waits, it also asks the game's isEndingDone(); at the end of a round the game's restart() runs. Both hear
// which step it was.
class VersusEndSequence {
public:
    typedef void (VersusEndSequence::*Function)();

    enum Step {
        NONE = -1,

        // Between two rounds: restart() at the end.
        NEXT_ROUND,                     // after 15 frames; the picture fades in, the game has faded it out
        ROUND_WON,                      // "P1 Win!" with the names of all who start this one, for 2 seconds
        ROUND_LOST,
        ROUND_DRAW,                     // "Draw"
        FADE_TO_NEXT_ROUND,             // after 15 frames; the picture fades out and in again

        // The end of the game: showResults() once somebody has touched the screen. "You Win!" or "You Lose" comes at once,
        // without waiting for the other consoles. The numbers are the player's place.
        FIRST_AT_ONCE,
        SECOND_AT_ONCE,
        THIRD_AT_ONCE,
        LAST_AT_ONCE,

        // The same as soon as all consoles have started it: "You Win!" for the first one, for the others "You Lose" and on
        // the upper screen "P1 Win!".
        WIN,
        LOSE,                           // all losers are last
        LOSE_2,                         // no difference
        DRAW,                           // "Draw", at once; all are last
        FIRST,
        SECOND,
        THIRD,
        LAST,
        FIRST_2,                        // no difference to these four
        SECOND_2,
        THIRD_2,
        LAST_2,

        // The same with nothing but "P1 Win!" on the upper screen.
        FIRST_ABOVE,
        SECOND_ABOVE,
        THIRD_ABOVE,
        LAST_ABOVE,
        STEP_COUNT
    };

    // What the consoles tell each other. 0: that one isn't there yet.
    enum { HAS_PLACE = 0x40, FIRST_PLACE = HAS_PLACE, LAST_PLACE = HAS_PLACE + 3 };

    Function startFunction;             // of the step
    Function updateFunction;            // these two change in the course of a step
    Function drawFunction;
    Net::PacketByte place;              // HAS_PLACE + 0 to 3
    s32 step;                           // Step
    s32 timer;                          // counts down to 0
    s32 stopped;                        // never set: nothing would get updated or drawn anymore, the banners neither
    s32 ready;                          // this console waits for the others
    s32 gameDone;                       // isEndingDone() has said true

    VersusEndSequence();
    ~VersusEndSequence() {}

    void start(s32 step);
    void update();                      // both every frame; nothing without a step
    void draw();

    // Where the texts come, in pixels: a new game begins with the middle of the screen and ON_BOTH.
    static void resetPositions();
    static void setSide(s32 side);      // ScreenSide: "Draw", the winners of a round and the texts of ..._AT_ONCE
    static s32 drawX, drawY;
    static s32 nextBanner;              // Banner::NO_KIND; nothing reads it here, see EndSequence::setNextBanner()
    static s32 side;
    static s32 winX, winY;              // "You Win!" and the winners of ..._ABOVE
    static s32 loseX, loseY;
    static s32 winnersX, winnersY;      // "P1 Win!"

    static s32 jinglePlaying;           // the game's music has to come back after it

    // The steps.
    void startNextRound();
    void updateNextRound();
    void startRoundWon();
    void startRoundLost();
    void updateRoundWinners();
    void updateRoundText();
    void updateRoundEnd();
    void startRoundDraw();
    void updateRoundDraw();
    void startFadeToNextRound();
    void updateFadeToNextRound();
    void startFirstAtOnce();
    void startOtherAtOnce();
    void updateAtOnce();
    void startWin();
    void startLose();
    void startLose2();
    void startDraw();
    void startPlace();
    void startPlace2();
    void startPlaceAbove();
    void updatePlaces();
    void updatePlaces2();
    void updatePlacesAbove();
    void updateText();
    void updateTouch();                 // waits for a touch
    void drawTouch();

    bool isGameDone();
    void setPlace(s8 place);            // with HAS_PLACE
    void clearPlace();
    bool areAllPlacesKnown();
    bool becomeReady();                 // true: all are
    void clearReady();
    static bool areAllReady();
};
CHECK_SIZEOF(VersusEndSequence, 0x34);

inline bool isSet(const VersusEndSequence::Function& function) { return *(const u32*)&function != 0; }

}
