#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// The current in front of a pipe under water, which pushes the players away. The next four classes are its objects, one
// for each way the pipe can point.
class PipeCurrent : public StageEntity {
public:
    enum {                                  // the objects
        CURRENT_UP = 0x32,
        CURRENT_DOWN = 0x33,
        CURRENT_RIGHT = 0x34,
        CURRENT_LEFT = 0x35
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

    // A bubble shoots out of the pipe, slows down and then drifts away.
    class Bubble {
    public:
        Vec2 position;
        Vec2 velocity;
        u8 pipeDirection;                   // PipeDirection
        u8 lifeTimer;                       // 0: for ever
        u8 driftTimer;
        u8 drifts;                          // bool
        u8 active;                          // bool

        Bubble();
        void render() const;
        void update();
        bool spawn(fx32 x, fx32 y, u32 pipeDirection, u8 lifeTime);     // false when it is there already
    };
    CHECK_SIZEOF(Bubble, 0x20);

    enum { BUBBLE_COUNT = 3, DISTANCE_COUNT = 8 };

    Bubble bubbles[BUBBLE_COUNT];
    u32 unk454[2];
    AcConfig config;
    Vec2 pipePosition;                      // a tile of it
    u16 timer;
    u8 pipeDirection;                       // PipeDirection
    u8 unk487;
    u8 hasPipe;                             // bool

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~PipeCurrent() {}
    virtual bool updateMain();

    bool pushPlayer();                      // false when there is none in it
    void spawnBubble();

    static bool loadResources();

    static const s8 wobbleOffsets[4];       // pixels
    static const fx32 bubbleVelocitiesY[PIPE_DIRECTION_COUNT];
    static const s16 pushAccels[DISTANCE_COUNT];        // by the tiles from the pipe
    static const fx32 pipeStepsX[PIPE_DIRECTION_COUNT];
    static const fx32 pipeStepsY[PIPE_DIRECTION_COUNT];
    static const fx32 bubbleVelocitiesX[PIPE_DIRECTION_COUNT];
    static const VecFx32Pair bubbleOffsets[PIPE_DIRECTION_COUNT];
    static const AcConfig acConfigs[PIPE_DIRECTION_COUNT];
};
CHECK_SIZEOF(PipeCurrent, 0x48C);

class PipeCurrentUp : public PipeCurrent {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PipeCurrentDown : public PipeCurrent {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PipeCurrentRight : public PipeCurrent {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PipeCurrentLeft : public PipeCurrent {
public:
    static Object* construct();
    static const ActorProfile profile;
};
