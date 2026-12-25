#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// A flap in a passage that lets players through one way only: object 0xD5. It shuts when they are gone.
class Flipper : public StageEntity {
public:
    typedef bool (Flipper::*StateFunction)(void* arg);

    enum Kind {                             // where it points when it is shut, and where players push it
        UP_TO_RIGHT,
        UP_TO_LEFT,
        DOWN_TO_RIGHT,
        DOWN_TO_LEFT,
        RIGHT_TO_UP,
        RIGHT_TO_DOWN,
        LEFT_TO_UP,
        LEFT_TO_DOWN
    };

    enum { SETTING_KIND_MASK = 0xF };

    Model models[2];
    Vec3s restRotation;                     // when it doesn't shake
    Collider collider;
    StateFunction updateFunction;
    s16 updateStep;
    s32 shakesLeft;
    bool mirrored;                          // which of the models: their pictures show the way
    bool pushed;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Flipper() {}
    virtual bool updateMain();

    bool closeState(void* arg);
    bool shakeState(void* arg);
    bool openState(void* arg);
    bool pushedState(void* arg);
    bool closedState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();

    static const AcConfig rightConfig;      // what is below it notices players there
    static const AcConfig leftConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Flipper, 0x5A0);

inline bool isSet(const Flipper::StateFunction& function) { return *(const u32*)&function != 0; }
