#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Crowber, a crow: object 0x94. It flies in from the side, past the player, turns around and swoops down; then it leaves.
class Crowber : public StageEntity {
public:
    typedef bool (Crowber::*StateFunction)();

    enum Animation {
        ANIMATION_FLY = 0,
        ANIMATION_TURN = 2,
        ANIMATION_DIVE = 3
    };

    enum { HEIGHT_COUNT = 8 };              // it dives from

    ModelAnm model;
    StateFunction updateFunction;
    StateFunction prevUpdateFunction;
    AcConfig colliderConfig;
    Vec3 target;                            // where the player was when it had turned
    u32 turnAngle;                          // around the upright axis, with 12 binary places like the next one
    u32 diveAngle;
    s32 rollLeft;                           // an angle: until it is upright again
    u16 height;                             // above the player, in 16 pixels
    s8 targetPlayerID;
    s8 updateStep;                          // -1: the state ends

    Crowber() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Crowber() {}
    virtual bool updateMain();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    bool leaveState();                      // without diving: the player isn't far enough below
    bool riseState();
    bool diveState();
    bool turnState();
    bool approachState();
    bool updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();

    static const s16 rotationsY[2];         // these four by direction
    static const fx32 riseVelocitiesX[2];
    static const fx32 approachVelocitiesX[2];
    static const fx32 turnVelocities[2];
    static const s16 diveVelocitiesY[HEIGHT_COUNT];     // down
    static const s16 diveTurnSpeeds[HEIGHT_COUNT];
    static const s16 diveSpeeds[HEIGHT_COUNT];
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void loseFeathers();
    void setCircleVelocity(u16 angle);
};
CHECK_SIZEOF(Crowber, 0x4E8);

inline bool isSet(const Crowber::StateFunction& function) { return *(const u32*)&function != 0; }
