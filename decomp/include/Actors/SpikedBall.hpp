#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// An iron ball with spikes that rolls down slopes and through blocks: object 0x67.
class SpikedBall : public StageEntity {
public:
    typedef bool (SpikedBall::*StateFunction)();

    enum ObjectID { SPIKED_BALL = 0x67 };

    enum Setting {
        SETTING_SPEED = 3,                  // index in velocitiesX; with 0 it only rolls on slopes
        SETTING_DIRECTION = 0x30,           // left, right, towards the player
        SETTING_DIRECTION_SHIFT = 4,
        SETTING_ONLY_TO_PLAYER = 0x100,     // it isn't there when the player is on the other side
        SETTING_BOUNCES = 0x1000,           // walls don't make it slower
        SETTING_ID = 0xF0000,               // not 0: it waits for the SpikedBallTrigger with this ID
        SETTING_ID_SHIFT = 16
    };

    Model model;
    StateFunction updateFunction;
    FxRect hitbox;
    CollisionMgr::Result groundCollision;   // in the frame before
    u32 dustEmitterID;
    bool bouncing;
    s8 updateStep;
    u16 renderY;                            // from its position to the model's middle: more once it rolls
    u8 spikedBallID;
    bool triggered;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SpikedBall() {}
    virtual bool updateMain();
    virtual void onBlockHit();

    bool mainState();
    void updateVelocity();
    void updateState();
    bool switchState(StateFunction function);

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::LineSensorH topSensor;
    static const CollisionMgr::LineSensorH bottomSensor;
    static const CollisionMgr::LineSensorV sideSensor;
    static const fx16 velocitiesX[3][2];            // by speed and direction
    static const fx16 slopeVelocitiesX[2];          // [1]: the slope goes up to the right
    static const fx32 slopeAccelerationsX[CollisionMgr::STEEPNESS_COUNT];
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBall, 0x4AC);

inline bool isSet(const SpikedBall::StateFunction& function) { return *(const u32*)&function != 0; }
