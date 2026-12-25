#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// A Buzzy Beetle, object 0x36: walks on the ground or on the ceiling, from where it drops in its shell when a player
// is below.
class BuzzyBeetle : public StageEntity {
public:
    typedef bool (BuzzyBeetle::*StateFunction)(u32 again);      // nobody reads it

    enum Setting {
        SETTING_STATE = 3               // StateID
    };

    enum StateID {
        STATE_WALK,
        STATE_CEILING,                  // of a value the bit that it hangs there
        STATE_IN_SHELL
    };

    enum {
        SHELL_TIME = 511,
        SHELL_SHAKE_TIME = 96,
        DROP_RANGE = 64                 // pixels to each side
    };

    ModelAnm model;
    Model shellModel;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    AcConfig acConfig;
    CollisionMgr::PointSensor topSensor;
    CollisionMgr::PointSensor bottomSensor;
    CollisionMgr::PointSensor sideSensor;
    u16 carriedTimer;                   // before timer goes on: who picks up a shell has more time
    u16 timer;                          // until it comes out of its shell; on the ceiling: whether it has touched it
    bool upsideDown;
    u8 stateID;                         // StateID
    s8 updateStep;                      // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BuzzyBeetle() {}
    virtual bool updateMain();
    virtual bool updateCarried();
    virtual bool updateRolling();
    virtual void updateAnimation();
    virtual void thrown();
    virtual void thrownStop();
    virtual void grabbed();
    virtual void released();
    virtual void shellStarted(Player& player);
    virtual void shellKicked();
    virtual void shellStopped();
    virtual void onBlockHit();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    static bool loadResources();
    static Object* construct();

    bool checkDamaged(Player& player);                      // true when the player was hurt
    bool updateBeginShellExit();                            // true when it is time to come out

    bool updateState(u32 again);
    bool switchState(StateFunction function, u32 again);    // again: also when it is in it already
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool walkState(u32 again);
    bool ceilingState(u32 again);
    bool turnState(u32 again);                              // then goes on with what it did before
    bool inShellState(u32 again);

    // By direction.
    static const s16 shellExitRotationsX[2];                // it shakes between these
    static const s16 ceilingRotationsY[2];
    static const fx16 droppedVelocitiesX[2];                // of its shell once it has landed
    static const fx16 velocitiesX[2];
    static const CollisionMgr::PointSensor defaultTopSensor;
    static const CollisionMgr::PointSensor defaultBottomSensor;
    static const CollisionMgr::PointSensor defaultSideSensor;
    static const CollisionMgr::LineSensorH droppedBottomSensor;
    static const AcConfig defaultAcConfig;
    static const ActorProfile profile;

private:
    void enableTileInteraction();                           // a rolling shell hits blocks and takes coins
    void disableTileInteraction();
    void layShell();                                        // the way it lies: on its back or its belly
    void leaveShell();
    void updateSensors();
};
CHECK_SIZEOF(BuzzyBeetle, 0x584);

inline bool isSet(const BuzzyBeetle::StateFunction& function) { return *(const u32*)&function != 0; }
