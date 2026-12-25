#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/Collider.hpp"
#include "Physics/Platform.hpp"

// The cannon that shoots the player to another world: object 0x10D. A player climbs in from above; then it rises, turns
// around with its barrel lowered, aims and shoots.
class WarpCannon : public StageEntity {
public:
    typedef bool (WarpCannon::*StateFunction)();

    enum { SETTING_WORLD_SHIFT = 28 };      // the world from 1; 0: the one the player is in

    enum EnterStep { ENTER_WAITS, ENTER_CLIMBS_IN };

    AnimationCtrl worldNumber;              // on its front
    Collider collider;
    ModelAnm model;
    Vec3 seat;                              // where the player is, and the muzzle: when it was drawn last
    Vec3 muzzle;
    Vec3 colliderScale;
    SegmentPlatform topPlatform;            // for the feet: its rounded top
    SegmentPlatform leftPlatform;
    SegmentPlatform rightPlatform;
    const StateFunction* updateFunction;
    VecFx32 batteryPosition;                // the part that turns, with the barrel; x is up in the model
    u32 unk6C4;
    fx32 unk6C8;
    u32 unk6CC[3];
    u32 holdsPlayer;
    u32 turnedAngle;                        // so far
    s16 batteryAngle;
    s16 targetAngle;                        // once it has turned
    s16 barrelAngle;
    u16 unk6E6;
    u16 enterStep;                          // EnterStep
    u16 timer;
    u16 worldFrame;                         // of worldNumber
    u16 barrelLowered;                      // and the sound was played
    u16 unk6F0;
    u8 playerOnTop;                         // in this frame, near the opening
    u8 playerID;                            // the one in it
    u8 topPlayerID;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~WarpCannon() {}
    virtual bool updateMain();
    virtual void updateAnimation();

    void initPlatforms();
    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    static void modelCallback(NNSG3dRS* state);
    static void topCollision(StageActor& self, StageActor& other);

    // From the last to the first.
    bool emptyState();
    bool shootState();
    bool aimState();
    bool turnState();
    bool riseState();
    bool waitState();
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const s16 targetAngles[2];
    static const AcConfig acConfig;
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;

    static const StateFunction turnFunction;
    static const StateFunction waitFunction;
    static const StateFunction shootFunction;
    static const StateFunction riseFunction;
    static const StateFunction emptyFunction;
    static const StateFunction aimFunction;
};
CHECK_SIZEOF(WarpCannon, 0x6F8);
