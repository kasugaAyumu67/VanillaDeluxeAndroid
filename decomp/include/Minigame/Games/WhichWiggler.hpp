#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/PuzzleWiggler.hpp"

namespace Minigame {

// Object 353, ov128: Which Wiggler? The upper screen shows a Wiggler; the player touches the one with the same body
// among those on the lower screen. Each one that is found gives a star and five seconds, a wrong one costs ten and
// makes the others wake up or get angry. The levels before UNLIMITED_LEVEL have a fixed arrangement and number, then
// both are random.
class WhichWiggler : public OnePlayerGame {
public:
    typedef void (WhichWiggler::*StateFunction)();

    enum {
        START_SECONDS = 20,
        MAX_SECONDS = 50,
        BONUS_SECONDS = 5,
        LOST_SECONDS = 10,
        UNLIMITED_LEVEL = 10,
        LOSS_COUNT = 16
    };

    // "+5" where the right one was found. It rises and waits; when it is gone, the seconds are added one by one.
    struct TimeBonus {
        enum Step { RISES, STAYS, ADDS_SECONDS };

        fx32 x;                                 // pixels on the lower screen
        fx32 y;
        fx32 speedY;
        u8 timer;
        u8 active;
        u8 step;                                // Step
        u8 secondsLeft;
        u8 visible;
    };
    CHECK_SIZEOF(TimeBonus, 0x14);

    // "-10" where a wrong one was touched. It sinks and waits.
    struct TimeLoss {
        enum Step { SINKS, STAYS };

        fx32 x;
        fx32 y;
        fx32 speedY;
        u16 timer;
        u8 active;
        u8 visible;
        u8 step;                                // Step
    };
    CHECK_SIZEOF(TimeLoss, 0x14);

    StateFunction updateFunction;
    s32 startTimer;
    s32 timer;
    s32 secondsLeft;
    s32 secondTimer;                            // frames
    PuzzleWiggler wigglers[MAX_PUZZLE_WIGGLERS];
    PuzzleWiggler* wanted;                      // one of them
    u8 found;

    WhichWiggler() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~WhichWiggler();
    virtual void restart(s32 step);

    void loadBackgrounds();

    // The states: each start function sets the update function.
    void startLevel();
    void updateLevelStart();                    // its number is shown
    void startPlay();
    void updatePlay();
    void startEnd();                            // found, or no time left
    void updateEnd();
    void waitForNextLevel();
    void updateNextLevel();
    void startShowWanted();                     // where it was, below "Game Over"
    void updateShowWanted();
    void updateNothing();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static void drawTimeBonus();
    static void updateTimeBonus(s32* seconds);
    static void startTimeBonus(fx32 x, fx32 y);
    static void clearTimeBonus();

    static void drawTimeLosses();
    static void updateTimeLosses();
    static void startTimeLoss(fx32 x, fx32 y);
    static void clearTimeLosses();

    static Object* create();

    static s32 startCoins;                      // they are neither shown nor saved
    static s16 unused105D20;                    // counts up while a game runs
    static TimeBonus timeBonuses[1];
    static TimeLoss timeLosses[LOSS_COUNT];

private:
    void drawWigglersOnLower();
};
CHECK_SIZEOF(WhichWiggler, 0x2F54);

extern GameProfile whichWigglerProfile;

}
