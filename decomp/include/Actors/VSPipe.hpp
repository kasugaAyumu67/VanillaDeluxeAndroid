#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/PipeRenderer.hpp"
#include "Physics/Collider.hpp"

// The pipe that rises from the ground in Mario vs. Luigi for a player to come out of, and goes again. Object 0x10B.
class VSPipe : public Actor {
public:
    typedef bool (VSPipe::*StateFunction)(void* arg);

    enum { OBJECT_ID = 0x10B };

    Collider collider;
    PipeRenderer pipe;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    BOOL playerOnTop;                       // the one it is there for; nothing reads it
    s32 timer;
    fx32 height;
    s8 updateStep;

    VSPipe();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~VSPipe();

    bool leaveState(void* arg);
    bool riseState(void* arg);
    bool waitState(void* arg);              // until the player has come out
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void topCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(VSPipe, 0x398);

inline bool isSet(const VSPipe::StateFunction& function) { return *(const u32*)&function != 0; }
