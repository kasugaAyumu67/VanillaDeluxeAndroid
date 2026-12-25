#pragma once

#include "Minigame/DataFile.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Quaternion.hpp"

namespace Minigame {

// Object 347, ov128: Snowball Slalom. The player rolls a snowball up a winding course with strokes of the stylus, past
// rocks and penguins, until it lands on the snowman's body behind the goal. The faster, the better; the ball grows on the
// way, and each crash costs a part of it. The course is a new one for every game: 16 blocks wide, from the last row to
// the first. x and y are pixels in it, with y downwards.
class SnowballSlalom : public OnePlayerGame3D {
public:
    typedef void (SnowballSlalom::*FlakeFunction)(s32 index);

    enum {
        SCREEN_GAP = 80,
        LOWER_SCREEN_Y = 192 + SCREEN_GAP,          // from the top of the upper screen
        VIEW_HEIGHT = LOWER_SCREEN_Y + 192,
        SMALLEST_RADIUS = FX32(4),
        BLOCK_SIZE = 16,                // pixels
        COURSE_WIDTH = 16,              // blocks
        COURSE_LENGTH = 368,
        MAX_OBSTACLES = 128,
        MAX_DECORATIONS = 128,
        RIM_POINTS = 32,                // around the ball, where it can touch something
        MAX_POWDER = 32,
        MAX_FLAKES = 50
    };

    enum State { COUNTDOWN, ROLL, GOAL, ROLL_ON, TIME_UP, DONE };

    // What a block of the course is. The snow walls at both sides have an edge in the middle of a block; where it moves by a
    // block, the slope takes two blocks next to each other, the left one first. IN: the course gets narrower on the way up.
    enum Block {
        SNOW,
        WALL,
        LEFT_EDGE,                      // the wall is at the left
        LEFT_EDGE_IN_1,
        LEFT_EDGE_IN_2,
        LEFT_EDGE_OUT_1,
        LEFT_EDGE_OUT_2,
        RIGHT_EDGE,
        RIGHT_EDGE_IN_1,
        RIGHT_EDGE_IN_2,
        RIGHT_EDGE_OUT_1,
        RIGHT_EDGE_OUT_2,
        OBSTACLE,                       // a rock or a penguin stands on it
        GOAL_LINE,
        GOAL_LINE_LEFT_EDGE,
        GOAL_LINE_RIGHT_EDGE,
        HOLE,                           // no course has these: the same edges with a hole in place of the wall
        LEFT_HOLE_EDGE,
        LEFT_HOLE_EDGE_IN_1,
        LEFT_HOLE_EDGE_IN_2,
        LEFT_HOLE_EDGE_OUT_1,
        LEFT_HOLE_EDGE_OUT_2,
        RIGHT_HOLE_EDGE,
        RIGHT_HOLE_EDGE_IN_1,
        RIGHT_HOLE_EDGE_IN_2,
        RIGHT_HOLE_EDGE_OUT_1,
        RIGHT_HOLE_EDGE_OUT_2,
        GOAL_LINE_LEFT_HOLE_EDGE,
        GOAL_LINE_RIGHT_HOLE_EDGE,
        WALL_PATTERN,                   // four pictures of the wall to break the monotony
        BLOCK_COUNT = WALL_PATTERN + 4
    };

    enum Turn { STRAIGHT, IN, OUT };    // what a side of the course does in a row

    enum ObstacleKind { ROCK, PENGUIN };

    enum DecorationKind { TREE, SNOWMAN = 3, DECORATION_KIND_COUNT };       // 0 to 2 are all trees

    enum FlakePattern { CHOOSE_PATTERN, STORM, DRIFT, FLAKE_PATTERN_COUNT };
    enum FlakeStep { START, TO_RIGHT, TO_LEFT, STOP, FLAKE_STEP_COUNT };
    enum FallStep { START_FALL, FALL_FASTER, FALL_SLOWER, FALL_STEP_COUNT };

    // Snow that the ball throws up. Nothing ever starts one.
    struct Powder {
        Vec3 position;                  // z: the height
        Vec3 velocity;
        s32 timer;                      // <= 0: until it lands
        s32 size;                       // in snowPictures, 0 is the largest
        u8 active;

        Powder();
        ~Powder();
    };

    // A flake of the falling snow, in front of everything. Each screen shows it with a picture of its own.
    struct Flake {
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        fx32 fastestSpeedY;
        u16 timer;                      // before it moves to the side
        u16 sideTimer;                  // how long it does so
        u16 fallTimer;
        u8 active;
        u8 pattern;                     // FlakePattern
        u8 step;                        // FlakeStep, of the pattern
        u8 fallStep;                    // FallStep
        u8 visible;
        u8 lowerSize;                   // in snowPictures
        u8 upperSize;
    };

    // The course's blocks (Block), column by column. The game's compiler puts the first one into the two bytes that the class
    // above leaves free at its end; others don't, so it is missing here. Use getBlock().
    u16 blocksAfterFirst[COURSE_WIDTH * COURSE_LENGTH - 1];
    Vec2 position;                      // of the ball's middle
    Vec2 lastPosition;
    Vec2 start;                         // a board lies there
    Vec2 soundPosition;                 // where its rolling was heard last
    fx32 rolledBack;                    // so far below its highest place, where there is no new snow
    fx32 goalX;                         // the middle of the course there; nobody reads it
    Vec2 velocity;
    Vec2 scroll;                        // the top left corner of the upper screen
    Vec2 stylus;                        // whole pixels, on the screen
    Vec3s rotation;                     // x: from rolling, z: where to
    Vec3s lastRotation;
    Vec3 up;                            // these two are only set
    Quaternion orientation;
    fx32 radius;
    ModelFile modelFile;
    Model model;                        // a snowman's head
    void* modelData;
    u8 blocked[RIM_POINTS];             // the points of the rim in a wall or an obstacle, after the last correction
    u8 touched[RIM_POINTS];             // the same for the whole frame
    u8 overHole[RIM_POINTS];
    u8 obstacleActive[MAX_OBSTACLES];
    Vec2 obstacles[MAX_OBSTACLES];
    s32 obstacleKinds[MAX_OBSTACLES];   // ObstacleKind
    u8 obstacleHit[MAX_OBSTACLES];      // a penguin gets angry
    u8 decorationActive[MAX_DECORATIONS];
    s32 decorationKinds[MAX_DECORATIONS];                   // DecorationKind
    Vec2 decorations[MAX_DECORATIONS];
    s32 animationTimer;                 // of the penguins, 0 to 31
    s32 timeLeft;                       // frames
    s32 time;
    u8 hitObstacle;                     // in this frame
    u8 fellIntoHole;
    u8 hitPenguin;
    Vec2 penguinPosition;
    s32 lost;
    s32 state;                          // State
    u8 onLowerScreen;                   // the main engine, whose 3D picture is the ball
    s32 countdown;                      // frames
    s32 startY;                         // whole pixels
    s32 goalY;
    s32 length;                         // COURSE_LENGTH
    s32 endTimer;
    s32 timeShownTimer;                 // how long the time stays after the goal; a touch ends it
    Powder powder[MAX_POWDER];
    Flake flakes[MAX_FLAKES];

    SnowballSlalom();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~SnowballSlalom();
    virtual void restart(s32 step);
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();

    u16& getBlock(s32 x, s32 row)
    {
        u16* second = blocksAfterFirst;
        return second[x * COURSE_LENGTH + row - 1];
    }

    void reset();
    void buildCourse();
    void drawCourse();                  // the rows around both screens into the backgrounds' maps
    void drawRow(s32 row, s32 upper);   // upper: into the left half of the maps
    void updateMatrix();                // and the camera

    void collide();
    bool isWall(Vec2 point);
    bool hitsObstacle(Vec2 point);
    bool isHole(Vec2 point);

    void clearPowder();
    void updatePowder();
    void drawPowder();

    void startFlakes();
    void updateFlakes();
    void drawFlakes();

    // The patterns, and their steps.
    void chooseFlakePattern(s32 index);
    void updateStorm(s32 index);
    void startStorm(s32 index);
    void stormRight(s32 index);
    void stormLeft(s32 index);
    void stopStorm(s32 index);
    void updateDrift(s32 index);
    void startDrift(s32 index);
    void driftRight(s32 index);
    void driftLeft(s32 index);
    void stopDrift(s32 index);
    void startFall(s32 index);
    void fallFaster(s32 index);
    void fallSlower(s32 index);

    static Object* create();

    static const FlakeFunction patternFunctions[FLAKE_PATTERN_COUNT];
    static const FlakeFunction stormFunctions[FLAKE_STEP_COUNT];
    static const FlakeFunction driftFunctions[FLAKE_STEP_COUNT];
    static const FlakeFunction fallFunctions[FALL_STEP_COUNT];

private:
    void updateCountdown();
    void updateRoll(fx32 lastScrollY);
    void updateRollOn(fx32 lastScrollY);
    void updateTimeUp();
    void steer();
    void growSnowball();
    void playRollSound();
    void countTime();
    void followBall(fx32 lastScrollY);                      // scrolls; never back
    void setSpeed(fx32 speed);
    void bounce();
    void crumble(fx32 x, fx32 y, fx32 size);                // snow flies off
    void placeObstacle(s32 x, s32 row);
    void drawObstacles();
    void drawDecorations();
    void drawTimeLeft();
};
CHECK_SIZEOF(SnowballSlalom, 0x7BB8);

extern GameProfile snowballSlalomProfile;

// The game's own pictures, for Picture.hpp and ScreenPicture.hpp
extern GXOamAttr* penguinPictures[16];              // 8 of it standing there and 8 angry ones
extern GXOamAttr* rockPicture;
extern GXOamAttr* boardPicture;                     // at the start
extern GXOamAttr* snowPictures[5];                  // from large to small
extern GXOamAttr* snowmanPictures[2];
extern GXOamAttr* treePicture;
extern GXOamAttr* ballMarkerPicture;                // on the bar with the way to the goal
extern GXOamAttr* courseBarPicture;

}
