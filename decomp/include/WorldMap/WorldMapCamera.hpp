#pragma once

#include "Entity/Process.hpp"
#include "Graphics/View.hpp"

// Looks down on the world map: at the player, or from high up at the whole world.
class WorldMapCamera : public PerspView {
public:
    enum State { STATE_FOLLOW, STATE_ZOOM, STATE_COUNT };
    typedef void (WorldMapCamera::*StateFunction)();

    StateFunction update;
    u32 state;                      // State
    BOOL stateChanged;
    Vec3 view;                      // x: tilt (an angle, 28.4), y: how high above the focus it aims, z: distance
    Vec3 light;                     // the direction of all lights
    Vec3 focus;
    u32 zoomedOut;
    fx32 halfFov;                   // degrees
    fx32 leftLimit;                 // of focus.x
    fx32 rightLimit;
    u32 unk158;
    u32 unk15C;
    u32 unk160;
    u32 stateTimer;                 // frames

    WorldMapCamera() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~WorldMapCamera();

    void updateState();
    void setState(u32 state);

    static Object* construct();
    static const ObjectProfile profile;

private:
    struct ShakeDirection { s32 x, y; };

    void updateZoom();
    void beginZoom();
    void updateFollow();
    void beginFollow();

    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];
    static const ShakeDirection shakeDirections[8];
    static const fx32 sineTable[450];       // by degree, long enough for the cosine
};
CHECK_SIZEOF(WorldMapCamera, 0x168);
