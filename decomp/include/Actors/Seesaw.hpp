#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A plank that turns around its middle and goes down where players stand: object 0xAB.
class Seesaw : public StageEntity {
public:
    typedef bool (Seesaw::*StateFunction)(void* arg);
    typedef void (Seesaw::*RenderFunction)();

    enum Setting { SETTING_EVENT = 0x10000000 };    // it is only there while its event is on

    Model model;
    RotatingPlatform platform;
    StateFunction updateFunction;
    RenderFunction renderFunction;
    u32 needsEvent;
    s8 updateStep;                          // -1: the state ends
    s8 acceleration;                        // of its angle
    s8 speed;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Seesaw() {}
    virtual bool updateMain();

    void renderModel();
    void renderNothing();
    bool swingState(void* arg);
    bool hiddenState(void* arg);
    bool updateLoad();                      // true when a player stands on it
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(Seesaw, 0x50C);

inline bool isSet(const Seesaw::StateFunction& function) { return *(const u32*)&function != 0; }
