#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Slingshot.hpp"

namespace Minigame {

// Object 342, ov128: Bob-omb Squad. Bob-ombs come down on parachutes over both screens, and the player shoots them with
// cannonballs from a sling before they reach the four flowers. Each further one that the same ball hits gives twice as
// many points. Hitting the Lakitu who comes by blows up all Bob-ombs. Every ten Bob-ombs the game gets faster; it ends
// with the last flower.
class BobombSquad : public OnePlayerGame {
public:
    typedef void (BobombSquad::*Function)(s32 index);

    enum {
        BOMB_COUNT = 30,
        SIGN_COUNT = 30,
        OAR_COUNT = 3,
        TOAD_COUNT = 2,
        BALL_COUNT = 48,
        BLAST_COUNT = 30,
        FLOWER_COUNT = 4
    };

    enum State { PREPARE, PLAY, OVER };

    enum BombState {
        BOMB_WAITS,
        BOMB_FALLS,                     // straight down, or
        BOMB_SWAYS,
        BOMB_THROWN,                    // from the side in an arc
        BOMB_DIVES,                     // at a flower, once it is on the lower screen
        BOMB_HIT,                       // whirls away
        BOMB_BLOWS_UP,                  // because of the Lakitu
        BOMB_STATE_COUNT
    };

    enum Sway { SWAY_SLOWS_DOWN, SWAY_RIGHT, SWAY_LEFT };

    enum BallState {
        BALL_WAITS,                     // in the sling
        BALL_PULLED,
        BALL_FLIES,
        BALL_ROLLS,                     // nothing sets this
        BALL_GONE,
        BALL_STATE_COUNT
    };

    enum ToadState { TOAD_NEW, TOAD_RUNS_LEFT, TOAD_RUNS_RIGHT, TOAD_HOPS, TOAD_STATE_COUNT };

    enum LakituState {
        LAKITU_WAITS,
        LAKITU_COMES,                   // already flies to and fro
        LAKITU_FLIES,
        LAKITU_TURNS,
        LAKITU_LEAVES,
        LAKITU_STATE_COUNT
    };

    enum AirshipState {
        AIRSHIP_WAITS,                  // as background 2 of the upper screen
        AIRSHIP_COMES,
        AIRSHIP_FLIES,
        AIRSHIP_LEAVES,
        AIRSHIP_STATE_COUNT
    };

    enum BlastKind { SMALL_BLAST, LARGE_BLAST = 2 };
    enum FlowerPicture { BLOOMING, EATEN };

    struct Bomb {
        fx32 x;                         // pixels; the lower screen's, see ScreenPicture.hpp
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        fx32 offsetX;                   // drawn this far from the place; while it whirls
        fx32 offsetY;
        fx32 radius;                    // of the offset
        u32 soundID;
        fx32 scale;
        u16 angle;                      // how it leans
        u16 direction;                  // of the speed
        u16 timer;
        u16 unk2A;
        u8 active;
        u8 visible;
        u8 unk2E;
        u8 state;                       // BombState
        u8 started;
        u8 sway;                        // Sway
        u8 unk32;
        u8 picture;                     // 0, the only one
        u8 target;                      // the flower
        u8 soundPlayed;
        u8 level;                       // how fast the game was
    };
    CHECK_SIZEOF(Bomb, 0x38);

    struct Sign {                       // the points for something
        fx32 x;
        fx32 y;
        u16 points;
        u16 timer;                      // 0: not used
    };
    CHECK_SIZEOF(Sign, 0xC);

    struct Oar {                        // of the airship; swings
        fx32 x;
        fx32 y;
        s32 unk8;
        s32 unkC;
        s16 angle;
        u16 unk12;
        u8 active;
        u8 visible;
        u8 swingsBack;
    };
    CHECK_SIZEOF(Oar, 0x18);

    struct Toad {                       // two of them run around below the sling
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        u16 timer;
        u8 unk12;
        u8 state;                       // ToadState
        u8 step;                        // running: 1 turns around; hopping: 1 doesn't stop
        u8 picture;                     // toadPictures[]
        u8 frame;
        u8 active;
        u8 visible;
        u8 toRight;                     // of the first run
        u8 rounds;                      // how often he has hopped to both sides
    };
    CHECK_SIZEOF(Toad, 0x1C);

    struct Ball : SlingBall {
        u16 angle;                      // of its way
        u16 timer;
        u8 active;
        u8 state;                       // BallState
        u8 visible;
        u8 hits;
    };
    CHECK_SIZEOF(Ball, 0x38);

    struct Blast {
        fx32 x;
        fx32 y;
        u16 timer;
        u16 points;                     // that come after it, or 0
        u8 active;
        u8 frame;
        u8 visible;
        u8 kind;                        // BlastKind
        u8 flower;                      // its number + 1, 0: not at a flower
    };
    CHECK_SIZEOF(Blast, 0x14);

    struct Lakitu {
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u32 soundID;
        u16 timer;
        u8 active;
        u8 visible;
        u8 state;                       // LakituState
        u8 toRight;                     // also his picture: lakituPictures[]
        u8 turns;                       // that are left
    };
    CHECK_SIZEOF(Lakitu, 0x1C);

    struct Flower {
        fx32 x;
        fx32 y;
        u8 active;
        u8 visible;
        u8 picture;                     // FlowerPicture
    };
    CHECK_SIZEOF(Flower, 0xC);

    struct Airship {                    // x and y are those of the background
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 timer;
        u8 active;
        u8 state;                       // AirshipState
    };
    CHECK_SIZEOF(Airship, 0x14);

    Bomb bombs[BOMB_COUNT];
    Sign signs[SIGN_COUNT];
    Oar oars[OAR_COUNT];
    Toad toads[TOAD_COUNT];
    Ball balls[BALL_COUNT];
    Blast blasts[BLAST_COUNT];
    Lakitu lakitu;
    Flower flowers[FLOWER_COUNT];
    Airship airship;
    s32 state;                          // State
    s32 lineError;                      // while the band is drawn
    u16 endTimer;
    u16 unk3ADA;
    u16 ballTimer;                      // until there is a new one in the sling; 0: it is there
    u16 unk3ADE;
    u16 firstBallLoaded;                // that one comes without a sound
    u16 unk3AE2;
    u16 bombTimer;                      // until the next one
    u16 bombCount;                      // so far
    u16 level;                          // one more with every ten
    u16 freezeTimer;                    // everything but the blasts stands still: the Lakitu was hit
    u8 unk3AEC[3];
    u8 loadedBall;                      // the number + 1 of the one in the sling, or 0
    u8 unk3AF0;
    u8 unk3AF1;
    u8 timeStarted;                     // the clock of Lakitu Launch; here nothing uses it
    u8 unk3AF3;
    u8 lakituActive;

    BobombSquad() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~BobombSquad();
    virtual void restart(s32 step);

    void drawOars();
    void updateOars();
    void addOars();
    void clearOars();

    void updateAirshipLeaving(s32 index);
    void updateAirshipFlying(s32 index);
    void updateAirshipComing(s32 index);
    void updateAirshipWaiting(s32 index);
    void updateAirship();
    void startAirship();
    void hideAirship();

    void drawFlowers();
    void growFlowers();
    void clearFlowers();

    void drawLakitu();
    void checkLakituHit(s32 index);
    void updateLakituLeaving(s32 index);
    void updateLakituTurning(s32 index);
    void updateLakituFlying(s32 index);
    void updateLakituComing(s32 index);
    void updateLakituWaiting(s32 index);
    void updateLakitu();
    void callLakitu();                  // the next one, if there is none

    void drawBlasts();
    void updateBlasts();
    void addBlast(fx32 x, fx32 y, s32 kind, s32 points, s32 flower);    // flower: number + 1, or 0

    void checkEnd();
    void drawPointCount();
    void drawRecordCount();
    void drawSigns();
    void updateSigns();
    void addPoints(s32 blast, s32 points);

    void checkSling();                  // empty once the ball has left it
    void drawBandDot(s32 x, s32 y, s32 color);
    void drawBand();

    void drawToads();
    void stopToads(s32 step);
    void updateToadHopping(s32 index);
    void updateToadRunningRight(s32 index);
    void updateToadRunningLeft(s32 index);
    void updateToadNew(s32 index);
    void updateToads();
    void addToads();

    void drawBombs();
    void checkBombLeft(s32 index);      // the screens
    void checkFlowers(s32 index);       // near a bomb
    void chooseFlower(s32 index);
    void playBombSound(s32 index);
    void updateBombBlowingUp(s32 index);
    void updateBombHit(s32 index);
    void updateBombDiving(s32 index);
    void updateBombThrown(s32 index);
    void updateBombSwaying(s32 index);
    void updateBombFalling(s32 index);
    void updateBombWaiting(s32 index);
    void updateBombs();
    void checkBombHit(s32 index);
    void addBombs();

    void clearBalls();
    void drawBalls();
    void updateBalls();
    void startTime();
    void updateBallWaiting(s32 index);
    void updateBallPulled(s32 index);
    void updateBallFlying(s32 index);
    void updateBallRolling(s32 index);
    void removeBall(s32 index);
    void loadBall();

    void reset();

    static Object* create();

    static const Function toadFunctions[TOAD_STATE_COUNT];
    static const Function airshipFunctions[AIRSHIP_STATE_COUNT];
    static const Function ballFunctions[BALL_STATE_COUNT];
    static const Function lakituFunctions[LAKITU_STATE_COUNT];
    static const Function bombFunctions[BOMB_STATE_COUNT];

private:
    void removeBomb(s32 index)
    {
        bombs[index].active = false;
        bombs[index].visible = false;
    }

    void turnLakitu(fx32 x);
    void leanRight(s32 index);
    void leanLeft(s32 index);
    fx32 getStartSpeed();               // down
    fx32 getSwaySpeed() const { return level * FX32(0.03125) + FX32(0.375); }
};
CHECK_SIZEOF(BobombSquad, 0x3AF8);

extern GameProfile bobombSquadProfile;

}
