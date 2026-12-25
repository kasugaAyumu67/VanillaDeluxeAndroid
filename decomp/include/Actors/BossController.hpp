#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Graphics/Animation.hpp"

class Peach;

// Bowser Jr. in the scenes before and after a boss, object 0x72. When the player comes near he closes the room behind it,
// laughs and leaves, the walls grow and the fight begins. After it he waits behind the way out and carries Peach off.
class BossController : public StageEntity3DAnm {
public:
    typedef bool (BossController::*StateFunction)();

    enum ObjectID { BOSS_CONTROLLER_ID = 0x72 };

    enum Boss {
        MUMMIPOKEY,
        LAKITHUNDER,
        PETEY_PIRANHA,
        MEGA_GOOMBA,
        CHEEPSKIPPER,
        MONTY_TANK,
        BOWSER,
        DRY_BOWSER,
        LAST_CASTLE,
        BOSS_COUNT
    };

    enum Setting {
        SETTING_BOSS_MASK = 0xF,            // Boss
        SETTING_WIN_SCENE = 0x10,           // the fight is over already
        SETTING_ZONE_SHIFT = 20             // the zone the camera stays in
    };

    enum ModelAnimation {
        ANIMATION_WAIT,
        ANIMATION_LAUGH,
        ANIMATION_SCENE_WAIT,
        ANIMATION_JUMP_START,
        ANIMATION_JUMP_UP,
        ANIMATION_JUMP_DOWN,
        ANIMATION_LAND,
        ANIMATION_SURPRISE,
        ANIMATION_BARK,
        ANIMATION_CROUCH,
        ANIMATION_CARRY                     // he runs with Peach
    };

    enum BattlePhase {                      // phase in battleState()
        BATTLE_BEGINS,
        BATTLE_WALLS_GROW,
        BATTLE_PAUSE,
        BATTLE_STARTED
    };

    enum WinPhase {                         // and in winCutsceneState()
        WIN_WAITS_FOR_PLAYER = 0,
        WIN_WAITS_TO_BE_SEEN = 1,
        WIN_BARKS = 2,
        WIN_TURNS = 4,
        WIN_STARTS_RUNNING = 5,
        WIN_RUNS = 6,
        WIN_IS_GONE = 7,
        WIN_SURPRISED = 20,
        WIN_WAITS_FOR_ZOOM = 21,
        WIN_PAUSE = 22,
        WIN_SKIPPED = 40,                   // the scene was seen before: only the time passes
        WIN_DONE = 41
    };

    enum LeavingStep {                      // cutsceneStep
        LEAVING_CROUCHES,
        LEAVING_RISES,
        LEAVING_FALLS,
        LEAVING_LANDED                      // on Petey Piranha
    };

    Animation visibilityAnimation;
    Peach* peach;
    u32 peachGUID;
    u8 unk4E4[16];
    const StateFunction* updateFunction;
    Vec3 wallPosition;                      // of the right wall's next tile
    u8 unk508[12];
    fx32 zoneX;
    fx32 animationFrame;                    // of visibilityAnimation
    fx32 spawnY;
    u32 zoneID;
    u32 boss;                               // Boss
    u32 isWinScene;
    u16 timer;
    u16 wallTiles;
    u8 unk530[2];
    u16 phase;
    u16 unk534;
    u16 laughTimer;
    u16 skipsScene;                         // it was seen before
    s8 updateStep;                          // -1: the state ends
    s8 leavingStep;
    u8 unk53C;
    bool peachSpawned;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BossController();
    virtual bool updateMain();
    virtual void onFireballHit();
    virtual void postRender3D();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool winCutsceneState();
    bool battleState();
    bool commonBossCutsceneState();         // he jumps out of the picture
    bool peteyPiranhaCutsceneState();       // he jumps on him first
    bool startBossCutsceneState();
    bool preBossCutsceneState();
    bool battleSetupState();
    bool setupState();                      // until the player is there

    void createLakithunderLeftWall();
    void createBowserWalls(u16 count);
    void createLeftWall(u32 count, const Vec3& place, bool effects);        // these make one tile, count is for the last one
    void createRightWall(u32 count, bool effects);
    void bindCameraToZone();

    static bool loadResources();
    static Object* construct();

    static u32 getBoss(u32 settings) { return settings & SETTING_BOSS_MASK; }
    static u8 getZone(u32 settings) { return settings >> SETTING_ZONE_SHIFT; }

    static const u32 resourcesHeapSize[2];  // by isWinScene
    static const CollisionMgr::PointSensor bottomSensor;
    static const s32 triggerDistances[BOSS_COUNT];          // how near the player has to be, in pixels
    static const StateFunction sSetup;
    static const StateFunction sBattleSetup;
    static const StateFunction sWinCutscene;
    static const StateFunction sBattle;
    static const StateFunction sCommonBossCutscene;
    static const StateFunction sPeteyPiranhaCutscene;
    static const StateFunction sStartBossCutscene;
    static const StateFunction sPreBossCutscene;
    static const ActorProfile profile;

private:
    void spawnPeach(const Vec3& place);
    void wakeBoss() { setTimedEvent(events.first - 1, 0, true, false, false); }
    bool isOnGround() { return collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING; }
    void playAnimation(u32 id) { model.init(id, FrameCtrl::ONCE, FX32(0.5), 0); }
    Vec3 getLeftWallPosition(fx32 distance) const;
    void raiseWall(u32 count);
};
CHECK_SIZEOF(BossController, 0x540);
