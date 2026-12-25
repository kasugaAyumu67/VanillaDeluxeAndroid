#pragma once

#include "Minigame/DataFile.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/SpriteAnimation.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusRanking.hpp"

namespace Minigame {

// Object 361, ov129: Snowball Slalom for two to four players, a race. Everybody rolls a snowball up the same winding course
// with strokes of the stylus, past rocks and snowmen; the balls push each other away. Who is behind may roll faster. The
// game for one player is SnowballSlalom in ov128, with half the course. x and y are pixels in the course, with y downwards.
class VersusSnowballSlalom : public VersusGameDouble3D {
public:
    typedef void (VersusSnowballSlalom::*FlakeFunction)(s32 index);

    enum {
        BLOCK_SIZE = 16,                // pixels
        COURSE_WIDTH = 16,              // blocks
        COURSE_LENGTH = 768,
        MAX_OBSTACLES = 128,
        MAX_DECORATIONS = 128,
        RIM_POINTS = 32,                // around a ball, where it can touch something
        MAX_FLAKES = 50
    };

    // GOAL and ROLL_ON are left from the game for one player.
    enum State { COUNTDOWN, RACE, GOAL, ROLL_ON, RACE_OVER, RANKING, DONE };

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
        OBSTACLE,                       // a rock or a snowman stands on it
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

    // No course has a penguin here, and its tiles aren't loaded. The first ball that touches a snowman breaks it.
    enum ObstacleKind { ROCK, PENGUIN, SNOWMAN };

    enum DecorationKind { TREE, STANDING_SNOWMAN = 3, DECORATION_KIND_COUNT };      // 0 to 2 are all trees

    enum FlakePattern { CHOOSE_PATTERN, STORM, DRIFT, FLAKE_PATTERN_COUNT };
    enum FlakeStep { START, TO_RIGHT, TO_LEFT, STOP, FLAKE_STEP_COUNT };
    enum FallStep { START_FALL, FALL_FASTER, FALL_SLOWER, FALL_STEP_COUNT };

    // A player's ball.
    class Snowball {
    public:
        VersusSnowballSlalom* game;
        s32 player;
        s32 bumpTimer;                  // until it can push another one again
        Vec2 position;                  // of its middle
        Vec2 lastPosition;
        Vec2 start;                     // a board lies there
        Vec2 soundPosition;             // where its rolling was heard last
        fx32 rolledBack;                // so far below its highest place, where there is no new snow
        fx32 maxSpeed;
        Vec2 velocity;
        Vec2 stylus;                    // whole pixels, on the screen
        Vec3s rotation;                 // x: from rolling, z: where to
        Vec3s lastRotation;
        fx32 radius;
        Vec2 penguinPosition;
        Model model;                    // a snowman's head
        u8 blocked[RIM_POINTS];         // the points of the rim in a wall or an obstacle, after the last correction
        u8 touched[RIM_POINTS];         // the same for the whole frame
        u8 overHole[RIM_POINTS];
        u8 hitObstacle;                 // in this frame
        u8 fellIntoHole;
        u8 hitPenguin;
        u8 unk17B;                      // 1
        u8 arrived;

        Snowball(VersusSnowballSlalom* game_, s32 player_);
        virtual ~Snowball();

        bool create();
        void reset();
        void draw();
        void updateMatrix();

        void saveLast();
        void steer();                   // moves it with the stylus
        void roll();                    // turns it as it moves
        void collide();
        void loseSnow(fx32 amount, const Vec2& place);
        void slowDown();                // behind the goal
        void speedUp();                 // too late: on the spot

        bool isWall(const Vec2& point);
        bool hitsObstacle(const Vec2& point);
        bool isHole(const Vec2& point);

    private:
        void setSpeed(fx32 speed);
        void updateMaxSpeed();
        void push();
        void grow();
        void playRollSound();
        void bounce();
    };
    CHECK_SIZEOF(Snowball, 0x180);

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

    s32 animationTimer;                 // of the penguins, 0 to 31
    s32 timeLeft;                       // frames
    s32 times[4];
    s32 clockTimer;                     // the same as timeLeft: where the time stands
    s32 arrivedCount;
    u8 arrived[4];
    s32 state;                          // State
    u8 onLowerScreen;                   // this console's ball; nobody reads it
    s32 countdown;                      // frames
    s32 endTimer;
    s32 timeShownTimer;                 // 0
    Vec2 scroll[4];                     // the top left corner of each player's upper screen
    s32 blinkTimer;                     // of the own name before the start, 0 to 59
    VersusRanking ranking;
    s32 ranks[4];                       // 0 to 3
    Snowball* snowballs[4];             // NULL: no player
    s32 nameTimers[4];                  // how long the names of the others stay
    s32 startY;                         // whole pixels
    s32 goalY;
    s32 length;                         // COURSE_LENGTH
    fx32 goalX;                         // the middle of the course there; nobody reads it
    u16 blocks[COURSE_WIDTH][COURSE_LENGTH];                // Block
    u8 obstacleActive[MAX_OBSTACLES];
    u8 snowmanBroken[MAX_OBSTACLES];    // no longer in the way
    Vec2 obstacles[MAX_OBSTACLES];
    SpriteAnimation snowmen[MAX_OBSTACLES];
    s32 obstacleKinds[MAX_OBSTACLES];   // ObstacleKind
    u8 obstacleHit[MAX_OBSTACLES];      // a penguin gets angry
    u8 decorationActive[MAX_DECORATIONS];
    s32 decorationKinds[MAX_DECORATIONS];                   // DecorationKind
    Vec2 decorations[MAX_DECORATIONS];
    u16 map[32 * 32 * 4];               // what BG2 gets in the next vertical blank; only the first half
    Flake flakes[MAX_FLAKES];

    VersusSnowballSlalom();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusSnowballSlalom();
    virtual void restart(s32 step);
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();

    // Of this console's player.
    const Vec2& getScroll() const { return scroll[Net::localAid]; }

    void playDistantSFX(s32 sfxID, const Vec2& place);      // of another player's ball: quieter if it is further away
    void updateCameras();               // and the balls' places in the pictures
    void collideSnowballs();
    void copyMap();
    void drawCourse();                  // the rows around both screens into the map
    void drawRow(s32 row, s32 upper);   // upper: into its left half
    void buildCourse();
    void reset();

    void updateRanks();
    s32 getRank(s32 player);
    bool isDraw();

    void throwSnow(fx32 x, fx32 y, fx32 size);              // from a ball

    void drawFlakes();
    void updateFlakes();
    void startFlakes();

    // The flakes' patterns, and their steps.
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

    static const GXOamAttr* const penguinPictures[16];      // 8 of it standing there and 8 angry ones
    static const GXOamAttr* const rockPicture;
    static const GXOamAttr* const boardPicture;             // at the start
    static const GXOamAttr* const snowPictures[5];          // from large to small
    static const GXOamAttr* const snowmanPictures[2];
    static const GXOamAttr* const treePicture;
    static const GXOamAttr* const courseBarPicture;         // the way to the goal; the balls on it: snowballPicture
    static const GXOamAttr* const barArrows[4];             // each player's
    static const GXOamAttr* const rankPictures[4];          // "1st" to "4th"

private:
    void placeObstacle(s32 x, s32 row);
    void scrollBackgrounds();
    void updateCountdown();
    void updateRace();
    void updateRaceOver();
    void updateClock();
    void updateArrivals();
    void followBalls(const fx32* lastScrollY);              // scrolls; never back
    void showOvertakers();
    bool areAllMelted();
    void rankAll();
    void showRanking();
    void drawBarMarker(s32 player);
    void drawOwnName();
    void drawOtherNames();
    void drawObstacles();
    void drawDecorations();
    void drawTimeLeft();
};
CHECK_SIZEOF(VersusSnowballSlalom, 0xC54C);

extern GameProfile versusSnowballSlalomProfile;

// The larger the ball, the more there is of the snow. growth: its radius beyond that of a new one.
inline s16 getSnowValue(fx32 least, fx32 growth, s32 tenths) { return least + growth * tenths / 10 / 60; }

inline void VersusSnowballSlalom::throwSnow(fx32 x, fx32 y, fx32 size)
{
    Vec3 place(x - FX32(128), getScroll().y - y + FX32(272), size);
    u32 emitterID1 = Particle::Handler::runEmitter(0, 4, place, NULL, NULL, NULL, NULL);        // of the games' own file
    u32 emitterID2 = Particle::Handler::runEmitter(0, 5, place, NULL, NULL, NULL, NULL);

    fx32 growth = size - FX32(4);
    SPLEmitter* emitter = Particle::Handler::getSPLEmitter(emitterID1);
    if (emitter != NULL) {
        emitter->radius = (s16)(FX32(3) + growth * 11 / 60);
        emitter->initVelocityPosition = getSnowValue(FX32(1.2), growth, 36);
        emitter->initVelocityAxis = getSnowValue(FX32(1.4), growth, 26);
        emitter->baseScale = getSnowValue(FX32(0.4), growth, 8);
    }
    emitter = Particle::Handler::getSPLEmitter(emitterID2);
    if (emitter != NULL) {
        emitter->initVelocityPosition = getSnowValue(FX32(1.8), growth, 62);
        emitter->baseScale = getSnowValue(FX32(1.5), growth, 45);
    }
}

}
