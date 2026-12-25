#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Spike Bass, a fish that swims to and fro at the surface with the camera and jumps out of the water every second time
// it has turned: object 0x96.
class SpikeBass : public StageEntity {
public:
    typedef bool (SpikeBass::*StateFunction)();

    enum Setting { SETTING_SPAWNED = 0x10 };    // a SpikeBassSpawner made it

    ModelAnm model;
    StateFunction updateFunction;
    StateFunction prevUpdateFunction;
    u32 spawnerGUID;
    fx32 jumpStartVelocityX;
    u8 jumpCooldown;                        // frames until it jumps, once it is set
    bool diving;                            // it has fallen back and isn't at the surface yet
    u8 turnCount;
    s8 updateStep;                          // -1: the state ends

    SpikeBass() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SpikeBass() {}
    virtual bool updateMain();

    void updateEffects();                   // of going through the surface
    bool jumpState();
    bool beginJumpState();                  // down first, then up to the surface
    bool swimState();
    void updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();

    static const fx32 velocitiesX[2];       // by direction
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void turnTowardsVelocity(s16 step);     // its nose up or down
};
CHECK_SIZEOF(SpikeBass, 0x4B8);

inline bool isSet(const SpikeBass::StateFunction& function) { return *(const u32*)&function != 0; }
