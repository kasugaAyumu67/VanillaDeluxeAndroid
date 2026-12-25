#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Nitro/Gx.hpp"

// A ball of fire that jumps out of the lava, as high as it was placed, and leaves a trail of small flames: object 0x39.
class Podoboo : public StageEntity {
public:
    typedef bool (Podoboo::*StateFunction)();

    enum {
        TRAIL_COUNT = 8,
        FRAME_COUNT = 8,
        JUMP_HEIGHT_COUNT = 32,
        JUMP_VELOCITY_COUNT = 25                // for the heights after these there is none
    };

    const StateFunction* updateFunction;
    Vec3 trailPositions[TRAIL_COUNT];
    fx32 spawnY;
    u32 unk47C[3];
    u16 trailActive[TRAIL_COUNT];               // bool
    u32 unk498[4];
    u16 trailTimers[TRAIL_COUNT];
    u16 trailPictures[TRAIL_COUNT];
    u16 inLava;                                 // bool: it waits there and isn't drawn
    u16 waitTimer;
    u16 trailTimer;                             // until the next flame
    u16 riseTimer;                              // no gravity
    u16 animationFrame;
    u16 picture;
    u16 unk4D4;
    u16 drawFlags;                              // OAM::Flags
    s8 updateStep;                              // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual ~Podoboo() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool jumpState();
    void checkSplash();
    bool isLavaAt(fx32 offsetY) const;          // from its position
    void updateTrail();
    void spawnTrail();
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static GXOamAttr* const pictures[11];       // the ball, from PICTURE_TRAIL on the trail
    static const u16 lavaDrawFlags[2];          // [1]: while it is in the lava
    static const AcConfig acConfig;
    static const u16 pictureIDs[2][FRAME_COUNT];        // [1]: on its way down
    static const fx32 jumpVelocities[JUMP_VELOCITY_COUNT];
    static const StateFunction jumpFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Podoboo, 0x4DC);
