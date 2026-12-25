#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/BoxPicture.hpp"
#include "Physics/Collider.hpp"

// What all lifts that are solid boxes come from.
class BoxLiftBase : public StageEntity {
public:
    BoxPicture picture;

    BoxLiftBase() {}
    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~BoxLiftBase() {}

    void setSize(u32 width, u32 height);    // tiles, without spikes

    static bool loadResources();
};
CHECK_SIZEOF(BoxLiftBase, 0x4BC);

// One that stands still.
class BoxLift : public BoxLiftBase {
public:
    typedef void (BoxLift::*RenderFunction)();

    enum Setting {                          // the others are LiftPath's
        SETTING_WIDTH = 7,                  // tiles, less one
        SETTING_HEIGHT = 0x3000             // 1, 2, 4 or 8 tiles
    };

    Collider collider;
    RenderFunction renderFunction;
    fx32 halfWidth;

    BoxLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~BoxLift() {}
    virtual bool updateMain();

    void renderBox();
    void renderNothing();

    // What touches it between it and something else can get crushed.
    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
};
CHECK_SIZEOF(BoxLift, 0x534);

// Goes up and down. Object 0xA5.
class VerticalBoxLift : public BoxLift {
public:
    typedef bool (VerticalBoxLift::*StateFunction)(void* arg);

    StateFunction updateFunction;
    fx32 ends[2];
    fx32 spawnY;
    u32 needsEvent;
    s16 speed;
    s8 updateStep;
    u8 backward;
    u8 startsBackward;

    virtual s32 onCreate();
    virtual ~VerticalBoxLift() {}
    virtual bool updateMain();

    bool moveState(void* arg);
    bool hiddenState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();
    static const s16 speeds[2];
    static const ActorProfile profile;
};
CHECK_SIZEOF(VerticalBoxLift, 0x554);

// Goes left and right. Objects 0xA6 and 0xA7.
class HorizontalBoxLift : public BoxLiftBase {
public:
    typedef bool (HorizontalBoxLift::*StateFunction)(void* arg);
    typedef void (HorizontalBoxLift::*RenderFunction)();

    enum Setting {                          // the others are LiftPath's
        SETTING_WIDTH = 0xF,                // tiles, less one
        SETTING_HEIGHT = 0x3000,            // 1, 2, 4 or 8 tiles
        SETTING_FLAT_GROUND = 0x100000
    };

    StateFunction updateFunction;
    RenderFunction renderFunction;
    Collider collider;
    FxRect viewBox;
    fx32 colliderRight;                     // without the offset
    fx32 offset;                            // from its position: that doesn't change
    fx32 ends[2];                           // of the offset
    fx32 halfWidth;
    u32 needsEvent;
    s16 speed;
    s16 step;
    s8 updateStep;
    u8 startDirection;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~HorizontalBoxLift() {}
    virtual bool updateMain();
    virtual bool skipRender();

    bool moveState(void* arg);
    bool hiddenState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    void renderBox();
    void renderNothing();
    fx32 getMiddle() const { return position.x + ((colliderRight + FX32(1)) >> 1) + offset; }

    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);

    static Object* construct();
    static Object* construct167();
    static const s16 speeds[2];
    static const ActorProfile profile;
    static const ActorProfile profile167;
};
CHECK_SIZEOF(HorizontalBoxLift, 0x568);

inline bool isSet(const VerticalBoxLift::StateFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const HorizontalBoxLift::StateFunction& function) { return *(const u32*)&function != 0; }
