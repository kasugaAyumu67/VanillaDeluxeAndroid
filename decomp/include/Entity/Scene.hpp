#pragma once

#include "Entity/Object.hpp"

enum SceneID {
    SCENE_BOOT = 0,
    SCENE_MULTIBOOT_CHILD = 1,
    SCENE_STAGE_SELECT = 2,         // the developers' menu
    SCENE_STAGE = 3,
    SCENE_TITLE = 4,
    SCENE_VS_MENU = 5,              // Mario vs. Luigi
    SCENE_VS_CONNECT = 6,
    SCENE_WORLD_MAP = 9,
    SCENE_VS_RESULT = 10,
    SCENE_FILE_CORRUPTED = 11,
    SCENE_ENDING = 12,
    SCENE_STAGE_INTRO = 13,         // before a stage
    SCENE_GAME_OVER = 14,
    SCENE_VS_INTRO = 15,            // before a course of it
    SCENE_SOUND_TEST = 0x10,        // the developers' too
    SCENE_KEY_CONFIG = 0x11,
    SCENE_MINIGAMES = 0x146,        // another program: the console starts again
    SCENE_NONE = 0x181              // no scene waits
};

// One part of the game, such as the title screen, the map or a stage. There is only ever one: the next one is made when
// the one before is gone, behind the fader.
class Scene : public Object {
public:
    u32 wifiIconOBJIndex;           // where the signal strength icon's graphics go
    u32 wifiIconOBJPalette;

    Scene();
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual bool preDestroy();
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual bool preRender();
    virtual void postRender(BaseReturnState state);
    virtual ~Scene();

    static void onGameInit();               // empty
    static void prepareFirstScene();
    static void disableVRAMBanks();
    static void switchScene(u16 sceneID, u32 settings);
    static void switchToFileCorruptedScene(u32 settings);
    static Object* tryChangeScene();        // makes the next scene once the last one is gone

    static bool isSceneActive;
    static u16 previousSceneID;
    static u16 nextSceneID;
    static u16 currentSceneID;
    static u32 nextSceneSettings;
    static bool softResetArmed;             // the buttons were let go since the last one
    static bool softResetEnabled;
    static bool softResetting;              // on the way to the title screen
};
CHECK_SIZEOF(Scene, 0x64);
