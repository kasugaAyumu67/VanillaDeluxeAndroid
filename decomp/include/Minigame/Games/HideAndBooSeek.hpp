#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// ov128, object 354: Hide and Boo Seek. A large Boo turns the light off, and the small ones hide in the dark on the
// lower screen. The player rubs the dark away with the stylus and has to uncover all of them within a few seconds.
// Meanwhile Luigi walks through the upper screen with a flashlight.
class HideAndBooSeek : public OnePlayerGame {
public:
    typedef void (HideAndBooSeek::*StateFunction)();
    typedef void (HideAndBooSeek::*IndexFunction)(s32 index);

    enum { MAX_BOOS = 16, NO_BOO = 0xFF, LUIGI_WALKING_PICTURES = 11, LUIGI_RESULT_PICTURES = 7 };

    enum Phase {
        START,
        LIGHT_OFF,                      // the large Boo pulls the rope
        SEARCH,
        COUNT,                          // the numbers of the found ones come up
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

    enum LuigiState {
        LUIGI_COME_UP,
        LUIGI_STAND,
        LUIGI_WALK_LEFT,
        LUIGI_WALK_RIGHT,
        LUIGI_TURN,                     // out of sight
        LUIGI_LEAVE,                    // the game is over
        LUIGI_CHANGE_CLOTHES,           // loads the pictures for LUIGI_RESULT
        LUIGI_GONE,
        LUIGI_RESULT                    // from the front when all are found, or from behind
    };

    enum NumberState { NUMBER_WAIT, NUMBER_RISE, NUMBER_STILL };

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
    };

    struct Mark {                       // "!"
        fx32 x;
        fx32 y;
        u8 timer;
        u8 active;
        u8 visible;
    };

    struct Smoke {
        fx32 x;
        fx32 y;
        u16 timer;
        s16 unkA;
        u8 frame;
        u8 active;
        u8 visible;
    };

    struct Number {
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 timer;
        u8 active;
        u8 visible;
        u8 number;                      // from 0
        u8 state;                       // NumberState
    };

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

    struct Rope {
        fx32 x;
        fx32 y;
        u8 active;
        u8 visible;
    };

    struct Luigi {
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 frameTimer;
        u16 timer;
        u8 active;
        u8 state;                       // LuigiState
        u8 visible;
        u8 frame;
        u8 facesRight;
        u8 leaving;
    };

    Boo boos[MAX_BOOS];
    Mark marks[MAX_BOOS];
    Smoke smokes[MAX_BOOS];
    Number numbers[MAX_BOOS];
    LargeBoo largeBoos[1];
    Rope rope;
    Luigi luigis[1];
    s32 phase;                          // Phase
    s32 touchX;                         // in pixels
    s32 touchY;
    s32 lastTouchX;                     // where the last line has ended
    s32 lastTouchY;
    s32 unk2ABC;
    s32 unk2AC0;
    s32 unk2AC4;
    u32 rubSound;                       // Sound::runSound()
    s16 waitTimer;
    s16 countTimer;                     // after the last number
    s16 unk2AD0;
    s16 unk2AD2;
    u16 seconds;                        // left
    u16 introTimer;                     // until "Level" goes away
    u16 flickerTimer;
    u8 secondFrames;                    // 0 to 59
    u8 timeVisible;
    u8 timeRuns;
    u8 touching;
    u8 unk2ADE;
    u8 won;
    u8 searching;                       // all Boos are in the dark
    u8 foundCount;
    u8 loudBoo;                         // the last one that wasn't found
    u8 level;                           // in the tables; SCORE_LEVELS and more come in a random order
    u8 flickerStep;                     // of the light when it comes on again
    u8 booCount;
    u8 firstFound;                      // NO_BOO: none
    u8 timeUp;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~HideAndBooSeek();
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);        // a round one, only on the lower screen
    virtual void restart(s32 step);
    virtual void onHighScore();

    // Luigi. index: always 0, also for the large Boo.
    void showResultLuigi();
    void sendLuigiAway();
    void drawLuigi();
    void updateLuigiResult(s32 index);
    void updateLuigiGone(s32 index);
    void updateLuigiChangeClothes(s32 index);
    void updateLuigiLeave(s32 index);
    void updateLuigiTurn(s32 index);
    void updateLuigiWalkRight(s32 index);
    void updateLuigiWalkLeft(s32 index);
    void updateLuigiStand(s32 index);
    void updateLuigiComeUp(s32 index);
    void updateLuigi();
    void startLuigi();
    void hideLuigi();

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

    void drawNumbers();
    void clearNumbers();
    BOOL areNumbersMoving();
    void updateNumbers();
    void addNumber(s32 boo);
    void addNumbers();                  // of all that are found

    void drawSmoke();
    void updateSmoke();
    void addSmoke(s32 boo);

    void drawTheTime();
    void updateTime();
    void startTime();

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
    static const IndexFunction luigiFunctions[];

    static GXOamAttr* luigiWalkingPictures[LUIGI_WALKING_PICTURES];     // left, right; 8 to 10: from the front
    static GXOamAttr* luigiResultPictures[LUIGI_RESULT_PICTURES];       // 0 to 3 from the front, then from behind

private:
    void turnTowardsAngle(Boo& boo);
    void setLight(bool on);
};
CHECK_SIZEOF(HideAndBooSeek, 0x2AE8);

extern GameProfile hideAndBooSeekProfile;

}
