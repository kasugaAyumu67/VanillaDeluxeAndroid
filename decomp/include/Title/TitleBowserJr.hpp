#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

class TitleDemo;

// Bowser Jr. takes Peach away: object 306. settings: the demo goes on into the game, with its music.
class TitleBowserJr : public Actor {
public:
    typedef void (TitleBowserJr::*StateFunction)();

    enum State {
        STATE_AWAY,
        STATE_SNEAKING,             // up to Peach
        STATE_CATCHING,
        STATE_CARRYING_LEFT,
        STATE_OFF_LEFT,
        STATE_CARRYING_RIGHT,
        STATE_OFF_RIGHT,
        STATE_ON_HILL,
        STATE_COUNT
    };

    enum AnimationID { ANIMATION_SNEAK, ANIMATION_CATCH, ANIMATION_CARRY };

    ModelAnm model;
    StateFunction stateFunction;
    s32 state;                      // State
    TitleDemo* demo;
    s32 hillAngle;
    u32 dustEmitter;
    s32 stepIndex;                  // of the footsteps in an animation

    TitleBowserJr() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitleBowserJr() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void setState(s32 newState);

    void updateAway();
    void updateSneaking();
    void updateCatching();
    void updateCarryingLeft();
    void updateOffLeft();
    void updateCarryingRight();
    void updateOffRight();
    void updateOnHill();

    static const StateFunction stateFunctions[STATE_COUNT];
    static const u16 catchStepFrames[5];
    static const u16 sneakStepFrames[7];
};
CHECK_SIZEOF(TitleBowserJr, 0x1E4);
