#pragma once

// Files that the menus and the screens for messages share, by number.
#define FILE_MINIGAME_MESSAGE_BOX 0xC805            // backgrounds
#define FILE_MINIGAME_MESSAGE_PATTERN 0xC808
#define FILE_MINIGAME_MENU_PALETTE 0xC809
#define FILE_MINIGAME_MENU_TILES 0xC80D

// The menus' backgrounds, in the common archive and in mg_menu_common.
#define FILE_MENU_TITLE_BOX 0xC804                  // screen data: the frame of a title at the top,
#define FILE_MENU_TITLE_MESSAGE 0xC806              // of a title and a message
#define FILE_MENU_PATTERN 0xC807
#define FILE_MENU_SPRITE_PALETTE 0xC80A             // of MenuSprites.hpp
#define FILE_MENU_SPRITE_TILES 0xC80E
#define FILE_GAME_ICONS_VARIETY_PALETTE 0xD800      // the pictures of the games
#define FILE_GAME_ICONS_ONE_ON_ONE_PALETTE 0xD815
#define FILE_GAME_ICONS_ACTION_PALETTE 0xD816
#define FILE_GAME_ICONS_TILES 0xD817
#define FILE_GAME_ICONS_PUZZLE_PALETTE 0xD818
#define FILE_GAME_ICONS_TABLE_PALETTE 0xD819

// ov129's games: the common sprites (VersusGame.hpp), and the background of those with cards.
#define FILE_VERSUS_SPRITE_PALETTE 0xDB00
#define FILE_VERSUS_SPRITE_TILES 0xDB01
#define FILE_CARD_BACKGROUND_TILES 0xCD00
#define FILE_CARD_BACKGROUND_PALETTE 0xCD01
#define FILE_CARD_BACKGROUND_LOWER 0xCD02           // screen data
#define FILE_CARD_BACKGROUND_UPPER 0xCD03

// ov128's games with cards.
#define FILE_CARD_PALETTE 0xCD07                    // sprites, GamePictures.hpp: cardPictures
#define FILE_CARD_TILES 0xCD14
