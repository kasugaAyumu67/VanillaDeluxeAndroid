#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Model.hpp"

class TitleDemo;

// The logo while it fades in, object 311: sprites take its place once it is solid.
class TitleLogoModel : public Actor {
public:
    typedef void (TitleLogoModel::*StateFunction)();

    enum State {
        STATE_HIDDEN,
        STATE_FADING_IN,
        STATE_DONE,
        STATE_COUNT
    };

    Model model;
    StateFunction stateFunction;
    s32 state;                      // State
    TitleDemo* demo;
    s32 alpha;                      // 0 to 31, 8 binary places

    TitleLogoModel() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitleLogoModel() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void setState(s32 newState);

    void updateDone();
    void updateFadingIn();
    void updateHidden();

    static const StateFunction stateFunctions[STATE_COUNT];
};
CHECK_SIZEOF(TitleLogoModel, 0x1C4);
