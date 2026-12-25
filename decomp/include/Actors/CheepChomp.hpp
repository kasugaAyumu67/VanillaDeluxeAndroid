#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Cheep Chomp, a large fish that sucks players in and swallows them: object 0x70. There is only one at a time.
class CheepChomp : public StageEntity3DAnm {
public:
    typedef bool (CheepChomp::*StateFunction)();

    enum ObjectID { CHEEP_CHOMP = 0x70 };

    ActiveCollider mouthCollider;
    FxRect hitbox;
    Vec3 playerDistance;                    // to the player it chases
    Vec3 rootPosition;                      // of the model
    Vec2 pushVelocities[2];                 // these and the other two of pushes: nothing starts one
    const StateFunction* updateFunction;
    u32 isOutsideCamera;
    fx32 lastFrame;                         // of the animation
    fx32 swimCenterX;                       // it swims to and fro around it
    fx32 speed;
    u16 unk5C8;
    u16 pushTimers[2];
    u16 swallowTimer;
    u16 unk5D0;
    u16 playerInMouth;
    u16 biteTimer;                          // the animation stops for a moment
    s8 pushedPlayerIDs[2];
    u8 stoppedAnimation;
    bool caught;                            // the player can't get away any more
    bool mouthOpen;
    bool playerReached;
    u8 turnedBack;                          // at the end of where it swims
    u8 caughtPlayerID;
    u8 turning;
    u8 swimDirection;                       // Direction
    u8 bobCount;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~CheepChomp() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void updateFireballWiggle();
    virtual void onBlockHit();
    virtual void onFireballHit();
    virtual void onStomped();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void preRender3D();
    virtual void postRender3D();

    bool swallowState();
    bool restState();
    bool attackState();
    bool chaseState();
    bool swimState();
    void updateState();
    bool switchState(const StateFunction& function);

    inline fx32 getNextFrame() const;
    inline void turnTo(fx32 x, fx32 y, s16 step);
    inline void swimTo(Vec3& way, fx32 speed);
    void moveOn(fx32 speed);                // to where the player was
    void chasePlayer(fx32 speed);
    void swim();
    bool updateTurn();                      // true when it has just turned around
    bool swimToAndFro();                    // true when it goes the other way
    void updateHitbox();
    void updateMouth();
    bool touchesMouth();                    // a player does
    void updatePushes();
    void updatePush(s32 index);

    static bool loadResources();
    static Object* construct();

    static const s16 rotationYSteps[2];             // these by direction
    static const s16 rotationsY[2];
    static const fx32 bobAccelerations[2];
    static const fx32 bobVelocities[2];             // it turns from down to up here and back
    static const fx32 spawnVelocitiesX[2];
    static const fx32 swimVelocitiesX[2];
    static const AcConfig mouthConfig;
    static const AcConfig acConfig;
    static const StateFunction swallowFunction;
    static const StateFunction chaseFunction;
    static const StateFunction swimFunction;
    static const StateFunction attackFunction;
    static const StateFunction restFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(CheepChomp, 0x5E4);
