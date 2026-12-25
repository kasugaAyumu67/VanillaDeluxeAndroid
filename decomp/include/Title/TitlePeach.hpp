#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

class TitleDemo;

// Peach, on a walk with Mario or in Bowser Jr.'s hands: object 309.
class TitlePeach : public Actor {
public:
    typedef void (TitlePeach::*StateFunction)();

    enum State {
        STATE_ENTERING,
        STATE_WALKING,
        STATE_NOTICING,             // the cloud
        STATE_WATCHING,
        STATE_SURPRISED,
        STATE_LEFT_BEHIND,
        STATE_CAUGHT,
        STATE_CARRIED,
        STATE_ON_HILL,
        STATE_COUNT
    };

    enum AnimationID {
        ANIMATION_WALK,
        ANIMATION_NOTICE,
        ANIMATION_WATCH,
        ANIMATION_ALONE,
        ANIMATION_SURPRISE,
        ANIMATION_CAUGHT,
        ANIMATION_CARRIED
    };

    ModelAnm model;
    StateFunction stateFunction;
    s32 state;                      // State
    TitleDemo* demo;
    s32 timer;

    TitlePeach() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitlePeach() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void setState(s32 newState);

    void updateEntering();
    void updateWalking();
    void updateNoticing();
    void updateWatching();
    void updateSurprised();
    void updateLeftBehind();
    void updateCaught();
    void updateCarried();
    void updateOnHill();

    static const StateFunction stateFunctions[STATE_COUNT];
};
CHECK_SIZEOF(TitlePeach, 0x1DC);
