// ov130
#include "Minigame/GameList.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

s16 gameHelp = -1;
s16 gameRecordID = -1;
s16 gameTitle = -1;
s32 multiplayerGameIndex = -1;
s32 singleGameIndex = -1;
u16 multiplayerSceneID;
u8 multiplayerLevels;
s32 gameRecordKind;
s32 gameLevel;
SingleGame singleGame;

s32 multiplayerTab;
s32 singlePlayerTab;
bool scoresChanged;
bool singlePlayerMenuOpen;

const u32 multiplayerGamesSize = sizeof(multiplayerGames);

const s32 genreMapY[4] = { 0, 0, 256, 256 };
const u32 genreIconPalettes[4] = {
    FILE_GAME_ICONS_ACTION_PALETTE, FILE_GAME_ICONS_PUZZLE_PALETTE, FILE_GAME_ICONS_TABLE_PALETTE,
    FILE_GAME_ICONS_ONE_ON_ONE_PALETTE
};
const s32 genreMapX[4] = { 0, 256, 0, 256 };
const s32 gamesPerGenre[4] = { 6, 6, 6, 8 };

MultiplayerGame multiplayerGames[GAME_COUNT] = {
    // Action
    { SCENE_VS_SNOWBALL_SLALOM, 0x0C, 0x28, 12, 0 },
    { SCENE_VS_LAKITU_LAUNCH, 0x11, 0x2D, 13, 0 },
    { SCENE_VS_RUN_BOB_OMB_RUN, 0x12, 0x2E, 14, 1 },
    { SCENE_VS_WHACK_A_MONTY, 0x13, 0x2F, 15, 1 },
    { SCENE_VS_BALLOON_RACING, 0x18, 0x34, 16, 1 },
    { SCENE_VS_SNOWBALL_SLAM, 0x1A, 0x36, 17, 0 },
    { SCENE_VS_SNOWBALL_SLAM, 0x1A, 0x36, 17, 0 },
    { SCENE_VS_SNOWBALL_SLAM, 0x1A, 0x36, 17, 0 },
    { SCENE_VS_SNOWBALL_SLAM, 0x1A, 0x36, 17, 0 },
    // Puzzle
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 1 },
    { SCENE_VS_WHICH_WIGGLER, 0x03, 0x1F, 1, 1 },
    { SCENE_VS_HIDE_AND_BOO_SEEK, 0x02, 0x1E, 2, 0 },
    { SCENE_VS_PUZZLE_PANEL, 0x10, 0x2C, 3, 0 },
    { SCENE_VS_LOVES_ME, 0x01, 0x1D, 4, 2 },
    { SCENE_VS_COINCENTRATION, 0x0B, 0x27, 5, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    // Table
    { SCENE_VS_SPEED, 0x0F, 0x2B, 6, 0 },
    { SCENE_VS_MEMORY_MATCH, 0x08, 0x24, 7, 0 },
    { SCENE_VS_PICTURE_POKER, 0x09, 0x25, 8, 2 },
    { SCENE_VS_LUIGIS_THRILLING_CARDS, 0x14, 0x30, 9, 2 },
    { SCENE_VS_LUIGI_JACK, 0x15, 0x31, 10, 2 },
    { SCENE_VS_BOB_OMB_REVERSE, 0x17, 0x33, 11, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 },
    // 1 On 1
    { SCENE_VS_MARIOS_SLIDES, 0x04, 0x20, 18, 1 },
    { SCENE_VS_BOB_OMB_SUDDEN_DEATH, 0x06, 0x22, 19, 0 },
    { SCENE_VS_JUMPING_BROTHERS, 0x05, 0x21, 20, 0 },
    { SCENE_VS_LAKITU_LAUNCH_1_ON_1, 0x19, 0x35, 21, 0 },
    { SCENE_VS_JUMPING_SUDDEN_DEATH, 0x16, 0x32, 22, 0 },
    { SCENE_VS_TRAMPOLINE_TIME, 0x07, 0x23, 23, 0 },
    { SCENE_VS_BOB_OMB_TRAMPOLINE, 0x0E, 0x2A, 24, 0 },
    { SCENE_VS_PAIR_A_GONE, 0x1B, 0x37, 25, 0 },
    { SCENE_VS_WANTED, 0x00, 0x1C, 0, 0 }
};

SingleGame singleGames[GAME_COUNT] = {
    // Action
    { SCENE_SNOWBALL_SLALOM, 0, 0, RECORD_TIME, 0, false, { 1200, 1200, 1200, 1200, 1200 }, 0, 0x44, 0x60 },
    { SCENE_LAKITU_LAUNCH, 1, 1, RECORD_COUNT, 9999, false, { 0 }, 0, 0x49, 0x65 },
    { SCENE_DANGER_BOB_OMB, 0, 2, RECORD_COUNT, 999999, false, { 0 }, 0, 0x4A, 0x66 },
    { SCENE_WHACK_A_MONTY, 0, 3, RECORD_COUNT, 9999, false, { 0 }, 0, 0x4B, 0x67 },
    { SCENE_BALLOON_RACING, 0, 4, RECORD_TIME, 0, false, { 1200, 1200, 1200, 1200, 1200 }, 0, 0x50, 0x6C },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    // Puzzle
    { SCENE_WANTED, 0, 5, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_WHICH_WIGGLER, 0, 6, RECORD_POINTS, 9999, false, { 0 }, 0, 0x3B, 0x57 },
    { SCENE_HIDE_AND_BOO_SEEK, 0, 7, RECORD_POINTS, 9999, false, { 0 }, 0, 0x3A, 0x56 },
    { SCENE_PUZZLE_PANEL, 0, 8, RECORD_POINTS, 9999, false, { 0 }, 0, 0x48, 0x64 },
    { SCENE_COINCENTRATION, 0, 9, RECORD_COUNT, 9999, false, { 0 }, 0, 0x43, 0x5F },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    // Table
    { SCENE_MEMORY_MATCH, 0, 10, RECORD_COINS, 9999, true, { 12 }, 0, 0x40, 0x5C },
    { SCENE_PICTURE_POKER, 0, 11, RECORD_COINS, 9999, true, { 10 }, 0, 0x41, 0x5D },
    { SCENE_PAIR_A_GONE, 0, 12, RECORD_COINS, 9999, true, { 10 }, 0, 0x53, 0x6F },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    // Variety
    { SCENE_MARIOS_SLIDES, 0, 13, RECORD_POINTS, 9999, false, { 0 }, 0, 0x3C, 0x58 },
    { SCENE_SORT_OR_SPLODE, 0, 14, RECORD_COUNT, 9999, false, { 0 }, 0, 0x3E, 0x5A },
    { SCENE_BOUNCE_AND_TROUNCE, 1, 15, RECORD_COUNT, 9999, false, { 0 }, 0, 0x3D, 0x59 },
    { SCENE_BOB_OMB_SQUAD, 0, 16, RECORD_COUNT, 999999, false, { 0 }, 0, 0x51, 0x6D },
    { SCENE_TRAMPOLINE_TIME, 0, 17, RECORD_COUNT, 9999, false, { 0 }, 0, 0x3F, 0x5B },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 },
    { SCENE_MARIOS_SLIDES, 0, NO_RECORD, RECORD_POINTS, 9999, false, { 0 }, 0, 0x38, 0x54 }
};

}
