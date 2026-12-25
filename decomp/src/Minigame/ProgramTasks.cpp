// ov130
#include "Minigame/GameList.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"

namespace Minigame {

#define MOUNT_TIMEOUT 10

s32 unk021395FC;                        // only ever cleared
bool menuMusicPlaying;

u32 isStartPressed(s32 console)
{
    return Input::consoleKeys[console].pressed & PAD_BUTTON_START;
}

void loadMenuSounds(void*)
{
    Sound::loadGroup(Sound::GROUP_CHILD_SECOND);
}

s32 scheduleArchiveMount()
{
    return Net::scheduleTask(mountArchives, NULL, MOUNT_TIMEOUT, Net::FAST_TRANSFER_ORDERED);
}

void mountArchives(void*)
{
    u16 mounted = mountedArchiveScene;
    u16 wanted = archiveScene;
    const GameProfile* profile = NULL;
    if (mounted != wanted) {
        profile = getGameProfile(wanted);
        if (mounted == SCENE_NONE)
            FS::Archive::mountList(profile->archives, false, NULL);
        else
            FS::Archive::unmountAndMountLists(profile->archives, getGameProfile(mounted)->archives, true, NULL);
        mountedArchiveScene = wanted;
    }
    if (Wifi::isMultiBootChild() && profile != NULL)
        loadMusicGroup(profile->musicID);
}

void loadMusicGroup(s32 musicID)
{
    s32 group;
    switch (musicID) {
    case Sound::BGM_MINICOIN:
        group = Sound::GROUP_CHILD_BGM_COIN;
        break;
    case Sound::BGM_CASINO:
        group = Sound::GROUP_CHILD_BGM_CASINO;
        break;
    case Sound::BGM_MINIVOCAL:
        group = Sound::GROUP_CHILD_BGM_VOCAL;
        break;
    case Sound::BGM_MINIMUTEKI:
        group = Sound::GROUP_CHILD_BGM_MUTEKI;
        break;
    case Sound::BGM_PANEL:
        group = Sound::GROUP_CHILD_BGM_PANEL;
        break;
    case Sound::BGM_BOMB:
        group = Sound::GROUP_CHILD_BGM_BOMB;
        break;
    case Sound::BGM_CASINOM3:
        group = Sound::GROUP_CHILD_BGM_CASINOM3;
        break;
    case Sound::BGM_MINISNOW2:
        group = Sound::GROUP_CHILD_BGM_MINISNOW2;
        break;
    case Sound::BGM_MINIMERRY:
        group = Sound::GROUP_CHILD_BGM_MINIMERRY;
        break;
    case Sound::BGM_MINIPUKKUN:
        group = Sound::GROUP_CHILD_BGM_MINIPUKKUN;
        break;
    case Sound::BGM_MINIHANA:
        group = Sound::GROUP_CHILD_BGM_MINIHANA;
        break;
    case Sound::BGM_VS_REVERSI:
        group = Sound::GROUP_CHILD_BGM_VS_REVERSI;
        break;
    case Sound::BGM_VS_CASTLE:
        group = Sound::GROUP_CHILD_BGM_VS_CASTLE;
        break;
    default:
        return;
    }
    Sound::loadGroup(group);
}

bool leaveMultiplayer()
{
    if (Net::isConnected())
        Net::stopConnection();
    if (Wifi::isMultiBootChild())
        return false;
    unload();
    Scene::switchScene(SCENE_FIRST, 0, 0);
    return true;
}

void unload()
{
    unk021395FC = 0;
    multiplayerTab = 0;
    multiplayerGameIndex = -1;
    FS::Archive::unmountAll();
    Sound::stopMusic(0);
    Sound::restartOutputEffect();
    Sound::clearUnused();
    setPlayMode(PLAY_NONE);
    menuMusicPlaying = false;
}

}
