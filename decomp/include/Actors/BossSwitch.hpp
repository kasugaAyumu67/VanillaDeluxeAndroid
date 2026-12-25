#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Collider.hpp"

// Object 0x109: the switch behind Bowser. The bridge goes away piece by piece, then what comes after the fight begins.
class BossSwitch : public StageEntity {
public:
    enum ObjectID { BOSS_SWITCH_ID = 0x109 };

    enum Setting {
        SETTING_ON_FLOOR = 1            // the bridge is as high as the switch, not a tile below it
    };

    enum { BOSS_UNKNOWN = 0x3FFFF };    // the BossController isn't there yet

    enum Phase {                        // of bridgeState()
        PHASE_BRIDGE = 0,
        PHASE_WAITS_FOR_FALL = 1,
        PHASE_WAITS_FOR_POSE = 2,
        PHASE_PAUSE = 3,
        PHASE_OPENS_WALL = 4,
        PHASE_CAMERA_LEAVES = 5,
        PHASE_PLAYER_WALKS = 6,
        PHASE_PEACH_IS_NEAR = 7,
        PHASE_CAMERA_ARRIVES = 8,
        PHASE_WAITS_FOR_BOWSER_JR = 10,
        PHASE_DONE = 20,
        PHASE_COUNTS_TIME = 30,         // Bowser Jr.'s scene was seen before
        PHASE_FADES = 31,
        PHASE_WALL_IS_OPEN = 40,
        PHASE_FREES_PEACH = 50,
        PHASE_TELLS_PEACH = 51,
        PHASE_LAST_CASTLE_DONE = 52
    };

    enum { PICTURE_COUNT = 3 };

    typedef bool (BossSwitch::*StateFunction)(s32 arg);

    Collider collider;
    Vec3 bridgePosition;                // of the next piece that goes
    Vec3 wallPosition;                  // of the wall that opens
    s32 controllerSettings;             // the BossController's
    u32 zone;                           // from these; nothing reads it
    s32 boss;                           // BossController::Boss, too
    fx32 cameraGoalX;
    s32 phaseTimer;
    fx32 unk494;
    StateFunction state;
    s16 updateStep;                     // -1: the state ends
    s16 phase;                          // Phase
    u16 eventID;
    u16 unk4A6;                         // 0, or it can't be pressed
    u16 picture;                        // how far down it is; in bridgeState() the pieces of the bridge that are gone
    u16 timer;
    u16 wallTilesGone;
    u16 pressed;
    u8 onFloor;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~BossSwitch() {}
    virtual bool updateMain();

    static Object* construct();

    bool updateState();
    bool switchState(StateFunction next, s32 arg);
    bool bridgeState(s32 arg);
    bool pressedState(s32 arg);
    bool waitState(s32 arg);
    void breakCage();                   // four tiles at wallPosition
    bool breakWallTile(s32 tiles);      // true when that many are gone

    static void onTouchSide(StageActor& self, StageActor& other);
    static void onTouchBottom(StageActor& self, StageActor& other);
    static void onTouchTop(StageActor& self, StageActor& other);

    static const u16 pictures[PICTURE_COUNT];   // of Switch::pictures
    static const ActorProfile profile;

private:
    void prepareScene();
    void updateBridge();
    void openWall();
};
CHECK_SIZEOF(BossSwitch, 0x4B4);

inline bool isSet(const BossSwitch::StateFunction& function) { return *(const u32*)&function != 0; }
