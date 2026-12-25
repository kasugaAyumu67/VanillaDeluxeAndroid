#pragma once

#include "Entity/Object.hpp"
#include "Minigame/Fader.hpp"

namespace Minigame {

enum SceneID {
    SCENE_RESET = 0,                    // back to the title screen of the game
    SCENE_BOOT = 0x146,
    SCENE_MULTIBOOT_CHILD = 0x147,
    SCENE_FIRST = 0x148,                // Vs. Battle or 1 Player
    SCENE_DEBUG_MENU = 0x149,           // SCENE_FIRST for the developers
    SCENE_MULTIPLAYER_MENU = 0x14A,     // Shuffle or Free Play
    SCENE_SHUFFLE_SETTINGS = 0x14B,     // the genre and the number of rounds
    SCENE_SHUFFLE = 0x14C,              // picks the next game
    SCENE_GROUP_MENU = 0x14D,           // Create Group or Join Group
    SCENE_LOBBY = 0x14E,                // where the players gather
    SCENE_RESULTS = 0x14F,              // after each game against each other
    SCENE_FREE_PLAY = 0x150,            // the choice of a game
    SCENE_GAME_INTRO = 0x151,           // what a game is about, before it starts
    SCENE_TEST_MENU = 0x152,
    SCENE_SINGLE_PLAYER_MENU = 0x153,   // the choice of a game

    // Games for one player, then those for several.
    SCENE_MEMORY_MATCH = 0x154,
    SCENE_WANTED = 0x155,
    SCENE_BOB_OMB_SQUAD = 0x156,
    SCENE_LAKITU_LAUNCH = 0x157,
    SCENE_SORT_OR_SPLODE = 0x158,
    SCENE_MARIOS_SLIDES = 0x159,
    SCENE_BOUNCE_AND_TROUNCE = 0x15A,
    SCENE_SNOWBALL_SLALOM = 0x15B,
    SCENE_COINCENTRATION = 0x15C,
    SCENE_PICTURE_POKER = 0x15D,
    SCENE_PUZZLE_PANEL = 0x15E,
    SCENE_PAIR_A_GONE = 0x15F,
    SCENE_TRAMPOLINE_TIME = 0x160,
    SCENE_WHICH_WIGGLER = 0x161,
    SCENE_HIDE_AND_BOO_SEEK = 0x162,
    SCENE_BALLOON_RACING = 0x163,
    SCENE_WHACK_A_MONTY = 0x164,
    SCENE_DANGER_BOB_OMB = 0x165,

    SCENE_VS_WHICH_WIGGLER = 0x166,
    SCENE_VS_JUMPING_SUDDEN_DEATH = 0x167,
    SCENE_VS_JUMPING_BROTHERS = 0x168,
    SCENE_VS_SNOWBALL_SLALOM = 0x169,
    SCENE_VS_MARIOS_SLIDES = 0x16A,
    SCENE_VS_MARIOS_SLIDES_2 = 0x16B,   // the same game
    SCENE_VS_LOVES_ME = 0x16C,
    SCENE_VS_COINCENTRATION = 0x16D,
    SCENE_VS_MEMORY_MATCH = 0x16E,
    SCENE_VS_BOB_OMB_SUDDEN_DEATH = 0x16F,
    SCENE_VS_BOB_OMB_TRAMPOLINE = 0x170,
    SCENE_VS_LAKITU_LAUNCH_1_ON_1 = 0x171,
    SCENE_VS_LAKITU_LAUNCH = 0x172,
    SCENE_VS_HIDE_AND_BOO_SEEK = 0x173,
    SCENE_VS_PICTURE_POKER = 0x174,
    SCENE_VS_SPEED = 0x175,
    SCENE_VS_LUIGI_JACK = 0x176,
    SCENE_VS_PUZZLE_PANEL = 0x177,
    SCENE_VS_TRAMPOLINE_TIME = 0x178,
    SCENE_VS_WHACK_A_MONTY = 0x179,
    SCENE_VS_RUN_BOB_OMB_RUN = 0x17A,
    SCENE_VS_LUIGIS_THRILLING_CARDS = 0x17B,
    SCENE_VS_BOB_OMB_REVERSE = 0x17C,
    SCENE_VS_BALLOON_RACING = 0x17D,
    SCENE_VS_SNOWBALL_SLAM = 0x17E,
    SCENE_VS_PAIR_A_GONE = 0x17F,
    SCENE_VS_WANTED = 0x180,
    SCENE_NONE = 0x181
};

// A menu or a game. As in the main program there is only ever one.
class Scene : public Object {
public:
    u32 wifiIconOBJIndex;               // where the signal strength icon's graphics go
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

    bool preCreateScene();              // all but the display

    static void prepareFirstScene();
    static Object* tryChangeScene();    // makes the next scene once the last one is gone
    static bool setNextScene(s32 sceneID, u32 settings);        // false: it was that one already
    static void switchScene(s32 sceneID, u32 settings, u16 fadeColor);      // ColorFader::color
    static void setFader(FaderBase* fader);     // goes on where the last one is
    static void setDefaultFader();

    static void resetDisplay();
    static void disableVRAMBanks();
    static void initGraphics();

    static bool isSceneActive;
    static u16 nextSceneID;
    static u32 nextSceneSettings;
    static Scene* currentScene;
    static FaderBase* currentFader;
    static ColorFader defaultFader;
    static BlackFader softResetFader;
};
CHECK_SIZEOF(Scene, 0x64);

}
