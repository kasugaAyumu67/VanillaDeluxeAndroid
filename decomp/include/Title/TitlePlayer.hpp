#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Title/TitlePlayerModel.hpp"

class TitleDemo;

// The hero of the demo, object 308, and Luigi, who comes by later when Mario is the hero.
class TitlePlayer : public Actor {
public:
    typedef void (TitlePlayer::*StateFunction)();

    enum Setting {
        SETTING_LUIGI = 1,
        SETTING_COMES_BY = 2,
        SETTING_NEW_GAME = 4        // the demo goes on into the game
    };

    enum State {
        STATE_ENTERING,             // with Peach
        STATE_NOTICING,             // the cloud
        STATE_WATCHING,
        STATE_SURPRISED,
        STATE_RUNNING_AWAY,         // from the camera, up to the castle and down
        STATE_RUNNING_DOWN,
        STATE_AT_CASTLE,
        STATE_NOTICING_BOWSER_JR,
        STATE_SEEING_BOWSER_JR,
        STATE_RUNNING_BACK,
        STATE_RUNNING_UP,
        STATE_BRAKING,
        STATE_STARTLED,
        STATE_CHASING_LEFT,
        STATE_OFF_LEFT,
        STATE_CHASING_RIGHT,
        STATE_OFF_RIGHT,
        STATE_COMING_BACK,
        STATE_TURNING,
        STATE_TURNED,
        STATE_STARTLED_BY_SHELL,
        STATE_CHASING_LEFT_AGAIN,
        STATE_OFF_LEFT_AGAIN,
        STATE_CHASING_RIGHT_AGAIN,
        STATE_BRAKING_AGAIN,
        STATE_TURNING_AGAIN,
        STATE_LOOKING_UP,
        STATE_JUMPING,
        STATE_LANDING,
        STATE_STOPPING,
        STATE_LOOKING_AT_LOGO,
        STATE_LEAVING,
        STATE_GONE,
        STATE_ON_HILL,
        STATE_LUIGI_AWAY,           // from here on Luigi, who comes by
        STATE_LUIGI_ENTERING,
        STATE_LUIGI_WALKING,
        STATE_LUIGI_WAITING,
        STATE_LUIGI_STARTLED,
        STATE_LUIGI_RUNNING_LEFT,
        STATE_LUIGI_OFF_LEFT,
        STATE_LUIGI_RUNNING_RIGHT,
        STATE_LUIGI_OFF_RIGHT,
        STATE_LUIGI_ON_HILL,
        STATE_COUNT
    };

    TitlePlayerModel model;
    StateFunction stateFunction;
    s32 state;                      // State
    TitleDemo* demo;
    s32 timer;
    s32 pathAngle;                  // of the way to the castle, or on the hill
    fx32 watchX;                    // where the cloud was seen; not read
    u32 dustEmitter;

    TitlePlayer() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitlePlayer() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void setState(s32 newState);
    void playSteps(u32 lastFrame);

    void updateLuigiOnHill();
    void updateLuigiOffRight();
    void updateLuigiRunningRight();
    void updateLuigiOffLeft();
    void updateLuigiRunningLeft();
    void updateLuigiStartled();
    void updateLuigiWaiting();
    void updateLuigiWalking();
    void updateLuigiEntering();
    void updateLuigiAway();
    void updateOnHill();
    void updateGone();
    void updateLeaving();
    void updateLookingAtLogo();
    void updateStopping();
    void updateLanding();
    void updateJumping();
    void updateLookingUp();
    void updateTurningAgain();
    void updateBrakingAgain();
    void updateChasingRightAgain();
    void updateOffLeftAgain();
    void updateChasingLeftAgain();
    void updateStartledByShell();
    void updateTurned();
    void updateTurning();
    void updateComingBack();
    void updateOffRight();
    void updateChasingRight();
    void updateOffLeft();
    void updateChasingLeft();
    void updateStartled();
    void updateBraking();
    void updateRunningUp();
    void updateRunningBack();
    void updateSeeingBowserJr();
    void updateNoticingBowserJr();
    void updateAtCastle();
    void updateRunningDown();
    void updateRunningAway();
    void updateSurprised();
    void updateWatching();
    void updateNoticing();
    void updateEntering();

    static const StateFunction stateFunctions[STATE_COUNT];
    static const fx16 smallDustScale;
};
CHECK_SIZEOF(TitlePlayer, 0x518);
