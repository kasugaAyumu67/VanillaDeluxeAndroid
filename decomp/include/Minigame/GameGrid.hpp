#pragma once

#include "Game/Game.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/Multiplayer.hpp"

// The tabs of the genres and the rows of games, in Free Play and for one player.
namespace Minigame {

#define TAB_RIGHT 80
#define TAB_TOP(genre) ((genre) * 48 + 2)
#define TAB_BOTTOM(genre) ((genre) * 48 + 46)
#define TAB_FRAMES 30                   // the stylus has to stay so long

#define GRID_LEFT 88
#define GRID_TOP 24
#define GRID_CELL 56                    // from one to the next
#define GRID_ICON 48

#define GRID_MAP_WIDTH 256
#define ICON_PALETTE 7                  // the first one

// The file with the colors of the icons on the shown tab.
inline u8* loadIconColors(s32 tab)
{
    void* file;
    switch (tab) {
    case GENRE_ACTION:
        file = FS::loadExtFile(FILE_GAME_ICONS_ACTION_PALETTE);
        break;
    case GENRE_PUZZLE:
        file = FS::loadExtFile(FILE_GAME_ICONS_PUZZLE_PALETTE);
        break;
    case GENRE_TABLE:
        file = FS::loadExtFile(FILE_GAME_ICONS_TABLE_PALETTE);
        break;
    case GENRE_ONE_ON_ONE:
    default:
        file = FS::loadExtFile(FILE_GAME_ICONS_ONE_ON_ONE_PALETTE);
        break;
    }
    Game::flushDataCache(file, PALETTE_SIZE);
    return (u8*)file;
}

}
