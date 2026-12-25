#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Program.hpp"

namespace Minigame {

#define VOICES_PER_KIND 8               // SFX_MGT_LUIGI_...: Mario's, then Luigi's, Wario's and Yoshi's

// Object 341, ov128: Wanted! The upper screen's poster shows a face, and the player looks for it among up to 120 on the
// lower one. The time goes on from one level to the next: the right face gives five seconds, a wrong one takes ten.
class Wanted : public OnePlayerGame {
public:
    typedef void (Wanted::*Function)();
    typedef void (Wanted::*ItemFunction)(s32 index);

    enum { MAX_FACES = 120, MAX_PENALTIES = 16, SPOTLIGHT_COUNT = 2, WINDOW_COUNT = 1 };
    enum { GRID_WIDTH = 13, GRID_HEIGHT = 9, FACE_COLUMNS = 8, FACE_ROWS = 6 };
    enum { PATTERN_COUNT = 20, FIRST_HARD_PATTERN = 10 };       // after the first 20 levels only the last ten patterns

    enum Kind { MARIO, LUIGI, WARIO, YOSHI, KIND_COUNT };

    enum State { START, INTRO, PLAY, END, STATE_COUNT };

    enum Motion {
        PLACED,                         // invisible; gets the pattern's motion
        STAND,
        FLY_DIAGONALLY,
        FLY_BY_KIND,                    // each kind has its own direction
        MOVE_IN_COLUMNS,                // up or down
        MOVE_IN_ROWS,
        FLY_ANYWHERE,
        SWING,                          // to and fro on the way down, Mario's up
        BOUNCE,                         // off the edges
        BLINK,                          // the wrong one was touched
        MOTION_COUNT
    };

    enum SpotlightState { WAITING, CROSSING, MEETING, SPOTLIGHT_STATE_COUNT };
    enum CrossingStep { CROSS, COME_BACK, SETTLE, CROSSING_STEP_COUNT };
    enum WindowStep { OPEN_WINDOW, GROW_WINDOW, CLOSE_WINDOW, WINDOW_STEP_COUNT };

    struct Penalty {                    // "-10", falls from a wrong face
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 timer;
        u16 unkE;
        u8 active;
        u8 visible;
        u8 step;
    };

    struct Spotlight {                  // on the upper screen, a window of sprites
        fx32 x;
        fx32 y;
        fx32 speed;
        u32 soundID;                    // only the first one has a sound
        u16 timer;
        u16 frames;
        u8 active;
        u8 visible;
        u8 state;                       // SpotlightState
        u8 step;                        // CrossingStep
    };

    struct Bonus {                      // "+5", rises from the right face
        fx32 x;
        fx32 y;
        fx32 speed;
        u8 unkC[3];
        u8 timer;
        u8 active;
        u8 step;                        // it rises, stays, and the seconds are added
        u8 secondsLeft;
        u8 visible;
    };

    struct RoundWindow {                // the light goes on at the end: it opens over the whole upper screen
        fx32 x;
        fx32 y;
        fx32 radius;
        fx32 speed;                     // not used
        u8 active;
        u8 step;                        // WindowStep
    };

    Penalty penalties[MAX_PENALTIES];
    Spotlight spotlights[SPOTLIGHT_COUNT];
    Bonus bonus;
    RoundWindow windows[WINDOW_COUNT];

    fx32 faceX[MAX_FACES];
    fx32 faceY[MAX_FACES];
    fx32 faceSpeedX[MAX_FACES];         // for SWING
    fx32 faceSpeedY[MAX_FACES];
    s32 state;                          // State
    u16 faceAngles[MAX_FACES];          // with SWING the Swing
    u16 faceTimers[MAX_FACES];          // for BLINK

    u16 kindDirections[KIND_COUNT];     // for FLY_BY_KIND
    u16 foundVisible;                   // != 0: only the wanted face shows; end() sets 96, which nothing counts
    u16 foundX;
    u16 foundY;
    u16 endTimer;
    u16 time;                           // seconds
    u16 pattern;
    u16 lastPattern;
    u8 grid[GRID_WIDTH][GRID_HEIGHT];   // the places that are taken
    u8 columnDirections[FACE_COLUMNS];  // for MOVE_IN_COLUMNS
    u8 rowDirections[FACE_ROWS];
    u8 secondTimer;                     // frames

    u8 faceMotions[MAX_FACES];          // Motion
    u8 faceStarted[MAX_FACES];          // the motion has begun
    u8 faceActive[MAX_FACES];
    u8 faceKinds[MAX_FACES];            // Kind
    u8 faceVisible[MAX_FACES];

    u8 placed;                          // all faces have their places
    u8 wantedNumber;                    // until then how many have one, after it the wanted face's index + 1
    u8 foundCount;                      // only counted
    u8 notStarted;                      // only written
    u8 found;                           // the right one was touched
    u8 wantedKind;                      // Kind
    u8 windowOpen;

    Wanted() {}
    virtual s32 onCreate();
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~Wanted();
    virtual void restart(s32 step);

    void reset();
    s32 getRound() const                // 0 to 4; the screens fade out only after the last one
    {
        s32 round = score;
        while (round >= 5)
            round -= 5;
        return round;
    }

    // The states.
    void updateStart();
    void updateIntro();
    void updatePlay();
    void updateEnd();

    void countTime();
    void drawTime();
    void end(s32 found);                // the time is up, or the face was found

    void startBonus(s32 face);
    void updateBonus();
    void drawBonus();
    void addPenalty(s32 face);          // and takes the time
    void updatePenalties();
    void drawPenalties();

    // The upper screen's light.
    void startSpotlights();
    bool updateSpotlights();            // true: they are there
    void drawSpotlights();
    void waitSpotlight(s32 index);
    void crossSpotlight(s32 index);     // to the other side and back
    void crossOut(s32 index);
    void crossBack(s32 index);
    void settleSpotlight(s32 index);    // no step before leads here
    void meetSpotlight(s32 index);      // straight to the middle

    void startWindow();
    void updateWindow();
    void openWindow(s32 index);
    void growWindow(s32 index);
    void closeWindow(s32 index);
    void cutWindow(s32 index);          // sets the lines that aren't shown now
    static void onLineInterrupt();
    static void swapLineWindows();

    // The faces.
    void choosePattern();
    void chooseWanted();                // and hangs up the poster
    void placeFace();                   // one, somewhere in the grid, or all of them at once in rows
    void placeRows();
    void placeInRow(s32 face, s32 x, s32 y);
    bool touch(s32 face);
    void touchFaces();
    void updateFaces();
    void drawFaces();
    void drawFoundFace();

    void updatePlaced(s32 face);
    void updateStand(s32 face);
    void updateFlyDiagonally(s32 face);
    void updateFlyByKind(s32 face);
    void updateMoveInColumns(s32 face);
    void updateMoveInRows(s32 face);
    void updateFlyAnywhere(s32 face);
    void updateSwing(s32 face);
    void updateBounce(s32 face);
    void updateBlink(s32 face);
    void moveFace(s32 face, const fx32* speeds);
    void wrapAround(s32 face);          // from one edge of the screen to the other

    static u16 getRandomAngle() { return getRandomBelow(16) << 12; }

    // true: it had run out before.
    static bool countDown(u16& timer)
    {
        if (timer == 0)
            return true;
        timer--;
        if ((s16)timer < 0)
            timer = 0;
        return false;
    }

    static Object* create();

    static const ItemFunction crossingFunctions[CROSSING_STEP_COUNT];
    static const ItemFunction spotlightFunctions[SPOTLIGHT_STATE_COUNT];
    static const ItemFunction windowFunctions[WINDOW_STEP_COUNT];
    static const Function stateFunctions[STATE_COUNT];
    static const ItemFunction motionFunctions[MOTION_COUNT];

    // How fast each kind is, in pixels per frame.
    static const fx32 diagonalSpeeds[KIND_COUNT];
    static const fx32 ownDirectionSpeeds[KIND_COUNT];
    static const fx32 columnSpeeds[KIND_COUNT];
    static const fx32 rowSpeeds[KIND_COUNT];
    static const fx32 anyDirectionSpeeds[KIND_COUNT];
    static const fx32 bounceSpeeds[KIND_COUNT];
};
CHECK_SIZEOF(Wanted, 0x3318);

extern GameProfile wantedProfile;

}
