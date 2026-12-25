#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Slingshot.hpp"

namespace Minigame {

// Object 343, ov128: Lakitu Launch. For 30 seconds the player shoots Spiny eggs from a sling into two pipes that
// Lakitus carry over the upper screen. Then the pipes throw them out again, one point for each. After every fourth egg
// a pipe sinks or falls for a moment. How the pipes fly changes with every game.
class LakituLaunch : public OnePlayerGame {
public:
    typedef void (LakituLaunch::*Function)(s32 index);

    enum {
        EGG_COUNT = 48,
        PIPE_COUNT = 3,                 // the third never comes
        CLOUD_COUNT = 16,
        SIGN_COUNT = 16,
        TOAD_COUNT = 2
    };

    enum State {
        PREPARE,
        PLAY,
        COUNT_EGGS,
        OVER
    };

    enum Pattern {                      // how the pipes fly
        TO_AND_FRO,
        CIRCLE,
        DIFFERENT_SPEEDS,               // to and fro, one of them fast
        RECTANGLE,
        WAVES,
        CROSSING,
        PATTERN_COUNT
    };

    enum EggState {
        EGG_WAITS,                      // in the sling
        EGG_PULLED,
        EGG_FLIES,
        EGG_FALLS,                      // as soon as it has lost its speed
        EGG_LANDS,                      // hops once more and gets legs
        EGG_WALKS,                      // out of the screen
        EGG_GONE,
        EGG_THROWN_OUT,                 // of a pipe
        EGG_STATE_COUNT
    };

    enum PipeState {
        PIPE_WAITS,
        PIPE_COMES,                     // from above
        PIPE_TO_AND_FRO,                // these five are for the patterns
        PIPE_IN_RECTANGLE,
        PIPE_IN_CIRCLE,
        PIPE_IN_WAVES,
        PIPE_CROSSES,
        PIPE_RESTS,                     // at the edge
        PIPE_SINKS,                     // a little
        PIPE_FALLS,                     // to the ground,
        PIPE_SHAKES,                    // where it frees itself
        PIPE_RISES,                     // back to its place
        PIPE_GOES_TO_MIDDLE,            // the time is up
        PIPE_THROWS_OUT,
        PIPE_LEAVES,
        PIPE_STATE_COUNT
    };

    enum RectangleStep { RECTANGLE_DOWN, RECTANGLE_RIGHT, RECTANGLE_UP, RECTANGLE_LEFT };

    enum ToadState { TOAD_NEW, TOAD_STANDS, TOAD_RUNS_LEFT, TOAD_RUNS_RIGHT, TOAD_CHOOSES, TOAD_STATE_COUNT };
    enum ToadStep { TOAD_RUNS, TOAD_TURNS, TOAD_RETURNS };                      // while he runs; the last: to his place
    enum { NO_CHOICE = 0xFF };

    struct Egg : SlingBall {            // speed: along angle, as long as it goes up
        u16 rotation;
        u16 spin;
        u16 angle;                      // of its way
        u16 timer;
        u8 active;
        u8 state;                       // EggState
        u8 visible;
        u8 unk3B;
        u8 picture;                     // 0: an egg, or in spinyPictures[] + 1
        u8 frame;
        u8 toRight;
    };
    CHECK_SIZEOF(Egg, 0x40);

    struct Pipe {
        fx32 x;                         // pixels; the lower screen's, see ScreenPicture.hpp
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        fx32 speed;                     // PIPE_GOES_TO_MIDDLE
        s32 unk14;
        s32 unk18;
        fx32 savedX;                    // before it sank or fell
        fx32 savedY;
        fx32 savedSpeedX;
        fx32 savedSpeedY;
        u32 soundID;
        u16 angle;
        u16 timer;
        u8 active;
        u8 visible;
        u8 state;                       // PipeState
        u8 savedState;
        u8 toRight;
        u8 eggs;                        // in it
        u8 shakesLeft;
        u8 step;                        // depends on the state: the direction, or RectangleStep
        u8 catches;                     // since it sank last
        u8 falls;                       // by turns it sinks and falls
    };
    CHECK_SIZEOF(Pipe, 0x40);

    struct Cloud {                      // where an egg has gone into a pipe
        fx32 x;
        fx32 y;
        s32 unk8;
        s32 unkC;
        u16 timer;
        u16 unk12;
        u8 visible;
        u8 picture;
        u8 active;
    };
    CHECK_SIZEOF(Cloud, 0x18);

    struct Sign {                       // the number of an egg that is counted
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        u16 timer;
        u16 unk12;
        u8 active;
        u8 visible;
        u8 number;
        u8 stopped;                     // it rises first
    };
    CHECK_SIZEOF(Sign, 0x18);

    struct Toad {                       // two of them stand below the sling
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        u16 timer;
        u16 unk12;
        u8 active;
        u8 state;                       // ToadState
        u8 step;                        // ToadStep
        u8 picture;                     // toadPictures[]
        u8 frame;
        u8 visible;
        u8 toRight;
        u8 excited;                     // the eggs are counted
        u8 repeats;                     // of the present choice
        u8 lastChoice;                  // 0 hopped, 1 ran, or NO_CHOICE
        u8 sameChoices;                 // in a row
    };
    CHECK_SIZEOF(Toad, 0x20);

    Egg eggs[EGG_COUNT];
    Pipe pipes[PIPE_COUNT];
    Cloud clouds[CLOUD_COUNT];
    Sign signs[SIGN_COUNT];
    Toad toads[TOAD_COUNT];
    s32 state;                          // State
    s32 lineError;                      // while the band is drawn
    s32 pattern;                        // Pattern
    u16 eggTimer;                       // until there is a new one in the sling; 0: it is there
    u16 endTimer;
    u16 firstEggLoaded;                 // that one comes without a sound
    u16 unk3532;
    u16 timeLeft;                       // seconds
    u8 loadedEgg;                       // the number + 1 of the one in the sling, or 0
    u8 newRecord;
    u8 timeStarted;
    u8 frames;                          // of the second
    u8 timeVisible;

    LakituLaunch() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~LakituLaunch();
    virtual void restart(s32 step);

    void drawToads();
    void exciteToads();
    void checkSpinies(s32 index);       // near a Toad: he runs away
    void updateToadChoosing(s32 index);
    void updateToadRunningRight(s32 index);
    void updateToadRunningLeft(s32 index);
    void updateToadStanding(s32 index);
    void updateToadNew(s32 index);
    void updateToads();
    void addToads();
    void clearToads();

    void choosePattern();

    void drawSigns();
    void updateSigns();
    void addSign(fx32 x, fx32 y, s32 number);

    void drawClouds();
    void updateClouds();
    void addCloud(fx32 x, fx32 y);

    void drawPointCount();
    void drawRecordCount();
    void end(s32 newRecord);
    void checkCounted();

    void drawPipes();
    void sendPipesAway();
    void sendPipeToMiddle(s32 index);
    void checkCaught(s32 index);
    void updatePipeLeaving(s32 index);
    void updatePipeThrowingOut(s32 index);
    void updatePipeGoingToMiddle(s32 index);
    void updatePipeRising(s32 index);
    void updatePipeShaking(s32 index);
    void updatePipeFalling(s32 index);
    void updatePipeSinking(s32 index);
    void countCatch(s32 index);
    void updatePipeResting(s32 index);
    void updatePipeCrossing(s32 index);
    void updatePipeInWaves(s32 index);
    void updatePipeInCircle(s32 index);
    void updatePipeInRectangle(s32 index);
    void updatePipeToAndFro(s32 index);
    void updatePipeComing(s32 index);
    void updatePipeWaiting(s32 index);
    void updatePipes();
    void addPipes();
    void clearPipes();

    void checkTime();
    void drawTimeLeft();
    void updateTime();

    void checkSling();                  // empty once the egg has left it
    void drawBandDot(s32 x, s32 y, s32 color);
    void drawBand();

    void throwOutEgg(s32 x, s32 y, s32 toRight);
    void landEgg(s32 index);
    void clearEggs();
    void drawEggs();
    void updateEggs();
    void startTime();
    void updateEggWaiting(s32 index);
    void updateEggPulled(s32 index);
    void updateEggFlying(s32 index);
    void updateEggFalling(s32 index);
    void updateEggLanding(s32 index);
    void updateEggWalking(s32 index);
    void removeEgg(s32 index);
    void updateEggThrownOut(s32 index);
    void loadEgg();

    void reset();

    static Object* create();

    static const Function toadFunctions[TOAD_STATE_COUNT];
    static const Function eggFunctions[EGG_STATE_COUNT];
    static const Function pipeFunctions[PIPE_STATE_COUNT];
    static const s32 crossingPlaces[2];
};
CHECK_SIZEOF(LakituLaunch, 0x353C);

extern GameProfile lakituLaunchProfile;

}
