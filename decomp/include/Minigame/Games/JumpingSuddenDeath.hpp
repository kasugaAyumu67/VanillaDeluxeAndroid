#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusJumper.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Object 359, ov129: Jumping Sudden Death. Each player throws up a Mario or Luigi by touching him, as in Bounce and
// Trounce, and they can stomp each other. The ground is hot and rises, and it gets faster and faster. Who falls onto
// it loses one of three lives; the last one who has any wins.
class JumpingSuddenDeath : public VersusGameDouble3D {
public:
    typedef void (JumpingSuddenDeath::*StateFunction)();

    enum {
        JUMPER_COUNT = 4,
        LIFE_COUNT = 3,
        MISS_MARK_COUNT = 8,
        FIRST_SPEED = FX32(1.125),
        MAX_SPEED = FX32(3.5)
    };

    // "Missed" rises from where one fell down, like MissMark.
    class MissedText : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 unk24;
        Vec2 velocity;
        fx32 swingFactor;               // the swing gets smaller
        fx32 swing;                     // how far it goes to the side
        s16 angle;

        MissedText() {}
        ~MissedText() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(MissedText, 0x48);

    StateFunction updateFunction;
    VersusJumper jumpers[JUMPER_COUNT];
    MissedText missedTexts[MISS_MARK_COUNT];
    SpritePool missedTextPool;
    PlayerCursors cursors;
    fx32 backgroundY;                   // the background moves down, on both screens
    fx32 unk16FC;
    fx32 unk1700;
    fx32 speed;                         // VersusJumpers::setSpeed()
    s32 unk1708;
    fx32 groundTop;                     // how far the ground has come up, on the lower screen
    fx32 groundTarget;
    s16 timer;
    s16 unk1716;
    s16 speedTimer;                     // since the last time that it got faster
    s16 groundTimer;                    // until the ground rises
    s16 lives[Touch::CONSOLE_COUNT];
    s16 blinkTimers[Touch::CONSOLE_COUNT][LIFE_COUNT];      // of each lost life
    fx32 namesY;                        // when the game is over the names fall from the upper to the lower screen
    fx32 namesSpeed;
    fx32 groundFrame;                   // of its animation, 0 to 3

    JumpingSuddenDeath() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~JumpingSuddenDeath();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool commitFrame();

    void loadBackgrounds();
    void setupLight();
    void drawLives();
    void updateLives();
    void moveDown();                    // the background and the jumpers, faster and faster
    void animateGround();

    // The states: each start function sets the update function.
    void startIntro();                  // the ground sinks out of the picture
    void updateIntro();
    void startPlay();
    void updatePlay();
    void startEnd();
    void updateEnd();
    void updateLeaving();               // the winner jumps off
    void updateNothing();

    void setState(StateFunction function) { updateFunction = function; }

    static void onMiss(VersusJumper* jumper);
    static void loseLife(const Vec2& position, s16 player);
    static Object* create();

    static const u32 archives[];
    static GXOamAttr* arrowPicture;     // above a jumper who can be thrown
    static GXOamAttr* headPictures[2];  // Mario and Luigi, for the lives
    static GXOamAttr* missedPictures[LIFE_COUNT];           // "Missed 1" to "Missed 3"; not used
    static GXOamAttr* missedPicture;    // "Missed"
};
CHECK_SIZEOF(JumpingSuddenDeath, 0x1748);

extern GameProfile jumpingSuddenDeathProfile;

}
