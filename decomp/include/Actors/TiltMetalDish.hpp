#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A metal dish on a chain that tips to the side where the players stand, and sinks a little under them: object 0xA9.
class TiltMetalDish : public StageEntity {
public:
    typedef bool (TiltMetalDish::*StateFunction)(void* arg);

    enum ModelID { MODEL_CHAIN, MODEL_DISH, MODEL_COUNT };
    enum Setting { SETTING_ANGLE_LIMIT = 3 };       // index of tiltAngleLimits

    StateFunction updateFunction;
    Model models[MODEL_COUNT];
    RotatingPlatform platform;
    fx32 originalY;
    fx32 wobbleOffset;                      // up and down
    fx32 wobbleVelocity;
    fx32 wobbleAccel;
    s16 tiltAngle;
    u16 tiltAngleLimit;
    s8 updateStep;                          // -1: the state ends
    s8 tiltAccel;
    s8 tiltVelocity;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TiltMetalDish() {}
    virtual bool updateMain();

    void getEnds(fx32& left, fx32& right);

    bool mainState(void* arg);
    void updateChainWobble();
    void attenuateChainWobble();
    void attenuateTiltAngle();
    void updateBalance();
    s32 getTiltAccelFromAngle() const;
    void updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const u16 tiltAngleLimits[4];
    static const ActorProfile profile;
};
CHECK_SIZEOF(TiltMetalDish, 0x5A4);

inline bool isSet(const TiltMetalDish::StateFunction& function) { return *(const u32*)&function != 0; }
