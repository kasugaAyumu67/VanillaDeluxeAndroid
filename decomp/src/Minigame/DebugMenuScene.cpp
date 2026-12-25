// ov130
#include "Minigame/MainMenuScene.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"

namespace Minigame {

const char* debugMenuItems[DebugMenuScene::ITEM_COUNT] = {
    "1P MODE",
    "MULTIBOOT VS MENU MODE",
    "ROM VS MENU MODE - PARENT",
    "ROM VS CHILD",
    "ROM VS FAKE CHILD"
};

DebugMenuScene::~DebugMenuScene()
{
}

// The lobby's setting is LobbyScene::Mode.
void DebugMenuScene::select(s32 index)
{
    switch (index) {
    case SINGLE_PLAYER_MODE:
        setPlayMode(PLAY_SINGLE);
        switchScene(SCENE_SINGLE_PLAYER_MENU, 0, 0);
        break;
    case MULTIBOOT_PARENT:
        lobbyScene = SCENE_MULTIPLAYER_MENU;
        switchScene(SCENE_LOBBY, 0, 0);
        setPlayMode(PLAY_MULTIPLAYER);
        break;
    case PARENT:
        lobbyScene = SCENE_MULTIPLAYER_MENU;
        switchScene(SCENE_LOBBY, 1, 0);
        setPlayMode(PLAY_MULTIPLAYER);
        break;
    case CHILD:
        lobbyScene = SCENE_MULTIPLAYER_MENU;
        switchScene(SCENE_LOBBY, 2, 0);
        setPlayMode(PLAY_MULTIPLAYER);
        break;
    case FAKE_CHILD:
        lobbyScene = SCENE_TEST_MENU;
        switchScene(SCENE_LOBBY, 3, 0);
        setPlayMode(PLAY_MULTIPLAYER);
        break;
    }
    enabled = false;
}

const char* DebugMenuScene::getItemName(s32 index)
{
    return debugMenuItems[index];
}

void DebugMenuScene::initItems()
{
    itemCount = ITEM_COUNT;
}

Object* createDebugMenuScene()
{
    return new DebugMenuScene;
}

ObjectProfile debugMenuSceneProfile = { createDebugMenuScene, SCENE_DEBUG_MENU, SCENE_DEBUG_MENU };

}
