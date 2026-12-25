#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// An Amp, object 0x6E: floats in its place and gives electric shocks.
class Amp : public StageEntity {
public:
    typedef bool (Amp::*StateFunction)(void* arg);

    enum Setting {
        SETTING_BACK_LAYER = 1,
        SETTING_HALF_TILE_RIGHT = 0x10,
        SETTING_HALF_TILE_DOWN = 0x20
    };

    enum Animation {
        ANIMATION_IDLE,
        ANIMATION_SHOCK
    };

    enum { SFX_SHOCK = 0x82 };
    enum { SHOCK_TIME = 120 };

    ModelAnm bodyModel;
    Model effectModel;                      // the electricity around it
    AnimationCtrl effectPattern;
    ::Animation effectAnimation;
    StateFunction updateFunction;
    AcConfig currentAcConfig;
    s16 bobPosition;                        // up and down
    u8 bobTimer;
    u8 freezeTimer;                         // after a shock
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Amp() {}
    virtual bool updateMain();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateBobbing();

    void updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool idleState(void* arg);
    bool electrocuteState(void* arg);

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Amp, 0x5A4);

inline bool isSet(const Amp::StateFunction& function) { return *(const u32*)&function != 0; }
