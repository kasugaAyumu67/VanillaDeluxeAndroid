#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

#define SLIDE_COUNT 4                   // also how many Marios there can be, and how many goals on each side
#define SLIDES_WIDTH 256
#define SLIDES_HEIGHT 336               // of the picture on both screens; the space between them counts
#define SLIDES_TOP -184                 // y of its first row: 0 is the upper edge of the lower screen

// ov129, objects 362 and 363: Mario's Slides for two teams. Marios slide down the four slides to the lower screen and up to
// the upper one, over every line that somebody has drawn between two slides. At the end a star sends Mario back, a Piranha
// Plant eats him: then the team at that end has lost. Each console shows its own team's side on the lower screen, so
// for one of the teams everything is turned by half.
class VersusMariosSlides : public VersusGame {
public:
    enum State {                        // state
        STARTING,
        PLAYING,
        ENDING,                         // until the timer is over
        OVER
    };

    enum Side { LOWER, UPPER };         // whose ends the goals are, as everything is noted down here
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
        FIRST_LINE = 3,                 // the first of those between the slides: each has a number of its own
        LAST_LINE = 255
    };

    Vec2 marios[SLIDE_COUNT];           // in whole pixels, like all places here but the goals'
    u8 marioLines[SLIDE_COUNT];         // Line: what each of them is on
    s32 directions[SLIDE_COUNT];        // Direction
    s32 columns[SLIDE_COUNT];           // the slide each of them starts on
    s32 delays[SLIDE_COUNT];            // 0
    bool goesUp[SLIDE_COUNT];
    s32 marioCount;                     // 1 or 2
    s32 state;                          // State
    bool won;                           // this console's team
    bool over;
    Vec2 lineStarts[SLIDE_COUNT];       // each player's new line, from one slide to the next; -1: none
    Vec2 lineEnds[SLIDE_COUNT];
    Vec2 touchStarts[SLIDE_COUNT];      // -1: none
    Vec2 touches[SLIDE_COUNT];
    Vec2 lastDot;                       // for checksLine
    s32 bottom;                         // where the slides end
    s32 top;
    bool startFound[SLIDE_COUNT];       // the player's line has touched a slide
    bool endFound[SLIDE_COUNT];         // and another one
    bool drawsLine;                     // these three say what drawDot() does: draws a line for good,
    bool drawsBoard;                    // one that is there from the start,
    bool checksLine;                    // or only looks whether there is room for one
    bool blocked;                       // there isn't
    u8 lineNumber;                      // the next line's
    u8 (*drafts)[SLIDES_HEIGHT];        // Line, by x and y: what the players are drawing,
    u8 (*lines)[SLIDES_HEIGHT];         // and what is there
    s32 goals[SLIDE_COUNT][2];          // Goal; the second index is the Side
    Vec2 goalPositions[SLIDE_COUNT][2];
    s32 player;                         // whose line it is about
    s32 speeds[SLIDE_COUNT];            // each Mario's, 32nds of a pixel per frame
    s32 progress[SLIDE_COUNT];
    s32 unk2C4;                         // 1
    s32 plantTimers[SLIDE_COUNT][2];
    s32 plantFrames[SLIDE_COUNT][2];
    bool eaten[SLIDE_COUNT][2];         // the plant has got Mario
    s32 starTimer;
    s32 starFrame;
    u16 unk318;
    s32 timer;
    s32 startTimer;                     // counts down from 60; nobody looks at it
    bool rests[SLIDE_COUNT];            // the player's stylus doesn't move
    u32 drawSound;
    s32 unk32C;                         // counts down from 0
    s32 unk330;
    s32 arrowFrames[SLIDE_COUNT];       // how long the player has touched one of the arrows at the edges
    bool hurries[SLIDE_COUNT];          // each Mario: a player of the team that he comes to touches an arrow
    bool touchesArrow[SLIDE_COUNT];
    u8 sides[SLIDE_COUNT];              // Side, each player's
    s32 unk350;
    s32 lineColor;                      // for drawLine()
    s32 points;
    u8 unk35C[0x10];
    PlayerCursors cursors;

    VersusMariosSlides() {}
    virtual s32 onCreate();
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusMariosSlides() {}
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);
    virtual void restart(s32 step);

    virtual void unkFunction80();       // empty; nobody calls these two
    virtual bool isSetting1();

    void shuffleGoals(s32 side, s32 column);    // after Mario has come to the star there
    s32 findColumn(s32 x);              // -1: not on a slide
    void placeGoals(s32 stars);
    void clearDraft();                  // the player's, and removes it from the screen
    void updateArrows();
    void updateLines();
    bool isBlocked(const Vec2& from, const Vec2& to);
    bool step(s32 mario, s32 direction);       // false: there is no line
    void moveMario(s32 mario);
    void restoreUpperScreen();          // what is there without the drafts, on the console's own upper screen
    void restoreLowerScreen();
    void restoreScreen();               // the one with the player's side
    void saveUpperScreen();
    void saveLowerScreen();
    void saveScreen();
    void placeMarios();
    void startGame();
    void draw();

    static Object* create();
    static Object* create2();           // the same

    static const u32 archives[];
    static const u32 archives2[];       // the same

private:
    void drawShownDot(s32 x, s32 y, s32 color, s32 size);
    void blockAt(s32 x, s32 row);
    bool finishLine(s32 lastX, s32 lastY);
    void rejectLine();
    s32 getPitch(s32 mario) const;
    void move(s32 mario);
    void enterSlide(s32 mario, s32 way, s32 direction, s32 pitch);
    void follow(s32 mario, s32 way1, s32 way2, s32 way3, s32 way4, s32 way5, s32 back);
    void arrive(s32 mario, s32 side);
    bool isShownAbove(s32 side) const;
};
CHECK_SIZEOF(VersusMariosSlides, 0x3AC);

extern GameProfile versusMariosSlidesProfile;
extern GameProfile versusMariosSlides2Profile;

}
