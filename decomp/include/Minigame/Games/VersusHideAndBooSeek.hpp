#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusRanking.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// ov129: Hide and Boo Seek for 2 to 4 players. The same as the game for one (HideAndBooSeek), but everybody rubs the dark
// away on their own screen, and a Boo is a point for the first one who finds it; for the others it has another color. The
// number of rounds isn't fixed: there is one time for all of them, and only the round in which it runs out is the last
// one. Instead of Luigi a lamp shines around on the wall of the upper screen, and sometimes there is a Boo on it.
class VersusHideAndBooSeek : public VersusGame {
public:
    typedef void (VersusHideAndBooSeek::*StateFunction)();
    typedef void (VersusHideAndBooSeek::*IndexFunction)(s32 index);

    enum { BOO_COUNT = 24, SMOKE_COUNT = 16, NO_BOO = 0xFF };

    enum Phase {
        START,
        LIGHT_OFF,                      // the large Boo pulls the rope
        SEARCH,
        COUNT,                          // the finders' names come up
        FINISH
    };

    enum BooState {
        BOO_START,
        BOO_IN_LIGHT,
        BOO_FADE_OUT,                   // the dark comes over it
        BOO_HIDDEN,
        BOO_HIDDEN_AND_STILL,           // for a moment; nobody sets it
        BOO_FOUND,
        BOO_COME_OUT,                   // the time is up: it shows itself
        BOO_ESCAPE                      // turns around and disappears
    };

    enum BooFrame { BOO_TONGUE_FRAME = 3, BOO_BACK_FRAME = 6, BOO_FRAMES = 7 };     // booPictures[], for each direction

    enum LargeBooState { LARGE_BOO_START, LARGE_BOO_COME_IN, LARGE_BOO_LOOK, LARGE_BOO_PULL, LARGE_BOO_GO };

    enum LampState { LAMP_START, LAMP_MOVE, LAMP_OFF };

    enum NameState { NAME_WAIT, NAME_RISE, NAME_STILL };

    struct Boo {
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 angle;                      // where it goes
        u16 timer;
        u16 frameTimer;
        u16 turnTimer;                  // BOO_ESCAPE: until it turns around
        u16 laughTimer;                 // until its sound
        u8 fade;                        // 0 to 16, for the blending
        u8 active;
        u8 state;                       // BooState
        u8 unk19;
        u8 visible;
        u8 priority;                    // the sprites', 1: behind the dark
        u8 found;
        u8 frame;                       // BooFrame
        u8 facesRight;
        u8 kind;                        // 0: stands still in the dark; others: how fast it is
        u8 number;                      // the found ones, from 0
        u8 loud;                        // one of them all makes the sounds
        u8 player;                      // who has found it
    };
    CHECK_SIZEOF(Boo, 0x24);

    struct Mark {                       // "!"
        fx32 x;
        fx32 y;
        u8 timer;
        u8 active;
        u8 visible;
    };
    CHECK_SIZEOF(Mark, 0xC);

    struct Smoke {
        fx32 x;
        fx32 y;
        u16 timer;
        s16 unkA;
        u8 frame;
        u8 active;
        u8 visible;
    };
    CHECK_SIZEOF(Smoke, 0x10);

    struct Name {                       // of who has found a Boo
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 timer;
        u8 active;
        u8 visible;
        u8 number;                      // the Boo's
        u8 state;                       // NameState
        u8 player;
    };
    CHECK_SIZEOF(Name, 0x18);

    struct LargeBoo {
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 rotation;
        u16 frameTimer;
        u16 timer;
        s16 unk16;
        u8 frame;
        u8 visible;
        u8 state;                       // LargeBooState
        u8 unk1B;
        u8 active;
        u8 step;                        // of the animation
        u8 pullsUp;                     // LARGE_BOO_PULL: first down, then up
    };
    CHECK_SIZEOF(LargeBoo, 0x20);

    struct Rope {
        fx32 x;
        fx32 y;
        u8 active;
        u8 visible;
    };

    struct Lamp {                       // its light, a round hole in the dark
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 angle;                      // where it goes
        u16 unkE;
        u8 active;
        u8 state;                       // LampState
        u8 visible;
        u8 unk13;
    };
    CHECK_SIZEOF(Lamp, 0x14);

    struct WallBoo {                    // for the lamp
        fx32 x;
        fx32 y;
        u8 active;
        u8 visible;
        u8 frame;
        u8 frameTimer;
        u8 step;
    };
    CHECK_SIZEOF(WallBoo, 0x10);

    VersusScoreboard scoreboard;
    PlayerCursors cursors;
    VersusRanking ranking;
    Net::PacketByte unk290;             // 0, nobody reads it
    Net::PacketInt foundBoos;           // a bit for each
    Boo boos[BOO_COUNT];
    Mark marks[BOO_COUNT];
    Smoke smokes[SMOKE_COUNT];
    Name names[BOO_COUNT];
    LargeBoo largeBoos[1];
    Rope rope;
    Lamp lamps[1];
    WallBoo wallBoo;
    s32 phase;                          // Phase
    s32 touchX;                         // in pixels
    s32 touchY;
    s32 lastTouchX;                     // where the last line has ended
    s32 lastTouchY;
    u32 rubSound;                       // Sound::runSound()
    u16 waitTimer;
    u16 countTimer;                     // after the last name; FINISH: until the end sequence
    u16 flickerTimer;
    u16 seconds;                        // left, for all rounds
    u16 secondFrames;                   // 0 to 59
    u8 touching;
    u8 won;                             // nobody has found more
    u8 searching;                       // all Boos are in the dark
    u8 foundCount;
    u8 loudBoo;                         // the last one that wasn't found
    u8 level;                           // in the tables; from the sixth round on they come in a random order
    u8 flickerStep;                     // of the light when it comes on again
    u8 booCount;
    u8 firstFound;                      // NO_BOO: none
    u8 timeUp;                          // or somebody else has found more
    u8 timeVisible;
    u8 timeRuns;
    u8 endStarted;

    VersusHideAndBooSeek() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusHideAndBooSeek();
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);        // a round one, only on the lower screen
    virtual void restart(s32 step);
    virtual void onHighScore();         // left over from the game for one: nobody calls it

    void drawWallBoo();
    void updateWallBoo();
    void showWallBoo();
    void hideWallBoo();

    // index: always 0, also for the large Boo.
    void turnLampOff();
    void updateLampOff(s32 index);
    void updateLampMove(s32 index);
    void updateLampStart(s32 index);
    void drawLamp();
    void updateLamp();
    void startLamp();
    void hideLamp();

    void stopTime();
    void startTime();
    void drawTheTime();
    void updateTime();
    void setupTime();

    void updateFlicker();               // the light of the upper screen comes on
    void drawRope();
    void updateRope();
    void showRope();
    void hideRope();

    void drawLargeBoo();
    void updateLargeBooGo(s32 index);
    void updateLargeBooPull(s32 index);
    void updateLargeBooLook(s32 index);
    void updateLargeBooComeIn(s32 index);
    void updateLargeBooStart(s32 index);
    void updateLargeBoo();
    void startLargeBoo();
    void hideLargeBoo();

    void drawNames();
    void clearNames();
    BOOL areNamesMoving();
    void updateNames();
    void addName(s32 boo);
    void addNames();                    // for all that are found

    void drawSmoke();
    void updateSmoke();
    void addSmoke(s32 boo);

    void drawMarks();
    void updateMarks();
    void addMark(s32 boo);

    void checkAllHidden();
    void checkEnd();

    void drawBoos();
    void showHiddenBoos();
    void checkFound(s32 boo);
    void avoidLight(s32 boo);
    void moveHidden(s32 boo);
    void updateBooEscape(s32 boo);
    void updateBooComeOut(s32 boo);
    void updateBooFound(s32 boo);
    void updateBooHiddenAndStill(s32 boo);
    void updateBooHidden(s32 boo);
    void updateBooFadeOut(s32 boo);
    void bounce(s32 boo);               // off the edges of the screen
    void move(s32 boo);
    void hideBoos();
    void updateBooInLight(s32 boo);
    void updateBooStart(s32 boo);
    void animate(s32 boo);
    void updateBoos();
    void setupLevel();

    void rub();
    void readTouch();
    void clear();

    void updateFinish();
    void updateCount();
    void updateSearch();
    void updateLightOff();
    void updateStart();

    static Object* create();

    static const StateFunction phaseFunctions[];        // by Phase and so on
    static const IndexFunction largeBooFunctions[];
    static const IndexFunction booFunctions[];
    static const IndexFunction lampFunctions[];

    // Sprites, tiles of FILE_VERSUS_BOO_SPRITE_TILES.
    static GXOamAttr* wallBooPictures[5];
    static GXOamAttr* lampPicture;
    static GXOamAttr* foundBooPictures[14];             // like booPictures, for those that somebody else has found

    // Two pictures of the wall, one below the other.
    void setLight(bool on) { setBG3Offset(0, on ? 0 : 256); }
};
CHECK_SIZEOF(VersusHideAndBooSeek, 0xAE0);

extern GameProfile versusHideAndBooSeekProfile;

}
