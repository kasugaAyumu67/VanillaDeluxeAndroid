#pragma once

#include "Nitro/Gx.hpp"

// The pictures of the menus' sprites, which are always loaded: numbers, buttons, words. Their tiles are FILE_MENU_TILES.
namespace Minigame {

#define MENU_SPRITE_COUNT 230

extern GXOamAttr* const menuSprites[MENU_SPRITE_COUNT];     // see Picture.hpp

// PAIR: the button and, with the next number, the pressed button. DISABLED: grayed out, a pair too.
enum MenuSprite {
    MENU_PLAYER_PLATES = 0x00,              // 4: the frame around a player's face and name
    MENU_SMALL_DIGITS = 0x04,               // 10 each
    MENU_LARGE_DIGITS = 0x0E,
    MENU_SMALL_YELLOW_DIGITS = 0x18,
    MENU_LARGE_YELLOW_DIGITS = 0x22,
    MENU_MINUTES = 0x2C,                    // '
    MENU_SECONDS = 0x2D,                    // "
    MENU_TIMES = 0x2E,                      // x
    MENU_PLUS = 0x2F,
    MENU_TOUCH = 0x30,                      // 2: a console with a stylus
    MENU_ROUND = 0x32,                      // "Round" and a slash
    MENU_SMALL_STAR = 0x33,
    MENU_STAR = 0x34,
    MENU_RANKS = 0x35,                      // 4: 1st, 2nd...
    MENU_RESULTS = 0x39,
    MENU_TOTAL_POINTS = 0x3A,
    MENU_FINAL_RESULTS = 0x3B,
    MENU_COIN = 0x3C,
    MENU_TITLE_SETTINGS = 0x3D,
    MENU_TITLE_SOUND = 0x3E,
    MENU_PLAYER_TAGS = 0x3F,                // 4: P1, P2...
    MENU_SELECTION = 0x43,                  // 3: a frame

    MENU_BACK = 0x46,                       // PAIR from here to 0x95
    MENU_LEFT = 0x48,
    MENU_RIGHT = 0x4A,
    MENU_ACTION = 0x4C,
    MENU_PUZZLE = 0x4E,
    MENU_TABLE = 0x50,
    MENU_ONE_ON_ONE = 0x52,
    MENU_RANDOM = 0x54,
    MENU_TAB_ACTION = 0x56,                 // these: not selected and selected
    MENU_TAB_PUZZLE = 0x58,
    MENU_TAB_TABLE = 0x5A,
    MENU_TAB_ONE_ON_ONE = 0x5C,
    MENU_TAB_VARIETY = 0x5E,
    MENU_EASY = 0x60,
    MENU_NORMAL = 0x62,
    MENU_DIFFICULT = 0x64,
    MENU_3_ROUNDS = 0x66,
    MENU_5_ROUNDS = 0x68,
    MENU_7_ROUNDS = 0x6A,
    MENU_CONTINUE = 0x6C,
    MENU_QUIT = 0x6E,
    MENU_SETTINGS = 0x70,
    MENU_HEADPHONES = 0x72,
    MENU_STEREO = 0x74,
    MENU_SURROUND = 0x76,
    MENU_OK = 0x78,
    MENU_VS_BATTLE = 0x7A,
    MENU_1_PLAYER = 0x7C,
    MENU_CREATE_GROUP = 0x7E,
    MENU_JOIN_GROUP = 0x80,
    MENU_SHUFFLE = 0x82,
    MENU_FREE_PLAY = 0x84,
    MENU_START_GAME = 0x86,
    MENU_START = 0x88,
    MENU_TRY_AGAIN = 0x8A,
    MENU_CHANGE_GAME = 0x8C,
    MENU_NAME_BOXES = 0x8E,                 // 4 pairs: to choose a player by the name

    MENU_START_OPTIONS = 0x96,              // "START Options"
    MENU_FINAL_ROUND = 0x97,
    MENU_LARGE_RANKS = 0x98,                // 4
    MENU_ONE_ON_ONE_GRAY = 0x9C,

    MENU_BACK_DISABLED = 0x9D,              // DISABLED from here to 0xCA
    MENU_ACTION_DISABLED = 0x9F,
    MENU_PUZZLE_DISABLED = 0xA1,
    MENU_TABLE_DISABLED = 0xA3,
    MENU_ONE_ON_ONE_DISABLED = 0xA5,
    MENU_RANDOM_DISABLED = 0xA7,
    MENU_TABS_DISABLED = 0xA9,              // 4 single ones: Action, Puzzle, Table, 1 On 1
    MENU_EASY_DISABLED = 0xAD,
    MENU_NORMAL_DISABLED = 0xAF,
    MENU_DIFFICULT_DISABLED = 0xB1,
    MENU_3_ROUNDS_DISABLED = 0xB3,
    MENU_5_ROUNDS_DISABLED = 0xB5,
    MENU_7_ROUNDS_DISABLED = 0xB7,
    MENU_CONTINUE_DISABLED = 0xB9,
    MENU_QUIT_DISABLED = 0xBB,
    MENU_SETTINGS_DISABLED = 0xBD,
    MENU_SHUFFLE_DISABLED = 0xBF,
    MENU_FREE_PLAY_DISABLED = 0xC1,
    MENU_START_GAME_DISABLED = 0xC3,
    MENU_START_DISABLED = 0xC5,
    MENU_TRY_AGAIN_DISABLED = 0xC7,
    MENU_CHANGE_GAME_DISABLED = 0xC9,

    MENU_YES = 0xCB,                        // PAIR
    MENU_NO = 0xCD,
    MENU_YES_DISABLED = 0xCF,
    MENU_NO_DISABLED = 0xD1,

    MENU_FACES = 0xD3,                      // 4: Mario, Luigi, Wario and Yoshi, for the players
    MENU_ERASE_DATA = 0xD7,                 // 2: "Erase Data?"
    MENU_POINTS_TO_VICTORY = 0xD9,
    MENU_TITLE_ACTION = 0xDA,
    MENU_TITLE_PUZZLE = 0xDB,
    MENU_TITLE_TABLE = 0xDC,
    MENU_TITLE_ONE_ON_ONE = 0xDD,
    MENU_YOU_CHOOSE = 0xDE,                 // "You choose the next game."
    MENU_OTHER_CHOOSES = 0xDF,              // "... chooses the next game."
    MENU_PLAYER_NUMBERS = 0xE0,             // 4: P1, P2...
    MENU_TAP_TO_SELECT = 0xE4,
    MENU_ARROW_DOWN = 0xE5
};

}
