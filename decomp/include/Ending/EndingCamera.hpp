#pragma once

#include "Entity/Process.hpp"
#include "Graphics/View.hpp"

// Object 0x144: what the ending's upper screen is seen through. It stands still, and 1 is a pixel.
class EndingCamera : public PerspView {
public:
    typedef void (EndingCamera::*StateFunction)();

    enum State { SLIDESHOW, STATE_COUNT };

    StateFunction updateFunction;
    Vec3 unk110;
    u32 stateID;                    // State
    u32 stateChanged;
    u32 unk128[4];

    EndingCamera() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~EndingCamera();

    void setState(u32 newState);
    void callState();
    void slideshowState();
    void enterSlideshowState();

    void setOrtho(fx32 top, fx32 bottom, fx32 left, fx32 right);
    Vec3 setVector(fx32 x, fx32 y, fx32 z);

    static Object* construct();
    static const ObjectProfile profile;

private:
    static StateFunction stateFunctions[STATE_COUNT];
    static StateFunction enterFunctions[STATE_COUNT];
};
CHECK_SIZEOF(EndingCamera, 0x138);
