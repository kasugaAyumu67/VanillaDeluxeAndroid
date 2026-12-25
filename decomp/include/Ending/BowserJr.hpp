#pragma once

#include "Graphics/Animation.hpp"

namespace End {

// He drags his father to the right, complains and drags him on.
class BowserJr {
public:
    typedef void (BowserJr::*StateFunction)();
    typedef bool (BowserJr::*TransitStateFunction)();

    enum State { WAIT, DRAG, COMPLAIN, END, STATE_COUNT };

    BlendModelAnm model;
    Animation animation;            // not used
    Vec3 position;
    u32 unkF4;
    s32 stateID;                    // State

    BowserJr() {}
    ~BowserJr() {}

    bool setup();
    bool update();
    bool render();
    bool destroy();
    bool prepareResources();

    bool switchState(s32 newState);
    void callState();
    void waitState();
    void dragState();
    void complainState();
    void endState();
    bool waitTransitState();
    bool dragTransitState();
    bool complainTransitState();
    bool endTransitState();

    static const Vec3& getPosition();
    static void setPosition(const Vec3& position);
};
CHECK_SIZEOF(BowserJr, 0xFC);

}
