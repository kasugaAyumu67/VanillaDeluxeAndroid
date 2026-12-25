#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StagePath.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/Platform.hpp"

// Object 0x4F: the friendly sea creature that carries players along a path. They can stand on its back, head, neck and
// tail. A ground pound makes it lower its head and swim faster for a while.
class Dorrie : public StageEntity {
public:
    enum State {
        STATE_WAIT_FOR_EVENT,
        STATE_TURN,                         // from the front to its side
        STATE_WAIT_FOR_PLAYER,
        STATE_SWIM,
        STATE_COUNT
    };

    enum HeadState {
        HEAD_IS_UP,
        HEAD_LOWERING,
        HEAD_IS_DOWN,
        HEAD_RAISING
    };

    enum HeadRequest {
        RAISE_BY_PATH = 1,
        LOWER_BY_PATH = 2,
        RAISE_AFTER_POUND = 4,
        LOWER_BY_POUND = 8
    };

    enum PathNodeFlag {                     // with those of Stage
        PATH_NODE_LOWERS_HEAD = 0x100,
        PATH_NODE_RAISES_HEAD = 0x200
    };

    enum Setting {
        SETTING_NODE = 0xFF,                // of the path: where it starts. The one with 0 is only there before the
                                            // checkpoint, those with others only after it, one with 0xFF always
        SETTING_SIZE = 0x300000,
        SETTING_DIRECTION = 0xF000000,      // 0 or 1
        SETTING_PATH = 0xF0000000
    };

    enum { SIZE_COUNT = 4 };
    enum { BACK, HEAD, TURNING_COUNT };     // turningPlatforms
    enum { NECK, TAIL, SEGMENT_COUNT };     // segmentPlatforms
    enum { PLATFORM_COUNT = TURNING_COUNT + SEGMENT_COUNT };

    typedef void (Dorrie::*StateFunction)();

    // With a factor the speed changes slowly.
    class Path : public PathFollower {
    public:
        virtual void updateVelocity(const fx32* speedFactor);
    };

    BlendModelAnm model;
    RotatingPlatform turningPlatforms[TURNING_COUNT];
    SegmentPlatform segmentPlatforms[SEGMENT_COUNT];
    Platform* platforms[PLATFORM_COUNT];    // all of them
    Path path;
    Vec3 headPosition;                      // these three from the model
    Vec3 unk6C8;
    Vec3 unk6D8;
    Vec3 pathPosition;
    Vec3 offset;                            // from there: it bobs
    s32 state;                              // State
    u32 size;
    u32 unk710;
    fx32 speedFactor;
    fx32 noWakeY;                           // it has to be higher for the particles
    u32 wakeEmitter;
    u16 bobAngle;
    u16 unk722;
    u16 swayAngle;
    u16 poundTimer;                         // frames it swims faster
    u8 headState;                           // HeadState
    u8 headDown;                            // where it is or goes to
    u8 headRequests;                        // HeadRequest
    u8 pathLowersHead;

    Dorrie() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Dorrie();
    virtual bool updateMain();

    void placeNeckAndTail();
    void placeHead();
    void swimState();
    void waitForPlayerState();
    void turnState();
    void waitForEventState();

    static bool loadResources();
    static Object* construct();

    static const s16 sideAngles[2];         // by direction
    static const u32 wakeParticles[SIZE_COUNT];
    static const fx32 scales[SIZE_COUNT];
    static const RotatingPlatformInfo backPlatforms[2];     // by direction
    static const StateFunction stateFunctions[STATE_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(Dorrie, 0x72C);
