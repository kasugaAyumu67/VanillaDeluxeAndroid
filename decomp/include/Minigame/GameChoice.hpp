#pragma once

#include "Minigame/GameList.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Program.hpp"

namespace Minigame {

// Tells the next scenes about the chosen game, and starts to load its archives.
inline void chooseMultiplayerGame(s32 index)
{
    multiplayerGameIndex = index;
    archiveScene = multiplayerGames[index].sceneID;
    scheduleArchiveMount();
    const MultiplayerGame& game = multiplayerGames[multiplayerGameIndex];
    multiplayerSceneID = game.sceneID;
    gameTitle = game.title;
    gameHelp = game.help;
    gameRecordID = game.icon;
    multiplayerLevels = game.levels;
}

}
