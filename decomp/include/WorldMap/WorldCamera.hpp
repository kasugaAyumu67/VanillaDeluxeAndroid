#pragma once

#include "Entity/Process.hpp"
#include "Graphics/View.hpp"

// What the scene for choosing a world is seen through: object 0x13E. While L or R is held the keys move it.
class WorldCamera : public PerspView {
public:
    typedef void (WorldCamera::*StateFunction)();

    enum { STATE_COUNT = 1 };       // it does nothing

    StateFunction update;
    u32 state;
    u32 stateChanged;
    fx32 distance;                  // from the ring's center
    s16 pitch;

    WorldCamera() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~WorldCamera();

    void updateState();
    void setState(u32 newState);

    static Object* construct();
    static const ObjectProfile profile;

private:
    void state0();
    void enterState0();

    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];
};
CHECK_SIZEOF(WorldCamera, 0x120);
