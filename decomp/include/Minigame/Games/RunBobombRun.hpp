#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/SpriteAnimation.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// ov129: Run, Bob-omb, Run! for 2 to 4 players. Everybody drags a Bob-omb of their own away from the sparks that fly in
// from all sides, and from the fireballs that the face in the rock on the upper screen spits. A Bob-omb that is hit blows
// up and comes back twice. The score is the time it has been there, in frames. The game is over when only one is left.
//
// gameLevel: how fast the sparks are and how many. On the first one the face stays where it is and spits no fire.
class RunBobombRun : public VersusGame {
public:
    typedef void (RunBobombRun::*StateFunction)();

    enum { PLAYER_COUNT = 4, SPARK_COUNT = 64, FIREBALL_COUNT = 64, LIVES = 3 };

    // A player's Bob-omb.
    class Bomb {
    public:
        enum State {
            GONE,                           // for a moment, it still has lives
            WALKING,
            SWOLLEN,                        // about to blow up
            BLAST,
            OUT
        };

        s32 player;
        Vec2 position;                      // on the lower screen
        Vec2 lastPosition;                  // a frame ago
        Vec2 startPosition;                 // where it comes back
        Vec2 lastTouch;                     // in pixels, like the next two
        Vec2 touch;                         // where the feet of the Bob-omb are to be
        Vec2 touchOffset;                   // of the stylus from there
        bool held;
        bool pushed;                        // in this frame
        bool walked;
        s32 frameTimer;
        s32 frame;                          // of the walk or the blast
        s32 state;
        s32 lives;
        Vec2 pushVelocity;                  // from another one that bumped into it; the player can't move it until it is over
        s32 blinkTimer;                     // when it is back nothing can hurt it

        bool isHeld();
        void draw();
        void blowUp();
        void move(Vec2 way);
        void animate();
        void push(Vec2 before, Vec2 other); // before: where it was before pushApart(); other: the other one's position
        void updateBeforeStart();
        void readTouch();
        void updateAtEnd();
        void update();
        void setup(s32 player, Vec2 position);

        static bool pushApart(Bomb* a, Bomb* b);        // false: they don't touch
    };
    CHECK_SIZEOF(Bomb, 0x70);

    class Spark {
    public:
        Vec2 position;
        Vec2 velocity;
        bool active;

        bool hits(const Vec2& place);
        void draw();
        void update();
        void start(const Vec2& from, const Vec2& velocity);
        void clear();
    };
    CHECK_SIZEOF(Spark, 0x1C);

    class Fireball {
    public:
        Vec2 position;
        fx32 targetX;
        Vec2 velocity;
        fx32 scale;
        u16 spin;
        u16 angle;
        bool active;

        bool hits(const Vec2& place);
        void draw();
        void update();
        void start(const Vec2& from, fx32 targetX, const Vec2& velocity);
        void clear();
    };
    CHECK_SIZEOF(Fireball, 0x28);

    VersusScoreboard scoreboard;
    Bomb bombs[PLAYER_COUNT];
    Spark sparks[SPARK_COUNT];
    Fireball fireballs[FIREBALL_COUNT];
    s32 countdown;                          // frames
    u32 fireSound;
    s32 frames;                             // since the start
    s32 sparkRate;                          // SPARK_COST is one in each frame
    s32 sparkCredit;
    s32 endTimer;
    s32 faceTimer;                          // since the face has stopped
    s32 nextFireball;
    SpriteAnimation face;
    SpriteAnimation dust;
    s32 faceStep;                           // of rockFaceAnimations
    s32 dustStep;                           // of rockFaceDustAnimations, -1: no dust
    fx32 faceX;
    fx32 faceTarget;
    fx32 faceSpeed;
    u32 moveSound;
    u8 unk1524;
    bool showsName;                         // above the own Bob-omb, until the player has touched it
    s32 unk1528;
    StateFunction state;

    RunBobombRun() {}
    static Object* create();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~RunBobombRun();
    virtual void restart(s32 step);

    void updateDust();
    void updateFace();
    void moveFace();                        // and the fire
    void drawCountdown();

    void updateOver();
    void startOver();
    void updateLastOne();
    void startLastOne();
    void updatePlay();
    void startPlay();
    void updateCountdown();
    void startCountdown();

    void setDustStep(s32 step, u8 loops)
    {
        dustStep = step;
        dust.start(&rockFaceDustAnimations[dustStep], TOP_SCREEN, loops, true, true);
        dust.playing = true;
    }

    void setFaceStep(s32 step)
    {
        faceStep = step;
        face.start(&rockFaceAnimations[faceStep], TOP_SCREEN, 1, true, true);
        face.playing = true;
    }

    // The rock around the face moves with it.
    void moveRock()
    {
        setBG2Offset(128 - faceX / FX32(1), 0);
        setBG3Offset(128 - faceX / FX32(1), 0);
    }
};
CHECK_SIZEOF(RunBobombRun, 0x1534);

inline bool isSet(const RunBobombRun::StateFunction& state) { return *(const u32*)&state != 0; }

extern GameProfile runBobombRunProfile;

extern GXOamAttr* bobombLifePictures[4];    // of each player
extern GXOamAttr* bobombNameArrows[4];

}
