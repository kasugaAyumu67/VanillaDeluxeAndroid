#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/ActiveCollider.hpp"

// A Piranha Plant that comes out of a pipe. The next four classes are its objects, one for each way the pipe can point.
class PipePiranha : public StageEntity {
public:
    typedef bool (PipePiranha::*StateFunction)(void* arg);

    enum {                                  // the objects
        PIRANHA_UP = 0x17,
        PIRANHA_DOWN = 0x18,
        PIRANHA_RIGHT = 0x19,
        PIRANHA_LEFT = 0x1A
    };

    enum PipeDirection {
        PIPE_UP,
        PIPE_DOWN,
        PIPE_RIGHT,
        PIPE_LEFT,
        PIPE_DIRECTION_COUNT,
        PIPE_BACKWARDS = 1,                 // bits
        PIPE_SIDEWAYS = 2
    };

    enum Setting {
        SETTING_FIRE = 1,                   // it spits fire
        SETTING_FIREBALLS_SHIFT = 4         // how often: FireballCount
    };

    enum FireballCount {
        ONE_FIREBALL,
        TWO_FIREBALLS,
        THREE_FIREBALLS,
        SIX_FIREBALLS
    };

    ModelAnm model;
    StateFunction updateFunction;
    Vec3 mouthPosition;
    Vec3 stemPosition;
    Vec2 exitPosition;                      // of the pipe
    Vec2 pipePosition;                      // a tile of it
    ActiveCollider stemCollider;
    fx32 pipeTarget;                        // x or y inside the pipe
    s16 transitCooldown;
    s16 fireballSpawned;                    // bool: since it turned last
    s16 neckRotation;
    u8 firePiranhaFlag;                     // bool
    u8 lookDirection;                       // 1: down, or left
    u8 pipeDirection;                       // PipeDirection
    bool invisibleFlag;
    u8 spinDirection;                       // where it turns to
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~PipePiranha() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onSpinDrillHit();
    virtual void onBlueShellHit();

    void spawnCoin();                       // out of the pipe
    static void modelCallback(NNSG3dRS* rs);        // turns the neck

    bool defeatedState(void* arg);
    bool enterPipeState(void* arg);
    bool attackState(void* arg);
    bool leavePipeState(void* arg);
    bool waitState(void* arg);

    void updateNeckRotation();
    void fetchSpinDirection();
    void fetchNeckPosition();
    void spawnFireball();
    bool updateSpinRotation();              // true: it is turned to spinDirection
    void setDirection();
    void updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();

    static const s16 attackDurations[2];    // [1]: with fire
    static const s16 rotationYSteps[2];     // by direction, as the next one
    static const s16 rotationsY[2];
    static const s16 rotationsZ[PIPE_DIRECTION_COUNT];
    static const u32 idleAnimationIDs[2];   // [1]: with fire
    static const fx32 pipeVelocities[2];    // [1]: for PIPE_BACKWARDS
    static const VecFx32 mouthOffset;
    static const fx32 exitOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 exitOffsetsY[PIPE_DIRECTION_COUNT];
    static const fx32 headHitboxOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 coinVelocitiesX[PIPE_DIRECTION_COUNT];
    static const fx32 headHitboxOffsetsY[PIPE_DIRECTION_COUNT];
    static const fx32 centerOffsetsY[PIPE_DIRECTION_COUNT];
    static const fx32 pipeOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 pipeOffsetsY[PIPE_DIRECTION_COUNT];
    static const fx32 centerOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 coinVelocitiesY[PIPE_DIRECTION_COUNT];
    static const AcConfig acConfig;
    static const s16 neckTargetAngles[PIPE_DIRECTION_COUNT][2][2];      // [1]: far away; [1]: lookDirection

private:
    Vec3 getCenter() const { return Vec3(position.x + centerOffset.x, position.y + centerOffset.y, position.z); }
    void setPipeVelocity(bool outwards);
    void playBiteSFX(s32 frame1, s32 frame2, s32 frame3) const;
    bool isFireballTime() const;
};
CHECK_SIZEOF(PipePiranha, 0x59C);

inline bool isSet(const PipePiranha::StateFunction& function) { return *(const u32*)&function != 0; }

class PiranhaUp : public PipePiranha {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PiranhaDown : public PipePiranha {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PiranhaRight : public PipePiranha {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PiranhaLeft : public PipePiranha {
public:
    static Object* construct();
    static const ActorProfile profile;
};
