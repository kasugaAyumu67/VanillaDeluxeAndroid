#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

// Object 368, ov129: Bob-omb Trampoline, for two players. Both screens are one basin of molten metal, each half of it has a
// trampoline that its player drags around. The Bob-ombs that are thrown in have to be bounced over to the other half; one that
// falls into the metal costs a life. Console 1 sees everything turned upside down, so that its own half is on the lower screen.
// Places are those of console 0's lower screen, the upper half has y from -192 - screenGap on.
class BobombTrampoline : public VersusGame {
public:
    typedef void (BobombTrampoline::*StepFunction)();
    typedef void (BobombTrampoline::*IndexFunction)(s32 index);

    enum {
        MAX_BOMBS = 16,                 // the game never uses more than the first
        MAX_ACTIVE_BOMBS = 8,
        HALF_COUNT = 2,                 // 0 the lower one
        MAX_LIVES = 5,
        BUBBLE_COUNT = 4,
        BUBBLE_FRAME_COUNT = 5,
        GLOW_FRAME_COUNT = 6,
        BOMB_PICTURE_COUNT = 48
    };

    enum Step { SETUP, PLAY, END, STEP_COUNT };

    enum BombState {
        BOMB_APPEARING,                 // these two are never used
        BOMB_FLYING,
        BOMB_WAITING,
        BOMB_GONE,                      // blows up or sinks
        BOMB_BOUNCED,                   // by a trampoline
        BOMB_STATE_COUNT
    };

    enum Animation { STANDING, WALKING, FLASHING, EXPLODING, SINKING, ANIMATION_COUNT };

    enum TrampolineState { STILL, DRAGGED, TRAMPOLINE_STATE_COUNT };

    enum Swing { NO_SWING, SWING_DOWN, SWING_UP };

    struct Bomb {
        fx32 x;
        fx32 y;
        fx32 height;                    // above the basin, negative
        fx32 speed;
        fx32 fallSpeed;                 // of height
        fx32 gravity;
        u32 soundID;                    // of its burning fuse
        s32 unk1C;
        u16 angle;                      // where it flies
        u16 unk22;
        u16 animationTimer;
        s16 timer;
        u16 unk28;
        u16 spin;                       // an angle, but it isn't drawn turned
        u8 animation;                   // Animation
        u8 frame;                       // of the animation
        u8 black;                       // always true
        u8 state;                       // BombState
        u8 active;
        u8 visible;
        u8 unk32;
        u8 bounceStep;                  // in BOMB_BOUNCED
        u8 sunk;
        u8 swapped;                     // shown in pink, which never happens
        u8 unk36;
        u8 half;                        // where it comes down
        u8 thrownIn;                    // from the edge, until it has come down for the first time
        u8 unk39;
        u8 unk3A;
        u8 unk3B;                       // 5; at 0 it would blink
        u8 unk3C;
        u8 unk3D;
    };
    CHECK_SIZEOF(Bomb, 0x40);

    struct Trampoline {
        fx32 x;                         // the middle
        fx32 y;
        fx32 lastX;
        fx32 lastY;
        fx32 moveX;                     // where it was dragged last, backwards
        fx32 moveY;
        fx32 grabX;                     // from the middle to the stylus
        fx32 grabY;
        fx32 scale;                     // how far its pixels are apart
        u16 soundPause;                 // frames until it is heard again
        u16 unk26;
        u8 active;
        u8 visible;
        u8 state;                       // TrampolineState
        u8 swing;                       // Swing: after a Bob-omb has bounced
    };
    CHECK_SIZEOF(Trampoline, 0x2C);

    struct Shadow {
        fx32 x;
        fx32 y;
        fx32 scale;
        u8 active;
        u8 visible;
    };
    CHECK_SIZEOF(Shadow, 0x10);

    struct Bubble {                     // on the metal, one tile that is in the background several times
        u16 pause;
        u16 timer;
        u16 frame;
        u16 unk6;
    };

    Bomb bombs[MAX_BOMBS];
    Trampoline trampolines[HALF_COUNT];
    Shadow shadows[MAX_BOMBS];
    s32 lives[HALF_COUNT];
    Bubble bubbles[BUBBLE_COUNT];
    s32 order[MAX_ACTIVE_BOMBS];        // the number of each Bob-omb from the highest one on; < 0: not there
    s32 orderCount;
    s32 step;                           // Step
    s32 unk668;
    u16 spawnTimer;
    u16 endTimer;
    u16 glowTimer;
    u8 sides[4];                        // the consoles' halves
    u8 stopped;                         // never set
    u8 loser;                           // the half
    u8 draw;                            // both have lost
    u8 glowFrame;

    BobombTrampoline() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~BobombTrampoline();
    virtual void restart(s32 step);

    void drawBubble(s32 index, s32 frame);
    void updateBubbles();
    void resetBubbles();
    void updateGlow();                  // of the metal
    void loseLife(s32 half);
    void drawLives();
    void setupLives();
    void resetLives();

    void drawShadows();
    void updateShadows();
    void showShadow(s32 index);
    void resetShadows();

    void swingTrampoline(s32 index);
    void dragTrampoline(s32 index);
    void waitForTouch(s32 index);
    void drawTrampolines();
    void updateTrampolines();
    void setupTrampolines();
    void resetTrampolines();

    void sortBombs();
    void resetOrder();
    bool landBomb(s32 index);           // on a trampoline or, true: in the metal
    void drawBomb(s32 index);
    void animateBomb(s32 index);
    void slowBomb(s32 index);
    void moveBomb(s32 index);
    void updateBounce(s32 index);
    void startBounce(s32 index);
    void updateBounced(s32 index);
    void updateGone(s32 index);
    void updateWaiting(s32 index);
    void updateFlying(s32 index);
    void updateAppearing(s32 index);

    void checkLives();
    void drawBombs();
    void updateBombs();
    void spawnBomb();
    void resetBombs();

    void updateEnd();
    void updatePlay();
    void startPlay();
    void setupSides();
    void reset();

private:
    bool isTurned() const;              // the picture on this console
    void playSoundAt(s32 sfxID, fx32 x) const;
    void removeBomb(s32 index);
    void bounceOffWalls(Bomb& bomb, bool thrownIn);

    static const StepFunction stepFunctions[STEP_COUNT];
    static const IndexFunction bombFunctions[BOMB_STATE_COUNT];
    static const IndexFunction bounceFunctions[2];
    static const IndexFunction trampolineFunctions[TRAMPOLINE_STATE_COUNT];

    static const GXOamAttr* const bombPictures[BOMB_PICTURE_COUNT];
    static GXOamAttr* bombShadowPicture;
    static GXOamAttr* trampolinePictures[HALF_COUNT];
    static GXOamAttr* trampolineShadowPicture;
};
CHECK_SIZEOF(BobombTrampoline, 0x67C);

Object* createBobombTrampoline();
extern GameProfile bobombTrampolineProfile;

}
