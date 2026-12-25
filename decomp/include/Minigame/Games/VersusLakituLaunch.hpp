#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/Slingshot.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

#define LAUNCH_PLAYERS 4
#define LAUNCH_SHOTS 48
#define LAUNCH_CLOUDS 16
#define LAUNCH_POPUPS 32
#define LAUNCH_TOADS 2
#define LAUNCH_MAX_CAUGHT 127

#define LAUNCH_GROUND_Y 168             // on the lower screen, in pixels

// ov129, object 370: Lakitu Launch. Every player has a pair of Lakitus with a basket on the upper screen and shoots Spiny
// eggs up from the sling on the lower one. Whoever's basket catches an egg gets the point for it, no matter who has shot it.
// At the end the baskets are emptied and the eggs counted. The slings are all in the same place: everybody sees the own one,
// and the others' eggs only on the upper screen.
class VersusLakituLaunch : public VersusGame {
public:
    typedef void (VersusLakituLaunch::*Function)(s32 index);

    enum State {
        PREPARE,                        // after restart(); at first onCreate() does the same
        PLAY,
        COUNT,                          // the eggs in the baskets
        FINISHED
    };

    enum Result { LOST, WON, DRAWN };

    enum ShotState {
        SHOT_WAITS,                     // in the sling
        SHOT_PULLED,
        SHOT_FLIES,
        SHOT_FALLS,
        SHOT_BOUNCES,                   // on the ground, and becomes a Spiny
        SHOT_WALKS,
        SHOT_GONE,
        SHOT_COUNTED,                   // out of a basket
        SHOT_STATE_COUNT
    };

    enum LakituState {
        LAKITU_WAITS,                   // for the start
        LAKITU_CIRCLES,                 // these three: all in the same way in one game
        LAKITU_FLIES_SQUARE,
        LAKITU_FLIES_EIGHT,
        LAKITU_GATHERS,                 // for the counting
        LAKITU_COUNTS,
        LAKITU_LEAVES,
        LAKITU_STATE_COUNT
    };
    enum { PATTERN_COUNT = 3 };

    enum FlightStep { FLIGHT_STARTS, FLIGHT_COMES_DOWN, FLIGHT_GOES_ON, FLIGHT_STEP_COUNT };

    enum SquareSide {                   // SIDE_VERTICAL and SIDE_BACK are bits
        SIDE_TOP,                       // to the left
        SIDE_VERTICAL,                  // the left one, down
        SIDE_BACK,                      // the bottom, to the right
        SIDE_RIGHT                      // up
    };

    enum ToadState {
        TOAD_STARTS,
        TOAD_STANDS,
        TOAD_GOES_LEFT,
        TOAD_GOES_RIGHT,
        TOAD_CHOOSES,                   // what comes next
        TOAD_STATE_COUNT
    };

    enum WalkStep { WALKS_AWAY, TURNS_ROUND, WALKS_HOME };

    struct Shot : SlingBall {           // x and y are on the two screens, see ScreenPicture.hpp
        u16 rotation;
        u16 spin;
        u16 angle;                      // where it flies
        u16 timer;
        u8 used;
        u8 state;                       // ShotState
        u8 visible;
        u8 unk3B;
        u8 spiny;                       // 0: an egg; 1 to 4 a Spiny that walks to the left, 5 to 8 to the right
        u8 step;
        u8 toRight;
        u8 player;                      // while the eggs are counted, the one who gets the point
        u8 color;                       // of the player who has shot it
    };
    CHECK_SIZEOF(Shot, 0x44);

    struct Lakitu {                     // a player's two with the basket
        fx32 x;
        fx32 y;
        fx32 speedX;                    // or of the angles
        fx32 speedY;
        fx32 speed;                     // on the way to the counting
        fx32 radiusX;
        fx32 radiusY;
        s32 unk1C;
        s32 unk20;
        s32 angleX;
        s32 angleY;
        u32 soundID;
        u16 direction;
        u16 timer;
        u8 used;
        u8 visible;
        u8 state;                       // LakituState
        u8 unk37;
        u8 side;                        // SquareSide
        u8 caughtCount;
        u8 unk3A;
        u8 step;                        // FlightStep
        u8 unk3C;
        u8 unk3D;
        u8 unk3E;
        u8 nameHidden;                  // no arrow with the name anymore: this player has hit the own basket
    };
    CHECK_SIZEOF(Lakitu, 0x40);

    struct Cloud {                      // where an egg was caught
        fx32 x;
        fx32 y;
        s32 unk8;
        s32 unkC;
        u16 timer;
        u8 unk12[2];
        u8 visible;
        u8 frame;
        u8 used;
        u8 unk17;
    };
    CHECK_SIZEOF(Cloud, 0x18);

    struct Popup {                      // a player's points while they are counted
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        u16 timer;
        u16 unk12;
        u8 used;
        u8 visible;
        u8 number;
        u8 stopped;
        u8 player;
    };
    CHECK_SIZEOF(Popup, 0x1C);

    struct Toad {                       // they stand to the left and right of the sling
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        u16 timer;
        u16 unk12;
        u8 used;
        u8 state;                       // ToadState
        u8 step;                        // WalkStep
        u8 picture;                     // of toadPictures[]
        u8 frame;
        u8 visible;
        u8 toRight;
        u8 cheering;                    // at the end; before, they only look around and run away from falling eggs
        u8 repeats;
        u8 lastChoice;                  // 1: it has walked, 0: not, NO_CHOICE
        u8 sameChoices;                 // one after the other
    };
    CHECK_SIZEOF(Toad, 0x20);
    enum { NO_CHOICE = 0xFF };

    VersusScoreboard scoreboard;
    Shot shots[LAUNCH_SHOTS];
    Lakitu lakitus[LAUNCH_PLAYERS];
    Cloud clouds[LAUNCH_CLOUDS];
    Popup popups[LAUNCH_POPUPS];
    Toad toads[LAUNCH_TOADS];
    u16 countdownTimer;
    u16 countdown;                      // seconds
    u8 countdownRunning;
    u8 countdownVisible;
    s32 state;                          // State
    s32 lineError;                      // while a rubber band is drawn
    s32 pattern;                        // LakituState - LAKITU_CIRCLES
    u16 reloadTimers[LAUNCH_PLAYERS];   // 0: nothing to load
    u16 timer;
    u16 firstShotLoaded;
    u16 unk14DC;
    u16 seconds;
    u8 loadedShot;                      // the number + 1 of the shot in the own sling, or 0
    u8 result;                          // Result
    u8 unk14E2;
    u8 frames;                          // of the second
    u8 clockRunning;
    u8 unk14E5;
    u8 unk14E6[LAUNCH_PLAYERS];
    u8 caughtShots[LAUNCH_PLAYERS][LAUNCH_MAX_CAUGHT];      // their colors, in each basket

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusLakituLaunch() {}
    virtual void restart(s32 step);

    void drawCountdown();
    void updateCountdown();
    void startCountdown();
    void hideCountdown();

    void drawToads();
    void startCheering();
    void avoidShots(s32 index);
    void chooseToad(s32 index);
    void updateToadRight(s32 index);
    void updateToadLeft(s32 index);
    void updateToadStanding(s32 index);
    void startToad(s32 index);
    void updateToads();
    void setupToads();
    void clearToads();

    void choosePattern();

    void drawPopups();
    void updatePopups();
    void addPopup(fx32 x, fx32 y, s32 number, s32 player);

    void drawClouds();
    void updateClouds();
    void addCloud(fx32 x, fx32 y);

    void finish();
    void checkCounted();
    void drawLakitus();
    void sendLakitusAway();
    void gatherLakitu(s32 index);
    void checkCatch(s32 index);
    void updateLakituLeaving(s32 index);
    void updateLakituCounting(s32 index);
    void updateLakituGathering(s32 index);
    void flyEight(s32 index);
    void comeDownForEight(s32 index);
    void startEight(s32 index);
    void updateLakituEight(s32 index);
    void flySquare(s32 index);
    void comeDownForSquare(s32 index);
    void startSquare(s32 index);
    void updateLakituSquare(s32 index);
    void flyCircle(s32 index);
    void comeDownForCircle(s32 index);
    void startCircle(s32 index);
    void updateLakituCircling(s32 index);
    void updateLakituWaiting(s32 index);
    void updateLakitus();
    void setupLakitus();
    void clearLakitus();

    void checkTimeUp();
    void drawClock();
    void updateClock();

    void checkSling();                  // empty once the shot has left it
    void drawBandDot(s32 x, s32 y, s32 color);
    void drawBand();

    void addCountedShot(s32 x, s32 y, s32 toRight, u8 player);
    void landShot(s32 index);
    void clearShots();
    void drawShots();
    void updateShots();
    void updateShotWaiting(s32 index);
    void updateShotPulled(s32 index);
    void updateShotFlying(s32 index);
    void updateShotFalling(s32 index);
    void updateShotBouncing(s32 index);
    void updateShotWalking(s32 index);
    void removeShot(s32 index);
    void updateShotCounted(s32 index);
    void loadSlings();

    void reset();

    static Object* create();

    static const Function squareFunctions[FLIGHT_STEP_COUNT];
    static const Function eightFunctions[FLIGHT_STEP_COUNT];
    static const Function circleFunctions[FLIGHT_STEP_COUNT];
    static const Function toadFunctions[TOAD_STATE_COUNT];
    static const Function lakituFunctions[LAKITU_STATE_COUNT];
    static const Function shotFunctions[SHOT_STATE_COUNT];
};
CHECK_SIZEOF(VersusLakituLaunch, 0x16E8);

extern GameProfile versusLakituLaunchProfile;

}
