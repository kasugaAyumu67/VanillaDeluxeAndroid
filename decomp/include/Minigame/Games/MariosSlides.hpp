#pragma once

#include "Math/Vec.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Object 345, ov128: Mario's Slides. Marios come down the slides and take every line between two slides that they meet. The
// player draws more such lines on the lower screen, so that each Mario comes to a star and not to a Piranha Plant. Five
// rounds are a level.
class MariosSlides : public OnePlayerGame {
public:
    enum {
        SLIDE_COUNT = 4,                // also how many goals there are
        WIDTH = 256,
        HEIGHT = 344,                   // of the picture on both screens; the space between them counts
        TOP = -192,                     // y of its first row: 0 is the upper edge of the lower screen
        MAX_GLITTER = 128,
        ROUNDS_PER_LEVEL = 5,
        LEVEL_COUNT = 10
    };

    enum State {                        // state
        NEXT_ROUND,
        PLAYING,
        ENDING,                         // until endTimer is over
        OVER
    };

    enum Goal { PLANT, STAR };

    enum Direction {
        NOWHERE = -1,
        UP_LEFT,
        UP,
        UP_RIGHT,
        LEFT,
        RIGHT,
        DOWN_LEFT,
        DOWN,
        DOWN_RIGHT
    };

    enum Line {                         // what is at a place in lines
        NO_LINE,
        SLIDE,
        FIRST_LINE,                     // those that are there from the start on the upper screen,
        LOWER_LINE,                     // on the lower screen: a new line can't cross it nor what comes after it
        FIRST_OWN_LINE,                 // the player's: each has a number of its own
        LAST_LINE = 255
    };

    struct Level {
        s32 marioCount;
        s32 starCount;
        s32 speed;                      // from 1
        s32 upperLines;                 // on the upper screen, 0: none, 1: five, 2 and 3: a denser pattern of eleven. When
                                        // the level is a random one some are missing, but not with 3
        s32 lowerLines;                 // 1: three on the lower screen
        s32 delay;                      // seconds from one Mario to the next
        s32 speedUp;                    // 1: after every second round, 2: after each
    };
    CHECK_SIZEOF(Level, 0x1C);

    struct Glitter {                    // comes out of the stars at the end of a level
        Vec2 position;
        Vec2 velocity;
        s32 timer;                      // up to 16
        u8 active;
    };
    CHECK_SIZEOF(Glitter, 0x20);

    Vec2 marios[SLIDE_COUNT];           // in whole pixels, like all places here but the goals'
    u8 marioLines[SLIDE_COUNT];         // Line: what each of them is on
    s32 directions[SLIDE_COUNT];        // Direction
    s32 columns[SLIDE_COUNT];           // the slide each of them starts on
    s32 unk2574[SLIDE_COUNT];
    u8 arrived[SLIDE_COUNT];
    s32 delays[SLIDE_COUNT];            // frames until each of them starts
    s32 marioCount;                     // 1 to 3
    s32 arrivedCount;
    s32 state;                          // State
    u8 won;
    u8 lost;
    Vec2 lineStart;                     // the new line, from one slide to the next; -1: none
    Vec2 lineEnd;
    Vec2 touchStart;                    // -1: none
    Vec2 touch;
    Vec2 lastDot;                       // for checksLine
    s32 bottom;                         // where the slides end
    u8 startFound;                      // the new line has touched a slide
    u8 endFound;                        // and another one
    u8 drawsLine;                       // these three say what drawDot() does: draws a line for good,
    u8 drawsBoard;                      // one that is there from the start,
    u8 checksLine;                      // or only looks whether there is room for one
    u8 blocked;                         // there isn't
    u8 lineNumber;                      // the next line's
    u8 (*draft)[HEIGHT];         // Line, by x and row: what the player is drawing,
    u8 (*lines)[HEIGHT];         // and what is there
    s32 goals[SLIDE_COUNT];             // Goal
    Vec2 goalPositions[SLIDE_COUNT];    // these two count for the stars; they move at the end of a level
    Vec2 goalVelocities[SLIDE_COUNT];
    s32 starFlightTime;                 // only counted
    Glitter glitter[MAX_GLITTER];
    s32 speed;                          // 16ths of a pixel per frame, up to 100
    s32 progress;
    s32 unk3674;                        // 1
    s32 rounds;                         // done in this level
    s32 plantTimers[SLIDE_COUNT];
    s32 plantFrames[SLIDE_COUNT];
    u8 eaten[SLIDE_COUNT];              // the plant has got Mario
    s32 starTimers[SLIDE_COUNT];
    s32 starFrames[SLIDE_COUNT];
    u16 unk36C0;
    s32 endTimer;
    s32 bannerTimer;                    // of "Level"
    u8 rests;                           // the stylus has been still since the new line began
    u32 drawSound;
    s32 boardTimer;                     // OVER: how long everything is still to be seen after a loss
    s32 level;
    s32 arrowFrames;                    // how long the player has touched one of the arrows at the edges
    u8 hurries;                         // they do, so the Marios are fast
    u8 unk36E1;                         // no lines while it is set, which never happens
    u8 touchesArrow;
    s32 roundTimer;                     // frames until the next round; always 0
    s32 lineColor;                      // for drawLine()
    s32 points;                         // rounds done in this game
    u8 unk36F0[0x10];

    MariosSlides() {}
    virtual s32 onCreate();
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MariosSlides() {}
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);
    virtual void restart(s32 step);
    virtual void onDisplaySetup();      // empty
    virtual bool isUnk2Set();           // settings is 1

    static Object* create();

    void placeGoals(s32 stars);
    void clearDraft();                  // and removes it from the screen
    void updateArrows();
    void updateLine();
    u8 isBlocked(Vec2 from, Vec2 to);
    bool step(s32 mario, s32 direction);        // false: there is no line
    void moveMarios();
    void restoreScreens();              // what is there without the draft
    void saveScreens();
    void startRound();
    void startLevel();
    void draw();

    static const Level levels[LEVEL_COUNT];

private:
    void clearDots(u8 (*dots)[HEIGHT])
    {
        for (s32 x = 0; x < WIDTH; x++) {
            for (s32 row = 0; row < HEIGHT; row++)
                dots[x][row] = NO_LINE;
        }
    }

    bool isOccupied(s32 x, s32 y) const;
    void rejectLine();
    s32 getPitch(s32 mario) const;
    void leaveLine(s32 mario, s32 way, s32 pitch);
    void follow(s32 mario, s32 way1, s32 way2, s32 way3, s32 way4, s32 way5, s32 back);
    void findLine(s32 lastX, s32 lastY);
    bool addLine();
    void finishRound();
    void updateStars();
    void drawStarFlight();
};
CHECK_SIZEOF(MariosSlides, 0x3700);

extern GameProfile mariosSlidesProfile;

}
