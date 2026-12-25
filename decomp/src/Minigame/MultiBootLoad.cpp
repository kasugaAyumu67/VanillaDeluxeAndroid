#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define OVERLAY_GAMES 127
#define OVERLAY_MENUS 129
#define SOUND_GROUP_MENU 4

void loadMultiBootOverlays(void*)
{
    if (!FS::Archive::loadMinigameArchives())
        return;
    FS::Overlay::load(OVERLAY_GAMES);
    FS::Overlay::load(OVERLAY_MENUS);
    Sound::loadGroup(SOUND_GROUP_MENU, false);
}

Object* createMultiBootScene()
{
    return new MultiBootScene;
}

ObjectProfile multiBootSceneProfile = { createMultiBootScene, SCENE_MULTIBOOT_CHILD, SCENE_MULTIBOOT_CHILD };

}
