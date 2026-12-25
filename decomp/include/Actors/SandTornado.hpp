#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A tornado in the desert that takes the player up in circles and lets go at its top. Object 0xE1.
class SandTornado : public StageEntity {
public:
    typedef bool (SandTornado::*StateFunction)(void* arg);

    ModelAnm model;
    AnimationCtrl textureAnimation;
    StateFunction updateFunction;
    StateFunction prevUpdateFunction;
    u32 unk4D8[4];                          // the first two are set to 0, no more
    s8 updateStep;                          // -1: the state ends

    SandTornado();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SandTornado();
    virtual bool updateMain();

    bool standState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void touchCallback(ActiveCollider& self, ActiveCollider& other);

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SandTornado, 0x4EC);

inline bool isSet(const SandTornado::StateFunction& function) { return *(const u32*)&function != 0; }
