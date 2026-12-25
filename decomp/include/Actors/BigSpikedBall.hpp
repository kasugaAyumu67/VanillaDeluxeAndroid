#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// A large SpikedBall with code of its own: object 0xB9. Blocks don't stop it. Its settings are the same, but for the ID.
class BigSpikedBall : public StageEntity {
public:
    typedef bool (BigSpikedBall::*StateFunction)();

    enum ObjectID { BIG_SPIKED_BALL = 0xB9 };

    Model model;
    StateFunction updateFunction;
    FxRect hitbox;
    u32 dustEmitterID;
    CollisionMgr::Result groundCollision;   // in the frame before
    bool bouncing;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BigSpikedBall() {}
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
CHECK_SIZEOF(BigSpikedBall, 0x4A8);

inline bool isSet(const BigSpikedBall::StateFunction& function) { return *(const u32*)&function != 0; }
