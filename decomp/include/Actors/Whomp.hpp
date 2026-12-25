#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A Whomp, a living stone slab that falls on players: object 0x49. Some walk to and fro, others stand still and face the
// screen; those can't be touched until they fall.
class Whomp : public StageEntity3DAnm {
public:
    typedef bool (Whomp::*StateFunction)();

    enum Setting {
        SETTING_LARGE = 0xF,
        SETTING_STILL_SHIFT = 4             // it doesn't walk; the next four bits
    };

    enum Animation {
        ANIMATION_STAND,
        ANIMATION_JUMP,
        ANIMATION_RAISE,
        ANIMATION_WALK
    };

    FxRect standingBox;
    FxRect lyingBoxRight;                   // of one that fell to the right, and of the ones that stand still
    FxRect lyingBoxLeft;
    const StateFunction* updateFunction;
    fx32 unk4F0;                            // half a tile above unk4F4; nothing reads these two
    fx32 unk4F4;                            // where it began
    u32 initSettings;
    u32 large;
    u32 still;
    s16 landShakeRotation;
    u16 landTimer;                          // how long it still lies; of a walking one that falls or gets up: its box is changed
    u16 walkTimer;                          // counts up until it turns around
    u16 unk50A;
    u16 landing;                            // it is nearly down: now it can be broken, and the ground is what it hits
    u16 unk50E;
    u16 shakeState;                         // index of shakeVelocities
    u16 shakeTimer;
    u16 breakTimer;
    u16 running;                            // after it has turned to a player
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Whomp();
    virtual bool updateMain();
    virtual void onMegaWalkShockwave();

    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
    bool breakState();                      // some more coins come out
    bool stillRaiseState();
    bool stillLandState();
    bool stillFallState();
    bool stillJumpState();
    bool stillIdleState();
    bool walkRaiseState();
    bool walkLandState();
    bool walkFallState();
    bool walkJumpState();
    bool walkRunState();
    bool walkTurnState();
    bool walkIdleState();

    bool noTileBelow(const CollisionMgr::PointSensor& sensor) const;        // a step ahead
    void updateWalkingSound();

    // By simplePlayerCollisionResult. The ones for damage are for when it falls or lies.
    bool checkPlayerCollisionDamage();      // true when a ground pound broke it
    bool playerCollidedDamage(u8 playerID);
    bool stillCheckPlayerCollision();
    bool walkCheckPlayerCollision();        // true when it turns around at another enemy
    bool playerCollided(u8 playerID);

    void doBreak(u8 playerID);
    void createLandParticles();

    void updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const s16 shakeVelocities[2];
    static const fx32 runVelocities[2];     // by direction, as the next three
    static const fx32 walkVelocities[2];
    static const fx32 tileOffsets[2];
    static const fx32 coinOffsets[2];
    static const fx32 attackRanges[2];      // of the small one and of the large one
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static const StateFunction walkTurnFunction;
    static const StateFunction stillLandFunction;
    static const StateFunction breakFunction;
    static const StateFunction stillRaiseFunction;
    static const StateFunction stillFallFunction;
    static const StateFunction stillJumpFunction;
    static const StateFunction stillIdleFunction;
    static const StateFunction walkRaiseFunction;
    static const StateFunction walkLandFunction;
    static const StateFunction walkIdleFunction;
    static const StateFunction walkFallFunction;
    static const StateFunction walkJumpFunction;
    static const StateFunction walkRunFunction;

private:
    void setBox(const FxRect& box) { activeCollider.config.rect = box; }
    void moveOnGround();
    bool shake();                           // while it lies, before it gets up; true: the next step of rotation
    void jump();
    bool hasJumped();
    void raise();
    void spawnCoin() const;
};
CHECK_SIZEOF(Whomp, 0x51C);
