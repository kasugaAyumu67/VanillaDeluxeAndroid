#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/Microphone.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusRanking.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define RACING_BALLOON_COUNT 2                  // of a Yoshi; the pictures' positions and most fields are there for three
#define RACING_FLY_GUY_COUNT 24                 // at most
#define RACING_GROUND_Y FX32(992)

// ov129, object 381: Balloon Racing. Yoshis hang on two balloons each, and the players blow at the microphone to let them
// rise to the goal within 20 seconds, past Fly Guys who burst the balloons. The course is as wide as a screen and 992 pixels
// high, y goes down; both screens show a part of it, with the 32 pixels between them. Each console sends how strong its
// player blows and computes all Yoshis itself.
class VersusBalloonRacing : public VersusGame {
public:
    typedef void (VersusBalloonRacing::*StateFunction)();
    typedef void (VersusBalloonRacing::*PlayerFunction)(s32 player);
    typedef void (VersusBalloonRacing::*FlyGuyFunction)(s32 index);
    typedef void (VersusBalloonRacing::*BalloonFunction)(s32 player, s32 balloon);

    enum State { START, COUNTDOWN, RACE, END };

    enum { NO_PLACE = 0xFF };

    struct Yoshi {
        enum State {
            STANDING,                   // until the race begins
            RISING,
            IN_GOAL,
            HIT,                        // by a Fly Guy, with a balloon left
            FALLING,
            CRASHED                     // out of the race
        };

        enum Animation {
            ANIMATION_STAND,
            ANIMATION_HANG,
            ANIMATION_HIT,
            ANIMATION_FALL,
            ANIMATION_GOAL,
            ANIMATION_GOAL_FIRST,       // for the first one there
            ANIMATION_SIT,
            ANIMATION_CRASH,
            ANIMATION_COUNT
        };

        fx32 x;
        fx32 y;
        fx32 velocity;                  // down
        fx32 hitY;                      // where a Fly Guy has hit it
        fx32 balloonX[3];
        fx32 balloonY[3];
        fx32 offsetX[3];                // from the Yoshi to the balloon
        fx32 offsetY[3];
        fx32 targetX[3];                // where the offset goes
        fx32 targetY[3];
        fx32 swaySpeed[3];
        fx32 liftSpeed[3];              // up and down after a blow
        fx32 swayX[3];                  // how far it swings, less and less
        fx32 swayY[3];
        u32 propellerSound;
        u16 animationTimer;
        u16 invincibleTimer;            // after a hit; it blinks
        u16 crashTimer;
        u16 burstTimers[3];
        u16 waits[3];
        u16 goalTime;                   // the frames that were left; not used
        bool balloons[3];
        bool showsBalloon[3];
        u8 burstFrames[3];              // 1 to 3: it bursts
        u8 bounceSteps[3];              // of BLOWN
        bool swingsLeft[3];
        bool swingsHigh[3];
        u8 balloonStates[3];            // BalloonState
        u8 blows[3];                    // how strong the blow was
        u8 state;                       // State
        bool active;
        bool visible;
        u8 animation;                   // Animation
        u8 animationFrame;
        u8 lift;                        // follows the strength of the blow; s8 for the sign
        u8 blowStep;                    // BlowStep
    };
    CHECK_SIZEOF(Yoshi, 0xC0);

    enum BalloonState { NEW, HANGING, BLOWN };

    enum BlowStep {
        NOT_BLOWN,
        BLOW_BEGINS,                    // for one frame
        BLOWING                         // until the balloons hang again and the Yoshi has no lift anymore
    };

    struct Layer {                      // of the background
        fx32 x;                         // 0
        fx32 y;                         // the top of the upper screen
        fx32 drawnY;                    // up to where the rows have been loaded
    };

    struct Countdown {                  // 3, 2, 1
        u16 seconds;
        u16 frames;
        bool active;
        bool visible;
        u16 unk6;
    };

    struct Arrow {                      // above this console's Yoshi, until the player blows
        u16 x;
        u16 y;
        u16 timer;
        u16 unk6;
        bool active;
        bool visible;
        u8 blinks;
    };
    CHECK_SIZEOF(Arrow, 0xC);

    struct FlyGuy {
        enum State {
            WAITING,                    // at a side of the screen, before it turns
            FLYING,                     // from one side to the other
            LOOKING_AROUND,             // none does
            CIRCLING
        };

        fx32 x;
        fx32 y;
        fx32 velocity;
        s32 unkC;
        fx32 centerX;                   // of the circle
        fx32 centerY;
        u16 animationTimer;
        u16 timer;
        u16 unk1C;
        u16 turnTimer;
        u16 angle;
        u16 unk22;
        bool active;
        bool visible;
        u8 animationFrame;
        bool facesRight;
        u8 unk28;
        u8 color;                       // red, green, yellow, blue
        u8 state;                       // State
    };
    CHECK_SIZEOF(FlyGuy, 0x2C);

    struct Finish {                     // the player of this console is there or out: the others hear of it a bit later
        u16 x;                          // these three are for a text with the place that doesn't exist
        u16 y;
        u16 timer;
        u16 unk6;
        bool active;
        bool visible;
        u8 place;
    };
    CHECK_SIZEOF(Finish, 0xC);

    struct Timer {
        fx32 x;                         // on the upper screen, from the lower one's top
        fx32 y;
        s32 unk8;                       // FX32(2)
        u16 seconds;                    // that are left; below 0 at the end
        u16 frames;                     // of this second, from 0
        bool active;
        bool visible;
    };
    CHECK_SIZEOF(Timer, 0x14);

    struct Wing {                       // three wave at the goal
        fx32 x;
        fx32 y;
        s32 unk8;
        s32 unkC;
        s16 angle;
        u16 unk12;
        bool active;
        bool visible;
        bool turnsBack;
    };
    CHECK_SIZEOF(Wing, 0x18);

    struct BlowPrompt {                 // "Blow!" for a player who doesn't
        u16 timer;
        u16 blinkTimer;
        bool active;
        bool showing;
        bool on;                        // it blinks
        bool visible;                   // the same
        bool ending;                    // the player blows: it goes with the next blink
    };
    CHECK_SIZEOF(BlowPrompt, 0xA);

    Yoshi yoshis[4];
    Layer layers[3];                    // on BG0, BG2 and BG3
    Countdown countdown;
    Arrow arrows[4];
    FlyGuy flyGuys[RACING_FLY_GUY_COUNT];
    Finish finish;
    Timer timer;
    Wing wings[3];
    BlowPrompt blowPrompt;
    Net::PacketByte blowByte;           // BlowDetector::detect()
    Net::PacketByte goalByte;           // 1: in the goal
    Net::PacketByte finishByte;         // 1: finish is over
    VersusRanking ranking;
    Microphone::Setup microphone;
    s32 state;                          // State
    u16 stateTimer;
    s16 times[4];                       // in frames, VersusRanking::NO_TIME
    u8 places[4];                       // from 0, or NO_PLACE
    void* recording;
    void* samples;
    u8 finishedCount;                   // the next one's place
    bool draw;
    u8 unk996;
    u8 circlingCount;                   // the last row of Fly Guys had one: the next one doesn't

    VersusBalloonRacing();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusBalloonRacing();
    virtual void restart(s32 step);

    void updateBlowPrompt();
    void startBlowPrompt();
    void stopBlowPrompt();
    void drawWings();
    void updateWings();
    void startWings();
    void clearWings();
    void drawTimer();
    void updateTimer();
    void startTimer();
    void clearTimer();
    void updateFinish();
    void startFinish(s32 place);
    void clearFinish();

    void animateFlyGuy(s32 index);
    void updateCircling(s32 index);     // these four: FlyGuy::State
    void updateLookingAround(s32 index);
    void updateFlying(s32 index);
    void updateWaiting(s32 index);
    void drawFlyGuys();
    void updateFlyGuys();
    void startFlyGuys();
    void clearFlyGuys();

    void drawArrows();
    void updateArrows();
    void startArrows();
    void clearArrows();
    void drawCountdown();
    void updateCountdown();
    void startCountdown();
    void clearCountdown();

    void updateBlown(s32 player, s32 balloon);          // these three: BalloonState
    void updateHanging(s32 player, s32 balloon);
    void updateNew(s32 player, s32 balloon);
    void burstBalloons(s32 player);     // all: the time is up
    void updateBurst(s32 player, s32 balloon);
    void updateBalloons(s32 player);
    void startBalloons();
    s32 getBalloonY(s32 player, s32 balloon);   // from the Yoshi, in pixels, when it hangs still
    s32 getBalloonX(s32 player, s32 balloon);
    void loseBalloon(s32 player);

    void updatePropellerSound(s32 player);      // of the nearest Fly Guy
    void checkFlyGuys(s32 player);
    void animateYoshi(s32 player);
    void moveYoshi(s32 player);
    void updateCrashed(s32 player);     // these six: Yoshi::State
    void updateFalling(s32 player);
    void updateHit(s32 player);
    void updateInGoal(s32 player);
    void updateRising(s32 player);
    void updateStanding(s32 player);
    void drawYoshis();
    void updateYoshis();
    void startYoshis();
    void clearYoshis();

    void scroll();                      // with this console's Yoshi
    void loadRows(s32 layer);           // of the map that come into view
    void resetScrolling();

    bool findPlaces();                  // of those who are there; true: the race is over
    void updateEnd();                   // these four: State
    void updateRace();
    void updateCountdownState();
    void updateStart();
    void reset();

    static Object* create();

    static const u32 archives[];
    static const StateFunction stateFunctions[];
    static const PlayerFunction yoshiFunctions[];
    static const FlyGuyFunction flyGuyFunctions[];
    static const BalloonFunction balloonFunctions[];

private:
    bool isBlowing();                   // the player of this console
    s32 countBalloons(s32 player);
    s32 getBalloonNumber(s32 player, s32 balloon, s32 count);   // among those that are left
    void placeBalloon(Yoshi& yoshi, s32 balloon);
    void setScroll();
    void setAnimation(Yoshi& yoshi, s32 animation);
};
CHECK_SIZEOF(VersusBalloonRacing, 0x998);

extern GameProfile versusBalloonRacingProfile;

}
