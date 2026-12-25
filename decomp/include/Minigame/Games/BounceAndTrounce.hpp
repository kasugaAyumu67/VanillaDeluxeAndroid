#pragma once

#include "Minigame/FlyGuy.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/JumpingMario.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/StompNumber.hpp"

namespace Minigame {

// Object 346, ov128: Bounce and Trounce. Mario falls down and the player's touches throw him up again; each Fly Guy
// that he stomps is a point. There are more and more of them, and he gets faster. The game is over when all three
// Marios are gone.
class BounceAndTrounce : public OnePlayerGameDouble3D {
public:
    typedef void (BounceAndTrounce::*StateFunction)();

    enum { MARIO_COUNT = 3, FIRST_FLY_GUYS = 3, MAX_FLY_GUYS = 6 };

    StateFunction updateFunction;
    JumpingMario marios[MARIO_COUNT];
    FlyGuy flyGuys[MAX_FLY_GUYS];
    StompNumber numbers[MAX_STOMP_NUMBERS];
    fx32 backgroundY;                   // the sky moves down slowly, on both screens
    fx32 backgroundSpeed;
    u32 cloudsID;                       // emitter
    s32 unk3CE8;
    s16 timer;

    BounceAndTrounce() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~BounceAndTrounce();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool commitFrame();

    void setupLights();
    void loadBackground();

    // The states: each start function sets the update function.
    void startIntro();                  // arrows above the Marios; the Fly Guys come
    void updateIntro();
    void startPlay();
    void updatePlay();
    void startEnd();
    void updateEnd();
    void updateLeaving();               // the Fly Guys fly away
    void updateNothing();

    void setState(StateFunction function) { updateFunction = function; }

    static Object* create();

    static GXOamAttr* leftPicture;      // Mario's head, for each one that is left
};
CHECK_SIZEOF(BounceAndTrounce, 0x3CF0);

extern GameProfile bounceAndTrounceProfile;

}
