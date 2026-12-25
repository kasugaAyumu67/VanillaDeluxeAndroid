#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Model.hpp"

class TitleDemo;

// The green shell that slides through at the end of the demo: object 307.
class TitleShell : public Actor {
public:
    typedef void (TitleShell::*StateFunction)();

    enum State {
        STATE_AWAY,
        STATE_SLIDING,
        STATE_HITTING,              // out of the picture; what it hits makes the screen shake
        STATE_GONE,
        STATE_COUNT
    };

    Model model;
    StateFunction stateFunction;
    s32 state;                      // State
    TitleDemo* demo;
    s32 timer;
    u32 dustEmitter;

    TitleShell() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitleShell() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void setState(s32 newState);

    void updateAway();
    void updateSliding();
    void updateHitting();
    void updateGone();

    static const StateFunction stateFunctions[STATE_COUNT];
};
CHECK_SIZEOF(TitleShell, 0x1C8);
