#pragma once

#include "Types.hpp"

// All games, and what the menus tell the next scenes about the chosen one.
namespace Minigame {

#define GAMES_PER_GENRE 9               // in the menu, in three rows; some places stay empty
#define GAME_COUNT 36                   // of each table

#define NO_RECORD 0xFF
#define SCORE_COUNT 5                   // of each game in the save

// What is saved of a game for one player.
enum RecordKind {
    RECORD_POINTS = 1,                  // the best scores, with a star
    RECORD_COINS = 2,                   // the coins that are left and the highest number so far
    RECORD_COUNT = 3,                   // the best scores, only a number
    RECORD_TIME = 5                     // the best times
};

// What the players can choose before a game: one of three.
enum Levels { LEVELS_NONE, LEVELS_DIFFICULTY, LEVELS_ROUNDS };

struct MultiplayerGame {
    u16 sceneID;
    s16 title;                          // messages
    s16 help;
    s16 icon;
    u8 levels;                          // Levels
};
CHECK_SIZEOF(MultiplayerGame, 0xA);

struct SingleGame {
    u16 sceneID;
    u8 unk2;
    u8 recordID;                        // for Save::readMGScore, or NO_RECORD
    s32 recordKind;
    s32 maxScore;                       // 0: none
    BOOL savesItself;                   // otherwise the common class of the games does it
    s32 defaultScores[SCORE_COUNT];     // in a new save
    s32 unk24;
    s16 title;                          // messages
    s16 help;
};
CHECK_SIZEOF(SingleGame, 0x2C);

extern MultiplayerGame multiplayerGames[GAME_COUNT];        // by genre, GAMES_PER_GENRE each; empty places have SCENE_VS_WANTED
extern SingleGame singleGames[GAME_COUNT];                  // the same; empty places have NO_RECORD
extern const u32 multiplayerGamesSize;                      // of the whole table

// Each genre's icons in the menus: their part of the map, and the file with their colors, two palettes for each icon.
extern const s32 genreMapY[4];
extern const u32 genreIconPalettes[4];
extern const s32 genreMapX[4];
extern const s32 gamesPerGenre[4];

s32 getRecordID(s32 index);             // of a SingleGame
void writeDefaultScores();              // of all games into the save

// ---------------------------------------------------------------- the chosen game

extern s16 gameTitle;                   // messages
extern s16 gameHelp;
extern s16 gameRecordID;                // or a multiplayer game's icon
extern s32 gameRecordKind;              // RecordKind
extern s32 multiplayerGameIndex;        // in the tables; -1: none yet
extern s32 singleGameIndex;
extern u16 multiplayerSceneID;
extern u8 multiplayerLevels;            // MultiplayerGame::levels
extern s32 gameLevel;                   // 0 to 2, for the games with levels
extern SingleGame singleGame;

extern s32 multiplayerTab;              // the genre that the menus show
extern s32 singlePlayerTab;

extern bool scoresChanged;              // the menu saves them
extern bool singlePlayerMenuOpen;       // the options over the menu for one player; nobody reads it

}
