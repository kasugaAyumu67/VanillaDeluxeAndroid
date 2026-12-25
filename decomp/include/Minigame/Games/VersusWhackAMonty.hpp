#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

// ov129, object 377: Whack-a-Monty for up to four players, who all see the same twenty holes. A Monty Mole is a point for
// the one who touches it first and flies onto that player's pile on the upper screen; Luigi costs three. 30 seconds.
class VersusWhackAMonty : public VersusGame {
public:
    typedef void (VersusWhackAMonty::*StateFunction)();

    enum { HOLE_COUNT = 20, HOLES_PER_ROW = 5 };

    class Hole {
    public:
        enum State {
            EMPTY,
            MONTY,                      // comes up, waits and goes down again
            FAST_MONTY,                 // these two only for show()
            MONTY_HIT,
            LUIGI,
            FAST_LUIGI,
            LUIGI_HIT
        };

        Vec2 position;                  // of who is in it, in pixels: all the way up
        Vec2 offset;                    // below that; x is always 0
        s32 timer;                      // MONTY, LUIGI: since it began to come up
        s32 state;                      // State
        Vec2 starPositions[3];
        Vec2 starSpeeds[3];
        s32 starTimer;
        Vec2 pointsPosition;            // "P1 +1", goes up; "-3" goes down
        s32 pointsTimer;
        s32 player;                     // who has hit it last
        s32 points;
        s32 hitTimer;                   // before the hit one goes down
        u8 fast;

        Hole();
        ~Hole();
        void hit();
        bool isLuigiTouched(s32 player) const;
        bool isMontyTouched(s32 player) const;
        bool isTouched(s32 player) const;
        void draw();
        void update();
        void show(s32 state);           // nothing if somebody is there already
        void showPoints(s32 player, s32 points);
        void init(const Vec2& position);

        static s32 luigiHits;           // of all players, for the sound: it becomes angrier

    private:
        void drawPart(const GXOamAttr* picture, s32 priority) const;
        void updateComing();
        void updateStars();
        void updatePoints();
    };
    CHECK_SIZEOF(Hole, 0x8C);

    // The clods that fly about where a Monty lands on a pile.
    class Dirt {
    public:
        enum { COUNT = 40, CLODS_PER_BURST = 8 };

        Vec2 positions[COUNT];
        Vec2 speeds[COUNT];
        s32 timers[COUNT];
        s32 kinds[COUNT];               // dirtPictures[]
        u8 active[COUNT];
        u16 angles[COUNT];

        void draw();
        void update();
        void burst(const Vec2& position);
        void reset();
    };
    CHECK_SIZEOF(Dirt, 0x578);

    // A player's Montys, one on top of the other. The first five all stay there, then only every second, then every third.
    class Pile {
    public:
        enum { MAX_MONTYS = 40, FULL = 30 };

        Vec2 positions[MAX_MONTYS];
        Vec2 targets[MAX_MONTYS];
        Vec2 speeds[MAX_MONTYS];
        s32 numbers[MAX_MONTYS];        // the count when it came
        u8 active[MAX_MONTYS];
        u8 landed[MAX_MONTYS];
        u8 vanishing[MAX_MONTYS];       // as soon as it lands
        fx32 x;
        s32 count;
        Dirt dirt;

        Pile();
        ~Pile();
        void setX(fx32 x);
        void add();
        void draw();
        void update();
        void reset();
    };
    CHECK_SIZEOF(Pile, 0xC38);

    class Piles {
    public:
        Pile piles[4];

        void setX(s32 player, fx32 x);
        void add(s32 player);
        void draw();
        void update();
        void reset();
    };

    VersusScoreboard scoreboard;        // below the piles; comes down to the lower screen at the end
    Hole holes[HOLE_COUNT];
    Piles piles;
    s32 countdown;                      // these four in frames
    s32 timeLeft;                       // -1: not shown
    s32 stopTimer;
    s32 fallTimer;
    StateFunction updateFunction;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusWhackAMonty();
    virtual void restart(s32 step);

    static Object* create();

    // The states.
    void updateEnd();
    void end();
    void updateScoreFall();
    void startScoreFall();
    void updateStopping();
    void stopPlaying();
    void updatePlaying();
    void startPlaying();
    void updateCountdown();
    void startCountdown();

    void drawTimeLeft();
    void drawCountdown();

    static const u32 archives[];

private:
    void updateHoles();
    void showRandom();
};
CHECK_SIZEOF(VersusWhackAMonty, 0x3DA4);

extern GameProfile versusWhackAMontyProfile;

}
