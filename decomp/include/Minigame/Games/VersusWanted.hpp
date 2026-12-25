#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

// ov129, object 384: Wanted! for up to four players, who all look for the same face among the others on the lower screen. A
// point for the one who touches it first; a wrong one costs a point and a second without touching. 30 seconds for all rounds
// together.
class VersusWanted : public VersusGame {
public:
    typedef void (VersusWanted::*StateFunction)();
    typedef void (VersusWanted::*IndexFunction)(s32 index);

    enum { MAX_HEADS = 120, SPOTLIGHT_COUNT = 2, ROUNDS_PER_GROUP = 5, LEVEL_COUNT = 3 };

    enum Face { MARIO, LUIGI, WARIO, YOSHI, FACE_COUNT };       // wantedHeadPictures[]

    enum State {
        WAITING,                        // two frames
        SEARCHLIGHTS,                   // two spotlights find the poster on the dark upper screen; the heads get their places
        PLAYING,
        ROUND_END                       // only the wanted one is left, and the light goes on
    };

    enum Grid {                         // rows of heads, 32 pixels apart
        NO_GRID,                        // all over the screen, some behind others
        GRID_2X2,                       // one of each face
        GRID_4X4,
        GRID_8X6,
        GRID_5X5
    };

    enum LayoutMotion {
        STILL,
        DIAGONAL,                       // all up to the left; not used
        BY_FACE,                        // each face in a direction of its own
        COLUMNS,                        // each column up or down
        ROWS,                           // each row to the left or right
        SCATTERED,                      // each head in a direction of its own; not used
        SWINGING,                       // to and fro, and up or down
        BOUNCING,                       // off the edges
        LAYOUT_MOTION_COUNT
    };

    enum HeadMotion {
        STARTING,                       // for a frame, then the layout's
        FIRST_MOTION,                   // + LayoutMotion
        BLINKING = FIRST_MOTION + LAYOUT_MOTION_COUNT,          // a wrong one that somebody has touched; then STARTING
        HEAD_MOTION_COUNT
    };

    // "P1 +1" where the wanted one was, and a hand for the other players.
    class PlusMark : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        PlusMark();
        ~PlusMark();
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(PlusMark, 0x30);

    // "P1 -1" at a wrong one.
    class MinusMark : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        MinusMark();
        ~MinusMark();
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(MinusMark, 0x30);

    struct FallingThing {
        s32 unk0;
        fx32 y;
        fx32 speed;
        u16 timer;
        u16 unkE;
        u8 active;
        u8 unk11;
        u8 step;
    };
    CHECK_SIZEOF(FallingThing, 0x14);

    // A hole in the dark of the upper screen, from the window of the sprites.
    struct Spotlight {
        enum Kind {
            NOT_YET,                    // until the timer is over
            LONG_SHOW,                  // both cross the screen and come back
            SHORT_SHOW                  // they only meet in the middle
        };

        fx32 x;                         // in pixels
        fx32 y;
        fx32 speed;
        u32 soundID;
        u16 timer;
        u16 frame;
        u8 active;
        u8 visible;
        u8 kind;                        // Kind
        u8 step;                        // of LONG_SHOW
    };
    CHECK_SIZEOF(Spotlight, 0x18);

    struct TimeBonus {
        s32 unk0;
        fx32 y;
        fx32 speed;
        u8 unkC[3];
        u8 timer;
        u8 active;
        u8 step;
        u8 seconds;                     // still to come
        u8 unk13;
    };
    CHECK_SIZEOF(TimeBonus, 0x14);

    // A round hole there that grows, from window 0 and an interrupt in every line.
    struct Circle {
        enum Step { CLOSED, GROWING, OPEN };

        fx32 x;                         // in pixels
        fx32 y;                         // not used: always the middle of the screen
        fx32 radius;
        fx32 speed;                     // not used
        u8 active;
        u8 step;                        // Step
    };
    CHECK_SIZEOF(Circle, 0x14);

    struct Penalty {
        s32 timer;                      // the player can't touch anything for so long
        s32 x;                          // where the mistake was, for drawPenalties()
        s32 y;
    };

    VersusScoreboard scoreboard;        // at the bottom of the upper screen; comes down to the lower one at the end
    FallingThing fallingThings[16];     // left over: nothing starts one
    Spotlight spotlights[SPOTLIGHT_COUNT];
    TimeBonus timeBonus;                // left over as well
    Circle circles[1];
    Penalty penalties[4];
    PlusMark plusMarks[4];
    MinusMark minusMarks[4];
    SpritePool plusPool;
    SpritePool minusPool;
    fx32 headX[MAX_HEADS];              // the middle of the head, in pixels. Those with a smaller number are in front
    fx32 headY[MAX_HEADS];
    fx32 speedX[MAX_HEADS];             // SWINGING
    fx32 speedY[MAX_HEADS];
    s32 unkE9C[4];
    s32 state;                          // State
    u16 angles[MAX_HEADS];              // the direction; SWINGING: a SwingPhase
    u16 headTimers[MAX_HEADS];          // BLINKING
    u16 faceAngles[FACE_COUNT];         // BY_FACE
    u16 targetShown;                    // after the round
    u16 targetX;                        // in pixels
    u16 targetY;
    u16 endTimer;
    u16 timeLeft;                       // in seconds
    u16 layout;                         // the number in gridTables[] and the others
    u16 lastLayout;
    u16 waitTimer;
    u8 cells[13][9];                    // NO_GRID: the places that are taken, 20 pixels apart
    u8 columnsDown[8];                  // COLUMNS
    u8 rowsLeft[6];                     // ROWS
    u8 secondFrames;
    u8 unk112C;
    u8 headMotions[MAX_HEADS];          // HeadMotion
    u8 headSteps[MAX_HEADS];            // of the motion
    u8 headActive[MAX_HEADS];
    u8 faces[MAX_HEADS];                // Face
    u8 headVisible[MAX_HEADS];
    u8 ready;                           // all heads have their places
    u8 target;                          // the number of the wanted one + 1. Before that, how many heads have a place
    u8 unk1387;                         // 1 until the players can touch something
    u8 found;                           // in time
    u8 wantedFace;                      // Face
    u8 resultTimer;

    VersusWanted() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void postDestroy(BaseReturnState state);
    virtual ~VersusWanted();
    virtual void restart(s32 step);

    static Object* create();

    // ---------------------------------------------------------------- VersusWantedEffects.cpp

    void drawPenalties();               // empty
    void updatePenalties();
    void startPenalty(s32 x, s32 y, s32 player);
    void clearPenalties();

    static void onLineInterrupt();
    static void swapLineWindows();
    void drawCircle(s32 index);
    void updateCircle();
    void startCircle();
    void stopCircle(s32 index);         // these three: Circle::Step
    void growCircle(s32 index);
    void waitForCircle(s32 index);

    void updateTimeBonus();

    void drawSpotlights();
    bool updateSpotlights();            // true: the show is over
    void startSpotlights();
    void updateShortShow(s32 index);
    void updateReturn(s32 index);       // these two: LONG_SHOW
    void updateCrossing(s32 index);
    void updateLongShow(s32 index);
    void updateWaitingLight(s32 index);

    void drawTime();
    void updateTime();
    void drawHeads();
    void updateFallingThings();
    void drawTarget();

    // ---------------------------------------------------------------- VersusWanted.cpp

    // The heads' motions.
    void updateBlinking(s32 head);
    void updateBouncing(s32 head);
    void updateSwinging(s32 head);
    void updateScattered(s32 head);
    void updateRows(s32 head);
    void updateColumns(s32 head);
    void updateByFace(s32 head);
    void updateDiagonal(s32 head);
    void updateStill(s32 head);
    void updateStarting(s32 head);
    void wrapAround(s32 head);
    void updateHeads();

    bool endRound(bool found);
    void updateTouches();

    void placeInGrid();
    void placeHeads();
    void chooseWanted();                // and puts up the poster
    void chooseLayout();
    void clear();

    // The states.
    void updateRoundEnd();
    void updatePlaying();
    void updateSearchlights();
    void updateWaiting();

    static const u32 archives[];
    static const StateFunction stateFunctions[];
    static const IndexFunction motionFunctions[HEAD_MOTION_COUNT];
    static const IndexFunction circleFunctions[];
    static const IndexFunction spotlightFunctions[];
    static const IndexFunction longShowFunctions[];

    // What the layouts of a level are like.
    static const u8 grids0[], grids1[], grids2[];               // Grid
    static const u8 motions0[], motions1[], motions2[];         // LayoutMotion
    static const u8 targetInFront0[], targetInFront1[], targetInFront2[];
    static const u16 headCounts0[], headCounts1[], headCounts2[];
    static const u8* const gridTables[LEVEL_COUNT];
    static const u8* const motionTables[LEVEL_COUNT];
    static const u8* const targetInFrontTables[LEVEL_COUNT];
    static const u16* const headCountTables[LEVEL_COUNT];

    // In pixels per frame, for each face.
    static const fx32 diagonalSpeeds[FACE_COUNT];
    static const fx32 byFaceSpeeds[FACE_COUNT];
    static const fx32 columnSpeeds[FACE_COUNT];
    static const fx32 rowSpeeds[FACE_COUNT];
    static const fx32 scatterSpeeds[FACE_COUNT];
    static const fx32 swingSpeeds[FACE_COUNT];                  // at most
    static const fx32 swingSpeedsY[FACE_COUNT];
    static const fx32 swingAccelerations[FACE_COUNT];
    static const fx32 bounceSpeeds[FACE_COUNT];

private:
    s32 getRoundInGroup() const         // the first and the last of a group are special
    {
        s32 round = score;
        while (round >= ROUNDS_PER_GROUP)
            round -= ROUNDS_PER_GROUP;
        return round;
    }

    void moveHead(s32 head, const fx32* speeds)
    {
        headX[head] += FX_Mul(FX_Cos(angles[head]), speeds[faces[head]]);
        headY[head] += FX_Mul(FX_Sin(angles[head]), speeds[faces[head]]);
    }

    void giveOtherFace(s32 head);
    void placeGrid(s32 columns, s32 rows, s32 left, s32 top);
    bool isTouched(s32 head, s32 player) const;
};
CHECK_SIZEOF(VersusWanted, 0x138C);

extern GameProfile versusWantedProfile;

}
