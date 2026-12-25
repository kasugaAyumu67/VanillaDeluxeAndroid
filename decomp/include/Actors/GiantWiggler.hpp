#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StagePath.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/Platform.hpp"

// A Wiggler more than five screens long that players ride on: object 0xE0. Its head follows a path of the area; humps go
// through its body from front to back.
class GiantWiggler : public StageEntity {
public:
    enum { SETTING_PATH_MASK = 0xF };

    enum {
        PART_COUNT = 29,                    // the head first
        PLATFORM_NOSE = PART_COUNT,         // the last platform, in front of the head
        PLATFORM_COUNT,
        BODY_MODEL_COUNT = 4,
        PART_DELAY = 8,                     // frames from one part to the next
        HISTORY_LENGTH = PART_COUNT * PART_DELAY
    };

    enum PartKind {
        KIND_HEAD,
        KIND_BODY_1,
        KIND_BODY_2,
        KIND_BODY_3,
        KIND_TAIL,
        KIND_COUNT
    };

    enum HumpKind {
        HUMP_LOW,
        HUMP_MIDDLE,
        HUMP_HIGH,                          // throws players into the air; nothing makes one
        HUMP_NONE,
        HUMP_KIND_COUNT
    };

    enum HumpMode {                         // by the path's nodes
        MODE_THIRD_HIGHER,                  // every third one is middle high, the others low
        MODE_1,                             // these three: all low
        MODE_2,
        MODE_3
    };

    enum PathNodeFlag {
        PATH_NODE_MODE_1 = 0x100,           // only of the first node
        PATH_NODE_MODE_2 = 0x200,
        PATH_NODE_MODE_3 = 0x400            // the other nodes
    };

    PathFollower follower;
    Vec3 pathPosition;
    s16 humpAngle;                          // half a circle for each hump
    s16 humpAngleStep;
    u16 historyFrame;                       // the newest place in the histories
    u16 unk43A;
    u8 humpKind;                            // HumpKind
    u8 humpCount;
    u8 humpMode;                            // HumpMode
    u8 blinkTimer;
    ModelAnm headModel;
    Model bodyModels[BODY_MODEL_COUNT];
    AnimationCtrl blinkAnimation;
    u8 unk754[HISTORY_LENGTH];
    Vec3 partPositions[PART_COUNT];
    Vec3 lastPartPositions[PART_COUNT];
    RoundPlatform platforms[PLATFORM_COUNT];
    ActiveCollider partColliders[PART_COUNT];
    Vec3 partOffsets[PART_COUNT];           // from its position
    s16 heightHistory[HISTORY_LENGTH];      // of the head above the path, in pixels
    u8 humpHistory[HISTORY_LENGTH];         // HumpKind
    u8 partFar[PART_COUNT];                 // bool: from all players, it has no platform and no collider
    u8 partWasFar[PART_COUNT];              // bool: in the frame before
    u8 partOutsideCamera[PART_COUNT];       // bool
    u8 swayTimers[PART_COUNT];              // the parts move a little up and down
    u8 partKinds[PART_COUNT];               // PartKind
    u8 unk354D[PART_COUNT];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~GiantWiggler() {}
    virtual bool updateMain();
    virtual bool skipRender();

    bool isPartFar(s32 part);
    fx32 getGroundY();

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const u8 humpCooldowns[HUMP_KIND_COUNT];             // these by HumpKind
    static const s8 jumpDurations[HUMP_KIND_COUNT];
    static const s16 humpAngleSteps[HUMP_KIND_COUNT];
    static const s16 launchVelocities[HUMP_KIND_COUNT];         // of what else stands on a high one
    static const s16 jumpVelocities[HUMP_KIND_COUNT];           // and of players
    static const fx32 humpHeights[HUMP_KIND_COUNT];
    static const u32 modelFiles[KIND_COUNT];                    // these by PartKind
    static const fx32 partLengths[KIND_COUNT];                  // to the next part
    static const fx32 partRadii[KIND_COUNT];
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    inline FxRect getPartBox(s32 part) const;
    inline void updateHump();
    inline void movePart(s32 part, s32 frame);
    inline void updatePartNear(s32 part);                       // its platform and collider come and go
    inline void updatePlatform(RoundPlatform& platform, fx32 x, fx32 y, s32 frame);
};
CHECK_SIZEOF(GiantWiggler, 0x356C);
