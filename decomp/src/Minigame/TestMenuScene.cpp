// ov130
#include "Minigame/TestMenuScene.hpp"
#include "Game/Game.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define FIRST_HELP 28                           // message of the first game in the tables

TestMenuScene::~TestMenuScene()
{
}

s32 TestMenuScene::onDestroy()
{
    if (!isPuzzleObject(nextSceneID) && nextSceneID != SCENE_GAME_INTRO) {
        Sound::clearUnused();
        FS::Archive::unloadMinigameArchives();
    }
    return 1;
}

s32 TestMenuScene::onCreate()
{
    visiblePlanes |= GX_PLANE_OBJ;
    noSubScreenWindows = false;
    if (shapeFadeStarted)
        setFader(&shapeFader);
    shapeFadeStarted = false;
    Game::setFrameLength(1);
    return 1;
}

extern const u16 testMenuScenes[TestMenuScene::ITEM_COUNT] = {
    SCENE_VS_WHICH_WIGGLER,
    SCENE_VS_SNOWBALL_SLALOM,
    SCENE_VS_WANTED,
    SCENE_VS_COINCENTRATION,
    SCENE_VS_MEMORY_MATCH,
    SCENE_VS_BOB_OMB_SUDDEN_DEATH,
    SCENE_VS_LAKITU_LAUNCH_1_ON_1,
    SCENE_VS_LAKITU_LAUNCH,
    SCENE_VS_JUMPING_SUDDEN_DEATH,
    SCENE_VS_JUMPING_BROTHERS,
    SCENE_VS_MARIOS_SLIDES,
    SCENE_VS_LOVES_ME,
    SCENE_VS_BOB_OMB_TRAMPOLINE,
    SCENE_VS_SPEED,
    SCENE_VS_PICTURE_POKER,
    SCENE_VS_HIDE_AND_BOO_SEEK,
    SCENE_VS_LUIGI_JACK,
    SCENE_VS_PUZZLE_PANEL,
    SCENE_VS_TRAMPOLINE_TIME,
    SCENE_VS_WHACK_A_MONTY,
    SCENE_VS_RUN_BOB_OMB_RUN,
    SCENE_VS_LUIGIS_THRILLING_CARDS,
    SCENE_VS_BOB_OMB_REVERSE,
    SCENE_VS_BALLOON_RACING,
    SCENE_VS_SNOWBALL_SLAM,
    SCENE_VS_PAIR_A_GONE,
    SCENE_FIRST
};

void TestMenuScene::select(s32 index)
{
    u16 sceneID = testMenuScenes[index];
    if (Net::isConnected()) {
        if (sceneID == SCENE_FIRST || sceneID == SCENE_LOBBY)
            return;
    }
    if (sceneID == SCENE_FIRST || sceneID == SCENE_LOBBY) {
        setDefaultFader();
        switchScene(sceneID, 0, 0);
    } else {
        setFader(&shapeFader);
        shapeFader.setShape(ShapeFader::STAR);
        archiveScene = testMenuScenes[index];
        shapeFadeStarted = true;
        gameHelp = FIRST_HELP;
        gameTitle = 0;
        multiplayerGameIndex = 0;
        switchScene(SCENE_GAME_INTRO, 0, 0);
        for (u32 i = 0; i < multiplayerGamesSize / sizeof(MultiplayerGame); i++) {
            const MultiplayerGame& game = multiplayerGames[i];
            if (sceneID == game.sceneID) {
                gameTitle = game.title;
                gameHelp = game.help;
                gameRecordID = game.icon;
                multiplayerLevels = game.levels;
                break;
            }
        }
    }
    enabled = false;
}

extern const char* const testMenuItems[TestMenuScene::ITEM_COUNT] = {
    "HANACHAN",
    "SNOWBALL",
    "LUIGI",
    "COIN",
    "MEMORY",
    "BOMROOM",
    "PACHINKO",
    "TAMAIRE",
    "JUMP",
    "JUMP2",
    "AMIDA",
    "FLOWER",
    "BOMTHROW",
    "SPEED",
    "CARD",
    "TERESA",
    "BLACKJACK",
    "PANEL",
    "TRAMPOLINE2",
    "MOGURA",
    "TAMAYOKE",
    "INDIPORKER",
    "RIVERSI",
    "BALLOON",
    "SNOWWAR",
    "MCARLO",
    "TITLE"
};

const char* TestMenuScene::getItemName(s32 index)
{
    return testMenuItems[index];
}

void TestMenuScene::initItems()
{
    itemCount = ITEM_COUNT;
}

ObjectProfile testMenuSceneProfile = { createTestMenuScene, SCENE_TEST_MENU, SCENE_TEST_MENU };

Object* createTestMenuScene()
{
    return new TestMenuScene;
}

}
