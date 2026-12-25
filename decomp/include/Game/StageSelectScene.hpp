#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"

// The developers' menu: object 2, SCENE_STAGE_SELECT. One page chooses a stage and what the players are like, the other
// any scene. What drew it is gone, and so is the call of its pages: onUpdate() does nothing.
class StageSelectScene : public Scene {
public:
    typedef void (StageSelectScene::*PageFunction)();

    enum Page {
        PAGE_STAGE,
        PAGE_SCENE,
        PAGE_COUNT
    };

    enum Row {                              // of the page for stages
        ROW_GROUP,
        ROW_STAGE,
        ROW_ACT,
        ROW_ENTRANCE,
        ROW_LOAD_FLAGS,
        ROW_PLAYERS,
        ROW_POWERUP,
        ROW_HOLD_KEY_MODE,
        ROW_UNK210,
        ROW_MUSIC,
        ROW_CONTROLS,
        ROW_LIVES,
        ROW_CHALLENGE_MODE,
        ROW_UNK224,
        ROW_UNK228,
        ROW_MAP_ACTOR,
        ROW_COUNT
    };

    enum Entrance {                         // instead of an entrance's number
        ENTRANCE_CHECKPOINT = -2,
        ENTRANCE_DEFAULT
    };

    enum Players {
        PLAYERS_DEFAULT,
        PLAYERS_MARIO,
        PLAYERS_LUIGI,
        PLAYERS_BOTH,
        PLAYERS_COUNT
    };

    enum MapActor {                         // which one of the world map brought the player here
        MAP_ACTOR_NONE,
        MAP_ACTOR_HAMMER_BRO,
        MAP_ACTOR_FLYING_BLOCK,
        MAP_ACTOR_COUNT
    };

    enum { AREA_MAX = 372, VISIBLE_ROWS = 10 };

    struct SceneEntry {
        const char* name;
        u16 startSceneID;                   // by Start
        u16 sceneID;                        // by A
        u32 settings;
    };
    enum { SCENE_ENTRY_COUNT = 14, SCENE_COLUMNS = 5, SCENE_ROWS = 3 };

    u8 entranceCounts[AREA_MAX];            // by area
    s32 page;                               // Page
    s32 stageGroup;
    s32 stageID;
    s32 actID;
    s32 entrance;                           // or Entrance
    s32 loadFlags;                          // of loadFlagSets
    s32 startsByTouch;
    s32 row;                                // Row
    s32 firstRow;                           // on the screen
    s32 sceneEntry;
    u32 unk200;
    s32 firstSceneRow;
    u32 unk208;
    s32 controls;                           // OptionSave::Controls
    s32 unk210;
    s32 music;                              // SND::Internal::musicOverride
    s32 lives;                              // 0: as usual
    s32 holdKeyMode;                        // Game::HoldKeyMode
    s32 challengeMode;
    s32 unk224;
    s32 unk228;
    s32 mapActor;                           // MapActor

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~StageSelectScene() {}

    void updateScenePage();
    void updateStagePage();

    static Object* construct();

    static s32 powerup;                     // PowerupState
    static s32 players;                     // Players
    static const PageFunction pageFunctions[PAGE_COUNT];
    static const u8 loadFlagSets[3];        // Game::LoadFlag
    static const SceneEntry sceneEntries[SCENE_ENTRY_COUNT];
    static const u8 playerMasks[PLAYERS_COUNT - 1];             // by Players, without the first
    static const u8 playerCharacters[PLAYERS_COUNT - 1][2];
    static const ObjectProfile profile;

private:
    u8 getEntranceCount() const;
    void limitStage();
    void limitAct();
    void limitEntrance();
    void updateGroup();
    void moveStage(s32 step);
    void updateStage();
    void updateAct();
    void updateEntrance();
    void updateMusic();
    void updateLives();
    void updateRow();
    void startStage();
};
CHECK_SIZEOF(StageSelectScene, 0x230);
