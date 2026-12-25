#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// Floats on the water and sinks under a player that isn't mini. When the player leaves it, it comes up again, rolls and
// bobs. Object 0xD0.
class Barrel : public StageEntity {
public:
    typedef bool (Barrel::*StateFunction)(void* arg);

    enum Setting { SETTING_STAYS = 1 };     // it isn't removed off the screen

    Model model;
    StateFunction updateFunction;
    s16 updateStep;
    fx32 surface;                           // of the water
    fx32 acceleration;                      // downwards
    fx32 push;                              // the same while it dips in and comes back
    u16 timer;
    u16 rollTimer;                          // it rolls evenly that long, then slower and slower and a bit back
    u16 slowRollTimer;                      // the same, but slower
    s16 rollSpeed;
    s16 slowRollSpeed;
    u8 bobHeight;                           // pixels
    s8 powerup;                             // PowerupState of the player on it
    u8 stays;
    bool slowedDown;                        // it is deep enough and sinks slower
    bool rollsBack;
    bool slowRollsBack;
    RotatingPlatform platform;

    Barrel() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Barrel() {}
    virtual bool updateMain();

    bool bobState(void* arg);
    bool riseWithPlayerState(void* arg);
    bool riseState(void* arg);
    bool dropPlayerState(void* arg);
    bool sinkState(void* arg);
    bool comeBackState(void* arg);
    bool dipState(void* arg);
    bool carryMiniState(void* arg);
    bool floatState(void* arg);
    bool isPlayerOn();                      // and notes the powerup
    void switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;

private:
    void updateRoll();
    void splash();
};
CHECK_SIZEOF(Barrel, 0x51C);

inline bool isSet(const Barrel::StateFunction& function) { return *(const u32*)&function != 0; }
