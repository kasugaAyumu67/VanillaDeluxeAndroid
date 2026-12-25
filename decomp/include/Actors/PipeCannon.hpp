#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/CannonPipe.hpp"
#include "Physics/Collider.hpp"

class Player;

// A pipe that a player can climb into, and that bends.
class PipeCannonBase : public StageEntity {
public:
    enum { SEGMENT_COUNT = 5 };

    Vec3 seat;                          // the player in it, and its mouth: both from its position
    Vec2 mouth;
    Player* player;                     // in it
    fx32 squash;                        // of its end, before and after it shoots
    Collider collider;
    CannonPipe pipe;
    CannonPipe::Segment segments[SEGMENT_COUNT];
    u16 targetAngle;
    s16 tilt;                           // how far its end isn't upright
    s16 angle;                          // of its end
    u8 playerID;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~PipeCannonBase() {}
    virtual bool updateMain();

    void updateShape();                 // from the angle
    void updateTilt();
    bool turnToTarget();                // true when it is there
    bool findPlayer();                  // one that wants to go in
};
CHECK_SIZEOF(PipeCannonBase, 0x4E4);

// The one that shoots them to another part of the stage: object 0xCA. Its settings say where.
class PipeCannon : public PipeCannonBase {
public:
    typedef bool (PipeCannon::*StateFunction)(s32 unused);

    enum { SETTING_TARGET = 7 };

    struct Target {
        u16 velocity;
        u16 angle;                      // of the pipe
        s16 direction;                  // the player's
        u8 straightFrames;              // it flies without falling
    };
    CHECK_SIZEOF(Target, 8);

    enum { TARGET_COUNT = 6, DEFAULT_TARGET = 4 };

    const Target* target;
    StateFunction updateFunction;
    s8 step;                            // -1: the state ends
    u8 timer;

    virtual s32 onCreate();
    virtual ~PipeCannon();
    virtual bool updateMain();

    bool updateState(s32 unused);
    bool switchState(StateFunction function, s32 unused);
    void setTarget();

    // In this order.
    bool waitState(s32 unused);
    bool enterState(s32 unused);
    bool settleState(s32 unused);
    bool turnState(s32 unused);
    bool zoomState(s32 unused);
    bool shootState(s32 unused);
    bool recoilState(s32 unused);
    bool turnBackState(s32 unused);

    static bool loadResources();
    static Object* construct();

    static const s32 shootSFX[2];       // by character
    static const Target targets[TARGET_COUNT];
    static const ActorProfile profile;

private:
    void holdPlayer(s16 angle);
};
CHECK_SIZEOF(PipeCannon, 0x4F4);

inline bool isSet(const PipeCannon::StateFunction& function) { return *(const u32*)&function != 0; }
