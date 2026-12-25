#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Nitro/Gx.hpp"

// A hand in the background that follows Stage::phantomHandsTarget: object 0x98.
class PhantomHand : public StageEntity {
public:
    typedef bool (PhantomHand::*StateFunction)(void* arg);

    enum Setting { SETTING_DISABLE_BIT = 0xF };     // of Stage::phantomHandsDisableMask; 0 for none

    BlendModelAnm model;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    u32 unk4C8[2];
    s8 updateStep;

    PhantomHand();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~PhantomHand();
    virtual bool updateMain();

    bool mainState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(PhantomHand, 0x4D4);

inline bool isSet(const PhantomHand::StateFunction& function) { return *(const u32*)&function != 0; }

// Something invisible that floats to and fro for the hands to follow: object 0x99. When it hits a player it stops and
// shows.
class PhantomHandsTarget : public StageEntity {
public:
    typedef bool (PhantomHandsTarget::*StateFunction)(void* arg);

    Vec3 spawnPosition;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    fx32 left;                              // where it turns around
    fx32 right;
    fx32 top;                               // nothing reads the next two
    fx32 bottom;
    s16 waitTimer;
    s16 unk426;
    u32 unk428;
    u8 unk42C;

    PhantomHandsTarget();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~PhantomHandsTarget();
    virtual bool updateMain();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool waitState(void* arg);
    bool moveState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const fx32 velocities[2];        // by direction
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(PhantomHandsTarget, 0x430);

inline bool isSet(const PhantomHandsTarget::StateFunction& function) { return *(const u32*)&function != 0; }
