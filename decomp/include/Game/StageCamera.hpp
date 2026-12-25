#pragma once

#include "Entity/Process.hpp"
#include "Graphics/View.hpp"

// What a stage's 3D picture is seen through: object 0x13C. It shows what StageLayout has scrolled to.
class StageCamera : public OrthoView {
public:
    typedef void (StageCamera::*StateFunction)();

    enum State {
        STATE_SCROLL,
        STATE_CLOSE_UP,             // goes to the player, at the end of a stage
        STATE_COUNT
    };

    struct CloseUp {                // what it shows, by PlayerHeight
        fx32 halfWidth;
        fx32 y;                     // from the player's feet
        s16 roll;
        s16 unkA;                   // not used
    };

    StateFunction update;
    Vec3 focus;                     // the next ones are for the close-up
    u32 state;                      // State
    u32 stateChanged;
    fx32 halfWidth;
    fx32 targetHalfWidth;
    s32 roll;                       // an angle
    u32 unk134;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~StageCamera();

    void switchState(u32 newState);

    // The light that a view has.
    static void setViewLighting(u8 viewID);
    static void setPlayerLighting(s32 playerID);        // by the player's view; nothing for the other console's player

    static Object* construct();
    static const ObjectProfile profile;

private:
    void setProjection(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 scale);
    Vec3 wrapFocus(fx32 x, fx32 y, fx32 z);             // for stages that go around
    void updateState();

    void beginScroll();
    void updateScroll();
    void beginCloseUp();
    void updateCloseUp();

    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];
    static const CloseUp closeUps[4];
    static u32 unk02129320;         // set to 0 and never read
    static u32 unk02129324;
};
CHECK_SIZEOF(StageCamera, 0x138);
