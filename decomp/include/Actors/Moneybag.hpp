#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A purse that looks like a coin until a player is near, then hops away: object 0x76. Hits get coins out of it, the third
// stomp the item that is in it.
class Moneybag : public StageEntity3DAnm {
public:
    typedef bool (Moneybag::*StateFunction)();

    enum AnimationID {
        ANIMATION_JUMP,
        ANIMATION_JUMP_END,
        ANIMATION_WALK,
        ANIMATION_WALK_END
    };

    enum HopStep {
        HOP_IN_AIR,
        HOP_LANDED,
        HOP_WAITS                           // until the animation leaves the ground
    };

    enum { STOMPS = 3, FIREBALL_HITS = 5, SCATTERED_COINS = 5 };
    enum { SHAKE_STEP_COUNT = 4 };

    const StateFunction* updateFunction;
    u16 unk4C0;
    u16 unk4C2;
    u16 hopsInPlace;
    u16 coinCount;                          // when it scatters them
    u16 stompCount;
    u16 blinkTimer;                         // after a hit
    u16 shakeCount;                         // steps in this direction
    u16 shakeStep;                          // index of shakeSteps
    u16 shakesBack;
    u16 shakeTimer;
    u16 fleeTimer;                          // after a fireball it hops away wherever the player is
    u16 fireballHits;
    u8 hopStep;                             // HopStep
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Moneybag() {}
    virtual bool updateMain();
    virtual void onFireballHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool scatterState();                    // a coin in each frame, then it is gone
    bool burstState();                      // lets the item out
    bool shakeState();
    bool hopState();
    bool noticeState();
    bool standState();                      // nothing switches to it
    bool coinState();                       // looks like one
    void spawnCoin();
    bool updateState();
    bool switchState(const StateFunction* function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    static bool loadResources();
    static Object* construct();

    static const fx32 dustOffsetsX[2];      // by direction
    static const fx32 hopVelocitiesX[2];
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const fx32 shakeSteps[SHAKE_STEP_COUNT];
    static const AcConfig acConfig;
    static const StateFunction standFunction;
    static const StateFunction noticeFunction;
    static const StateFunction coinFunction;
    static const StateFunction scatterFunction;
    static const StateFunction burstFunction;
    static const StateFunction shakeFunction;
    static const StateFunction hopFunction;
    static const ActorProfile profile;

private:
    fx32 getFrameNumber() const { return model.frameController.currentFrame + FX32(1) & -FX32(1); }     // from 1.0 on
    void updateCollision();
    void hopAway();
    void hopWithDust();
    void prepareHop(bool inPlace);
    void createBurstParticles();
};
CHECK_SIZEOF(Moneybag, 0x4DC);
