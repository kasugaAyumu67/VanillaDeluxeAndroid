#pragma once

// The menus' messages, by number. 0x00 to 0x1B are the titles of the multiplayer games and 0x1C to 0x37 their rules, 0x38 to
// 0x53 and 0x54 to 0x6F those of the games for one player: see GameList.hpp. MESSAGE_CONNECTION_ERROR...: Message.hpp.
namespace Minigame {

enum MessageID {
    MESSAGE_CHOOSE_MODE = 0x70,                 // the first of 5 about Shuffle and Free Play
    MESSAGE_CHOOSING_MODE = 0x75,               // "... is choosing which game mode to play."

    MESSAGE_CHOOSE_GENRE = 0x76,                // the first of 4
    MESSAGE_ABOUT_ACTION = 0x77,
    MESSAGE_ABOUT_PUZZLE = 0x78,
    MESSAGE_ABOUT_TABLE = 0x79,
    MESSAGE_ABOUT_ONE_ON_ONE = 0x7A,
    MESSAGE_ONE_ON_ONE_NEEDS_TWO = 0x7B,        // "1-on-1 games require two players."
    MESSAGE_ABOUT_VARIETY = 0x7C,
    MESSAGE_CHOOSING_GENRE = 0x7D,              // "... is choosing a game genre."
    MESSAGE_ABOUT_RANDOM = 0x7E,

    MESSAGE_DRAW_FIRST_GAME = 0x7F,             // the shuffle
    MESSAGE_DRAW_NEXT_GAME = 0x80,
    MESSAGE_DRAW_STAR_POINTS = 0x81,
    MESSAGE_GOOD_LUCK = 0x82,
    MESSAGE_DRAW_FIRST_GENRE = 0x83,
    MESSAGE_DRAW_NEXT_GENRE = 0x84,

    MESSAGE_CHOOSE_GAME = 0x85,
    MESSAGE_CHOOSING_GAME = 0x86,               // "... is selecting which game to play."
    MESSAGE_EXIT = 0x87,                        // "Are you sure you want to exit?"
    MESSAGE_CHOOSE_GENRE_AND_GAME = 0x88,
    MESSAGE_SAVING = 0x89,

    MESSAGE_CREATE_OR_JOIN = 0x92,
    MESSAGE_CHOOSE_GROUP = 0x93,
    MESSAGE_JOIN_FAILED = 0x94,
    MESSAGE_WAIT_FOR_PARTICIPANTS = 0x95,
    MESSAGE_ONE_ON_ONE_HINT = 0x96,
    MESSAGE_PREPARING_GAME = 0x97,
    MESSAGE_LOADING_GAME = 0x98,
    MESSAGE_WAIT_FOR_PLAYERS = 0x99,

    MESSAGE_SOUND_SETTINGS = 0x9A,
    MESSAGE_WAIT_FOR_SELECTIONS = 0x9B,         // "Other players are making selections."
    MESSAGE_DISCONNECT = 0x9C,                  // a question
    MESSAGE_POWER_OFF = 0x9D,
    MESSAGE_ERASE = 0x9E,                       // a question
    MESSAGE_ERASED = 0x9F,
    MESSAGE_ERASING = 0xA0,
    MESSAGE_PICTOCHAT = 0xA1,                   // a room was found: turn the power off for it?

    MESSAGE_SAVE_CORRUPTED = 0xA2,
    MESSAGE_READ_ERROR = 0xA3,
    MESSAGE_WRITE_ERROR = 0xA4,
    MESSAGE_ERASE_ERROR = 0xA7
};

#define ROTATING_MESSAGE_FRAMES 480             // setHelpMessages

}
