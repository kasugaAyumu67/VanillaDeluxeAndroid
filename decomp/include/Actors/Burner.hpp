#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Nozzles with a flame that hurts. The lowest two bits of the settings say where it points.
enum BurnerFacing {
    BURNER_RIGHT,
    BURNER_LEFT,
    BURNER_UP,
    BURNER_DOWN,
    BURNER_FACING_COUNT,
    BURNER_SETTING_FACING = 3
};

// The short one, 3 tiles, that never stops: object 0xEA.
class Burner : public StageEntity {
public:
    typedef bool (Burner::*StateFunction)(void* arg);

    Model flameModel;
    Model nozzleModel;
    AnimationCtrl flameAnimation;
    Vec3 nozzleScale;
    Vec3s nozzleRotation;
    Collider collider;
    StateFunction updateFunction;
    StateFunction lastFunction;             // not used
    u32 unk5D8[4];
    s8 updateStep;                          // -1: the state ends
    s8 facing;                              // BurnerFacing

    Burner();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Burner();
    virtual bool updateMain();

    bool burnState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static s8 getFacing(u32 settings);
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    // By BurnerFacing.
    static const s16 flameRotations[BURNER_FACING_COUNT];
    static const s16 nozzleRotations[BURNER_FACING_COUNT];
    static const ColliderInfo colliderInfo;
    static const VecFx32 flameOffsets[BURNER_FACING_COUNT];
    static const AcConfig acConfigs[BURNER_FACING_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(Burner, 0x5EC);

inline bool isSet(const Burner::StateFunction& function) { return *(const u32*)&function != 0; }

// The long one, 6 tiles, that stops now and then: object 0xEB.
class TimedBurner : public StageEntity {
public:
    typedef bool (TimedBurner::*StateFunction)(void* arg);

    enum { STEP_IGNITES = 1 };              // updateStep of burnState(): the frame with the sound

    Model flameModel;
    Model nozzleModel;
    AnimationCtrl flameAnimation;
    Vec3 nozzleScale;
    Vec3s nozzleRotation;
    VecFx16 smokeDirection;
    Collider collider;
    StateFunction updateFunction;
    StateFunction lastFunction;             // not used
    u32 unk5E0;
    u32 smokeEmitter;
    s16 timer;
    u16 unk5EA[3];
    s8 updateStep;                          // -1: the state ends
    s8 facing;                              // BurnerFacing

    TimedBurner();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TimedBurner();
    virtual bool updateMain();

    // What hurts, as long as the flame.
    void updateHitboxDown();
    void updateHitboxUp();
    void updateHitboxLeft();
    void updateHitboxRight();

    bool burnState(void* arg);
    bool pauseState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static s8 getFacing(u32 settings);
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    // By BurnerFacing.
    static const s16 flameRotations[BURNER_FACING_COUNT];
    static const s16 nozzleRotations[BURNER_FACING_COUNT];
    static const fx16 smokeDirections[BURNER_FACING_COUNT][3];
    static const ColliderInfo colliderInfo;
    static const VecFx32 flameOffsets[BURNER_FACING_COUNT];
    static const AcConfig acConfigs[BURNER_FACING_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(TimedBurner, 0x5F4);

inline bool isSet(const TimedBurner::StateFunction& function) { return *(const u32*)&function != 0; }
