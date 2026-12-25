#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"

// A springboard that players can carry, or one twice as big that they can't. Object 0xED.
class Trampoline : public StageEntity3D {
public:
    typedef bool (Trampoline::*StateFunction)();

    enum Setting {
        SETTING_BIGGER = 0xF,
        SETTING_HALF_TILE_RIGHT = 0xF0
    };

    enum JumpTrigger {
        TRIGGER_NONE,
        TRIGGER_BOOST,                      // the player pressed the key in time
        TRIGGER_NORMAL
    };

    const StateFunction* updateFunction;
    FxRect hitboxRect;
    Vec3 modelTopPosition;                  // where its upper end is
    fx32 playerVelocity[Game::PLAYER_MAX];
    fx32 playerPositionX[Game::PLAYER_MAX];
    fx32 hitboxY;
    fx32 hitboxHeight;
    fx32 groundForce;                       // of the ground it stood on
    u32 biggerFlag;                         // 1: twice as big, and nobody can carry it
    fx32 animScale;                         // how much it is pressed down: 1 when it isn't
    fx32 animScaleInv;
    u16 playerJumpBoost[Game::PLAYER_MAX];  // a jump key was held already when the player landed on it
    u16 remainingGroundForce;               // bool
    u16 playerReleaseCooldown[Game::PLAYER_MAX];
    u16 onGround;
    u16 playerJumping[Game::PLAYER_MAX];
    u16 playerJumpTrigger[Game::PLAYER_MAX];    // JumpTrigger
    u16 stomping;
    u16 bounceCounter;
    s8 updateStep;                          // -1: the state ends
    u8 carryCooldown;
    u8 contractTimer;                       // while it is pressed, counts down

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Trampoline() {}
    virtual bool updateMain();
    virtual bool updateCarried();
    virtual bool updateDropped();
    virtual void thrown();
    virtual void thrownStop();
    virtual void grabbed();
    virtual void released();
    virtual void onBlockHit();
    virtual void onMegaWalkShockwave();
    virtual void onMegaGroundPoundShockwave();
    virtual void preRender3D();
    virtual void postRender3D();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    static void modelCallback(NNSG3dRS* rs);

    void updatePlayerJump(u8 playerID);
    bool updateJumpBoostKeys(Player& player, u8 playerID);
    bool updatePlayerInteractions();
    bool checkStomp(ActiveCollider& collider, Player& player);
    void updateScale();
    void updateHitbox();
    void applyHitbox();
    void clearJump(u8 playerID);

    bool updateState();
    bool switchState(const StateFunction& function);
    bool mainState();
    bool carriedState();

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const StateFunction mainFunction;
    static const StateFunction carriedFunction;

    // By biggerFlag.
    static const u8 animationDurations[2];
    static const fx32 jumpBoostVelocities[2];
    static const fx32 jumpOffsets[2];               // of a player's place, from the upper end

    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::LineSensorV sideSensor;
    static const CollisionMgr::LineSensorH bottomSensorBig;
    static const CollisionMgr::LineSensorH topSensorBig;
    static const CollisionMgr::LineSensorV sideSensorBig;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Trampoline, 0x508);
