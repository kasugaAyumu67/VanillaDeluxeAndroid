#pragma once

#include "Minigame/FlyGuy.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusJumper.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

// Object 360, ov129: Jumping Brothers, Bounce and Trounce for several players. Each one throws up a Mario or Luigi by
// touching him. A stomped Fly Guy is a point; stomping another player's jumper brings two points and costs the other
// one two, and falling down costs five. Who has the most points after a minute wins.
class JumpingBrothers : public VersusGameDouble3D {
public:
    typedef void (JumpingBrothers::*StateFunction)();

    enum {
        JUMPER_COUNT = 4,
        FIRST_FLY_GUYS = 3,
        MAX_FLY_GUYS = 6,
        STOMP_POINTS = 2,
        MISS_POINTS = 5,
        GAME_SECONDS = 60
    };

    // Points that a player gets or loses, with a sign. Only that player sees them.
    class Points : public PooledSprite {
    public:
        struct Arguments {
            Vec2 position;
            s16 player;
            s16 points;
        };

        s16 player;
        Vec2 target;
        s16 points;

        Points() {}
        ~Points() {}
        virtual void spawn(const void* arguments);      // calls setup()
        virtual void setup(Vec2 position, s16 player, s16 points) = 0;
    };
    CHECK_SIZEOF(Points, 0x34);

    class FlyGuyPoints : public Points {                // rise after a moment, when the Fly Guy has popped
    public:
        FlyGuyPoints() {}
        ~FlyGuyPoints() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player, s16 points);
    };

    class PlusPoints : public Points {                  // rise
    public:
        PlusPoints() {}
        ~PlusPoints() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player, s16 points);
    };

    class MinusPoints : public Points {                 // sink
    public:
        MinusPoints() {}
        ~MinusPoints() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player, s16 points);
    };

    // The points for falling down: they rise from there, like MissMark.
    class MissPoints : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 unk24;
        Vec2 velocity;
        fx32 swingFactor;               // the swing gets smaller
        fx32 swing;                     // how far they go to the side
        s16 angle;

        MissPoints() {}
        ~MissPoints() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(MissPoints, 0x48);

    class PointsPool : public SpritePool {
    public:
        void spawn(Vec2 position, s16 player, s16 points);
    };

    enum { FLY_GUY_POINTS_COUNT = 16, PLUS_POINTS_COUNT = 8, MINUS_POINTS_COUNT = 8, MISS_POINTS_COUNT = 8 };

    StateFunction updateFunction;
    VersusJumper jumpers[JUMPER_COUNT];
    FlyGuy flyGuys[MAX_FLY_GUYS];
    FlyGuyPoints flyGuyPoints[FLY_GUY_POINTS_COUNT];
    PlusPoints plusPoints[PLUS_POINTS_COUNT];
    MinusPoints minusPoints[MINUS_POINTS_COUNT];
    MissPoints missPoints[MISS_POINTS_COUNT];
    PointsPool flyGuyPointsPool;
    PointsPool plusPointsPool;
    PointsPool minusPointsPool;
    SpritePool missPointsPool;
    VersusScoreboard scoreboard;
    PlayerCursors cursors;
    Model unk2990;                      // not used
    fx32 backgroundY;                   // the sky moves down slowly, on both screens
    fx32 backgroundSpeed;
    u32 cloudsID;                       // emitter
    s16 timer;
    s16 secondsLeft;
    s16 frames;                         // of the current second

    JumpingBrothers() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~JumpingBrothers();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool commitFrame();

    void loadBackground();
    void setupLights();

    // The states: each start function sets the update function.
    void startIntro();                  // arrows above the jumpers; the Fly Guys come
    void updateIntro();
    void startPlay();
    void updatePlay();
    void startEnd();
    void updateEnd();
    void updateLeaving();               // the Fly Guys fly away
    void updateNothing();

    void setState(StateFunction function) { updateFunction = function; }

    static void onMiss(VersusJumper* jumper);
    static void onStomp(VersusJumper* jumper, VersusJumper* stomped);

    // The points appear at a place on the screen and count at once.
    static void addFlyGuyPoints(const Vec2& position, s16 player, s16 points);
    static void addStompPoints(const Vec2& position, s16 player);
    static void subtractStompPoints(const Vec2& position, s16 player);
    static void showMissPoints(const Vec2& position, s16 player);       // doesn't count them

    static Object* create();
    static const u32 archives[];
};
CHECK_SIZEOF(JumpingBrothers, 0x2A34);

extern GameProfile jumpingBrothersProfile;

}
