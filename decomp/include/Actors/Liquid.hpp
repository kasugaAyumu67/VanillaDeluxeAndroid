#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/LiquidSurface.hpp"
#include "Graphics/Texture.hpp"

// The water, lava, poison and jungle plants that fill an area from below: objects 0x116 to 0x119. There is one in an
// area. Everything else asks Stage::liquidPosition where the surface is.
class Liquid : public StageEntity {
public:
    // Settings: 0 to 7 the speed in 1/16 pixels a frame, 7 for the other way; 8 to 15 how many tiles it rises.
    enum {
        SETTING_SPEED = 0xFF,
        SETTING_HEIGHT = 0xFF00,
        SETTING_ALPHA_SHIFT = 16,           // the water's
        SETTING_BOTTOM_WAIT_SHIFT = 24,     // seconds; with one of the two it is a tide
        SETTING_TOP_WAIT_SHIFT = 28,        // the lava waits that long before it rises, in 10 frames
        SETTING_TIDE = 0xFF000000
    };

    enum State {
        NO_STATE = -1,
        STATE_EVENTS,                       // an event makes it rise by the height, the next one again
        STATE_RISES,                        // all the time
        STATE_TIDE                          // up and down
    };
    struct StateFunctions {
        void (Liquid::*begin)();
        void (Liquid::*update)();
        void (Liquid::*end)();
    };
    typedef void (Liquid::*RenderFunction)();

    enum TideStep { TIDE_STARTS, TIDE_MOVES, TIDE_STOPS, TIDE_WAITS };
    enum { SIGN_COUNT = 6 };

    u32 unk3F4;
    Texture texture;
    RenderFunction renderFunction;
    const StateFunctions* stateFunctions;
    Vec3 surface;
    u32 textureParams;                      // of the picture without waves
    u32 paletteParams;
    u32 bubbleEmitterID;                    // the poison's
    u32 steamEmitterID;
    fx32 speed;
    fx32 offset;                            // from position to the surface
    u32 alpha;
    fx32 lastScrollX;
    fx32 depth;                             // how far below the surface things begin to be in it
    fx32 left;                              // of the picture
    fx32 textureX;
    s16 tideStep;                           // TideStep
    s32 tideTime;
    fx32 waveHeight;
    fx32 tideSpeed;
    fx32 height;                            // how far it rises
    fx32 lastCameraX;
    EventMask startEvents;                  // of the object
    EventMask event;                        // the one that is looked at
    EventMask doneEvents;                   // those that have moved it
    s8 state;                               // State
    bool setsPosition;                      // Stage::liquidPosition; the jungle's plants don't
    s8 direction;                           // 1 up, -1 down; of a tide 1 at the top
    u16 unk47C;
    u16 waitTimer;
    u16 topWait;
    u16 bottomWait;

    Liquid();
    virtual s32 onCreate();
    virtual bool preUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Liquid() {}
    virtual bool updateMain();

    static void addRipple(fx32 x, u32 strengthID);      // where something falls in; strengthID: 0 to 3

    void followCamera();
    void updateState();
    bool setState(s32 state);               // State
    void updateTide();
    void beginTide();
    void updateEvents();
    void updateRising();

    s32 createJungle();
    s32 createPoison();
    s32 createLava();
    s32 createWater();
    void init();

    void drawSurface();
    void drawPlants();
    void callRenderFunction();
    bool setRenderFunction(RenderFunction function);

    static bool loadPoison();
    static bool loadJungle();
    static bool loadLava();
    static bool loadWater();
    static Object* constructPoison();
    static Object* constructJungle();
    static Object* constructLava();
    static Object* constructWater();

    static const s8 tideSigns[SIGN_COUNT][2];           // how the speed changes and where it goes, 32 frames each
    static StateFunctions states[3];
    static LiquidSurface waves;
    static const ActorProfile jungleProfile;
    static const ActorProfile poisonProfile;
    static const ActorProfile waterProfile;
    static const ActorProfile lavaProfile;

private:
    void setLiquidPosition(fx32 y);
};
#ifndef NSMB_PC
CHECK_SIZEOF(Liquid, 0x484);
#endif
