#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/SpriteAnimation.hpp"

namespace Minigame {

// ov128: Danger, Bob-omb! Danger! The player drags a Bob-omb away from the sparks that fly in from all sides, more and
// faster all the time, and from the fireballs that the face in the rock on the upper screen spits. It is over when
// something hits the Bob-omb. The score is the time until then, in frames.
//
// RunBobombRun is the same for several players.
class DangerBobomb : public OnePlayerGame {
public:
    typedef void (DangerBobomb::*StateFunction)();

    enum { SPARK_COUNT = 64, FIREBALL_COUNT = 64 };

    class Bomb {
    public:
        enum State {
            GONE,
            WALKING,
            SWOLLEN,                        // about to blow up
            BLAST
        };

        s32 player;                         // always 0: the red one
        Vec2 position;                      // on the lower screen
        Vec2 lastPosition;                  // a frame ago
        Vec2 startPosition;                 // where it comes back
        Vec2 lastTouch;                     // in pixels, like the next two
        Vec2 touch;                         // where the feet of the Bob-omb are to be
        Vec2 touchOffset;                   // of the stylus from there
        bool held;
        bool pushed;                        // nobody reads it, there is no other one to bump into
        bool walked;
        s32 frameTimer;
        s32 frame;                          // of the walk or the blast
        s32 state;
        Vec2 pushVelocity;                  // stays 0
        s32 blinkTimer;                     // when it is back nothing can hurt it

        void draw();
        void blowUp();
        void animate();
        void updateBeforeStart();
        void readTouch();
        void update();
        void setup(s32 player, const Vec2& position);
    };
    CHECK_SIZEOF(Bomb, 0x6C);

    class Spark {
    public:
        Vec2 position;
        Vec2 velocity;
        bool active;

        Spark();
        ~Spark();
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

        Fireball();
        ~Fireball();
        bool hits(const Vec2& place);
        void draw();
        void update();
        void start(const Vec2& from, fx32 targetX, const Vec2& velocity);
        void clear();
    };
    CHECK_SIZEOF(Fireball, 0x28);

    Bomb bomb;
    Spark sparks[SPARK_COUNT];
    Fireball fireballs[FIREBALL_COUNT];
    s32 countdown;                          // frames
    u32 fireSound;
    s32 frames;                             // since the start: the score
    s32 sparkRate;                          // SPARK_COST is one in each frame
    s32 sparkCredit;
    s32 endTimer;
    s32 faceTimer;                          // since the face has stopped
    s32 nextFireball;
    s32 faceStep;                           // of rockFaceAnimations
    s32 dustStep;                           // of rockFaceDustAnimations, -1: no dust
    fx32 faceX;
    fx32 faceTarget;
    fx32 faceSpeed;
    u32 moveSound;
    SpriteAnimation face;
    SpriteAnimation dust;
    StateFunction state;

    DangerBobomb() {}
    static Object* create();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~DangerBobomb();
    virtual void restart(s32 step);

    void updateDust();
    void updateFace();
    void moveFace();                        // and the fire
    void drawCountdown();

    void updateOver();
    void startOver();
    void updateHit();
    void startHit();
    void updatePlay();
    void startPlay();
    void updateCountdown();
    void startCountdown();

private:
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

    void chooseFaceTarget();
    void addSpark();
};
CHECK_SIZEOF(DangerBobomb, 0x373C);

inline bool isSet(const DangerBobomb::StateFunction& state) { return *(const u32*)&state != 0; }

extern GameProfile dangerBobombProfile;

}
