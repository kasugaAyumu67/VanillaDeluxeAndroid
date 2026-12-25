#pragma once

#include "Actors/BossController.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Math/ArcFunction.hpp"

// The key a boss leaves, object 0x5D. It flies in an arc and bounces until the player takes it. Then it shows the way out:
// the wall behind it breaks and the camera goes on to Bowser Jr. and Peach.
class BossKey : public StageEntity3D {
public:
    typedef bool (BossKey::*StateFunction)();

    enum ObjectID { BOSS_KEY_ID = 0x5D };

    enum Setting {
        SETTING_ALONE = 1                   // there is no boss's room: it makes the place behind the screen itself
    };

    enum Phase {                            // of takenState(), nearly those of BossSwitch
        PHASE_WAITS_FOR_POSE = 0,
        PHASE_OPENS_WALL = 2,
        PHASE_CAMERA_LEAVES = 3,
        PHASE_PLAYER_WALKS = 4,
        PHASE_PEACH_IS_NEAR = 5,
        PHASE_CAMERA_ARRIVES = 6,
        PHASE_WAITS_FOR_BOWSER_JR = 7,
        PHASE_WAITS_FOR_WALK = 10,          // Bowser Jr.'s scene was seen before
        PHASE_SIGN_TURNS = 11,
        PHASE_LEAVES = 12,
        PHASE_DONE = 20,
        PHASE_COUNTS_TIME = 30,
        PHASE_FADES = 31,
        PHASE_WALL_IS_OPEN = 40,
        PHASE_NO_WALL = 41
    };

    enum FlyingStep {                       // updateStep of flyingState()
        FLYING_STARTS,
        FLYING_ARC,
        FLYING_BOUNCES
    };

    enum { TARGET_COUNT = 8 };

    const StateFunction* updateFunction;
    u32 controllerGUID;
    Vec3 landedPosition;                    // nothing reads it
    Vec3 wallPosition;                      // of the next tile that breaks
    Vec3 target;
    ArcFunction arc;
    s32 timer;
    u32 unk508;
    fx32 cameraGoalX;
    u32 controllerSettings;
    u32 zoneID;
    u32 boss;                               // BossController::Boss
    u32 unk51C;
    u32 ringEmitterIDs[2];
    u32 trailEmitterID;
    u32 unk52C;
    u16 phase;                              // Phase
    u16 wallTilesGone;
    u8 unk534;
    s8 updateStep;                          // -1: the state ends
    u8 isVisible;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~BossKey() {}
    virtual bool updateMain();
    virtual void thrown();
    virtual void thrownStop();
    virtual void onBlockHit();

    void followPlayer();                    // in its hands, once it has it
    bool stillState();                      // not used
    bool takenState();
    bool breakWallTile(s32 tiles);          // true when that many are gone
    bool flyingState();
    void updateTrail();
    void updateRing();
    bool checkTaken();
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig acConfig;
    static const VecFx32 targets[TARGET_COUNT];             // where it lands, by boss; only without a BossRoomMarker
    static const StateFunction sFlying;
    static const StateFunction sTaken;
    static const StateFunction sStill;
    static const ActorProfile profile;

private:
    void prepareRoom();
    void clearMegaGoomba();                 // and the mushrooms of its room
    void updateScene();
};
CHECK_SIZEOF(BossKey, 0x538);
