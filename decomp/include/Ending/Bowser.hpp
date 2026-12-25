#pragma once

#include "Graphics/Animation.hpp"
#include "Graphics/Fader.hpp"

namespace End {

// He is where Bowser Jr. is. When both are almost out of the picture it closes around them.
class Bowser {
public:
    typedef void (Bowser::*StateFunction)();
    typedef bool (Bowser::*TransitStateFunction)();

    enum State { WAIT, DRAGGED, COMPLAIN, END, STATE_COUNT };

    BlendModelAnm model;
    Vec3 position;
    bool startedFading;
    u8 endTimer;
    bool cutsceneEnd;
    s32 stateID;                    // State
    Fader fader;

    Bowser() {}
    ~Bowser() {}

    bool setup();
    bool update();
    bool render();
    bool destroy();
    bool prepareResources();

    bool switchState(s32 newState);
    void callState();
    void waitState();
    void draggedState();
    void complainState();           // Bowser Jr. does
    void endState();
    bool waitTransitState();
    bool draggedTransitState();
    bool complainTransitState();
    bool endTransitState();
};
CHECK_SIZEOF(Bowser, 0x6A4);

}
