#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// Closes a BellowsPipe until there is so much air in it that it shoots off. Object 0xCD.
class Cork : public StageEntity {
public:
    typedef bool (Cork::*StateFunction)(void* arg);

    enum ObjectID { CORK_ID = 0xCD };

    Model model;
    Collider collider;
    StateFunction updateFunction;
    u32 trailEmitter;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Cork() {}
    virtual bool updateMain();

    bool flyState(void* arg);
    bool closedState(void* arg);
    bool updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(Cork, 0x500);

inline bool isSet(const Cork::StateFunction& function) { return *(const u32*)&function != 0; }
