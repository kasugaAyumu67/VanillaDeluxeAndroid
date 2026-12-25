#pragma once

// What the program around the game sets for its PC code (game::SetValue), and what the game tells it. pc/host includes this too.

enum PCValue {
    // The screen's width in DS pixels, fx32: 256 as on the DS, or more.
    PC_VIEW_WIDTH,              // in levels at zoom 1, and what the title screen's 3D has to fill
    PC_MAP_ASPECT,              // of the world map: 4/3 as on the DS, or more
    // Whole pixels.
    PC_SPRITE_LEFT,             // the main screen's sprites are drawn from here ...
    PC_SPRITE_RIGHT,            // ... to here: 0 and 256 on the DS
    PC_SPRITE_LEFT_SUB,         // the same for the lower screen
    PC_SPRITE_RIGHT_SUB,
    PC_HUD_EXTRA,               // how much further right the counters on the right are, and half as much those in the middle
    PC_TEXT_SHIFT,              // how much further right text boxes are
    PC_INTRO_BEYOND,            // how much further the title screen's people go before they are out of sight
    PC_TILE_COLUMNS,            // that are drawn at once of the terrain that is 3D, up to 28
    PC_HUD_PIECES,              // the program puts what a level's HUD is made of (PCHudPiece) where the player wants it
    PC_AUTOSAVE,                // the map saves after a level, and wherever else it would ask whether to
    PC_MODELS,                  // the program has models to draw in place of the DS's (its sign), and a bit for each PCModel
    PC_TEST_WORLD,              // for tests, from 1 on: every level that is loaded is this one
    PC_TEST_LEVEL,
    PC_TEST_AREA,               // 0: the level's first
    PC_TEST_PLACE,              // where it starts: x << 16 | y, in pixels; 0: where it does

    // From the game.
    PC_OUT_TITLE_MENU,          // 0x10000 | its step << 8 | the title screen's menu; 0: there is no title screen
    PC_OUT_TITLE_WIDTH,         // fx32: what its 3D camera sees, in pixels of the screen
    PC_OUT_CAMERA_FRAMES,       // how often a level's camera was given its size
    PC_OUT_HUD_DRAWN,           // a bit for each PCHudPiece that is among the sprites loaded last
    PC_OUT_HUD_SLIDE,           // how far the counters have left the screen, in pixels: 0 down to -COUNTER_HEIGHT
    PC_OUT_AUTOSAVES,           // how often it did
    PC_OUT_LOOPS,               // how far the coins, the ? blocks and the bricks are in their motion: 8 bits each, from bit 0 on
    PC_OUT_HUD_COINS,           // what a level's HUD shows
    PC_OUT_HUD_TIME,
    PC_OUT_HUD_LIVES,           // bit 16: Luigi's
    PC_OUT_HUD_SCORE,
    PC_OUT_HUD_STAR_COINS,      // 10 bits each: their size, 128 at rest; 0x100 there, 0x200 bright
    PC_OUT_HUD_PROGRESS,        // fx32, 0 to 1; bit 16: the player is shown; bit 17: a boss is at the level's end
    PC_OUT_HUD_FLAG,            // the checkpoint's, in the same way; bits 16-23: how many pixels above the line it still is

    // For pc/game/Watch.cpp.
    PC_ACHIEVEMENT_ROUND,       // 0: achievements are off; with another number than before, all that hold are told again
    PC_ACHIEVEMENT_CHIMES,      // how often the sound for one was asked for

    // The file select, whose rows are one below the other here (pc/game/TitleRows.cpp, pc/screen/files.cpp).
    PC_LUIGI,                   // who plays the file that is chosen: 1 Luigi
    PC_OUT_FILES,               // bit 31: it is shown; how far its first three rows are out to the right, 10 bits each, in pixels
    PC_OUT_FILES_MORE,          // the same for the other two; bits 20-26: how far all is on its way to the places of the menus for
                                // copying and erasing, 0 to 64; bits 28-31: the file that is selected, 15: none
    PC_HUD_METER_DROP,          // how many pixels further down Mega Mario's meter is, below what else is at the top (0: nothing is in its way)
    PC_CURSOR_MOVED,            // for one frame: the program moved a cursor of its own over the lower screen, and its sound is to be heard
    PC_OWN_JUMP,                // Mario's jumps sound like Mini Mario's: the program has a character's own sound in place of that one
    PC_VALUE_COUNT
};

// Where the game draws those of the file select's pieces that the DS doesn't have: their middles on the upper screen.
enum PCFilesPlace {
    PC_FILES_MINIGAMES_Y = 24,              // both rows at x 128
    PC_FILES_MARIO_VS_LUIGI_Y = 64,
    PC_FILES_HEAD_Y = 112,
    PC_FILES_HEAD_X = 40,
    PC_FILES_LEFT_X = 80,
    PC_FILES_RIGHT_X = 120
};

// Where the program says that the lower screen is touched when it is one of these: on the bar above, which takes no touches.
enum PCFileTouch {
    PC_TOUCH_MINIGAMES,
    PC_TOUCH_MARIO_VS_LUIGI,
    PC_TOUCH_CHARACTER,
    PC_TOUCH_COUNT,
    PC_TOUCH_ROW_HEIGHT = 6                 // each is so many lines, from the top on
};

// What the DS draws as flat pictures and the program may have a model for, and how those move.
enum PCModel {
    PC_MODEL_GOOMBA,
    PC_MODEL_PARAGOOMBA,
    PC_MODEL_KOOPA,
    PC_MODEL_PARATROOPA,
    PC_MODEL_SHELL,
    PC_MODEL_BOO,
    PC_MODEL_PODOBOO,
    PC_MODEL_COUNT
};
enum PCMotion {
    PC_MOTION_WALK,                     // of a Boo: it chases, of a Podoboo: it jumps
    PC_MOTION_FLAT,                     // a Goomba that was stepped on
    PC_MOTION_EXIT_SHELL,
    PC_MOTION_FLY,
    PC_MOTION_DANCE,                    // to the music
    PC_MOTION_SHY,                      // a Boo that is looked at
    PC_MOTION_COUNT
};

// Who draws. The program shows pictures between the game's frames, and finds each thing in the frame before by this: an
// object's guid, or one of these with a number of the kind's own.
enum PCOwnerKind {
    PC_OWNER_PARTICLE = 0x10000000,
    PC_OWNER_TILE = 0x20000000,         // of the terrain that is 3D: its column << 12 | its row
    PC_OWNER_HUD = 0x80000000           // PCHudPiece
};

// What a level's HUD is made of. The coins and the time are on the upper screen, the others on the lower one.
enum PCHudPiece {
    PC_HUD_COINS,
    PC_HUD_TIME,
    PC_HUD_PROGRESS,                    // the strip from the level's start to its end
    PC_HUD_LIVES,
    PC_HUD_SCORE,
    PC_HUD_STAR_COINS,
    PC_HUD_ITEM,                        // the one in store
    PC_HUD_PIECE_COUNT,

    PC_HUD_MEGA_METER = PC_HUD_PIECE_COUNT,     // only in PC_OUT_HUD_DRAWN: it stays at its place
    PC_HUD_FLAG,                        // of the checkpoint, on the strip
    PC_HUD_MAP_ITEM,                    // on the world map: the stored item, and the circle around it
    PC_HUD_MAP_CIRCLE,
    PC_HUD_IN_PLAY,                     // only in PC_OUT_HUD_DRAWN: the picture isn't fading in or out

    // The file select (PC_OUT_FILES): its rows, the two buttons below them, and who plays with the arrows beside.
    PC_HUD_ROW,
    PC_HUD_ROW_COUNT = 5,
    PC_HUD_COPY = PC_HUD_ROW + PC_HUD_ROW_COUNT,
    PC_HUD_ERASE,
    PC_HUD_HEAD,
    PC_HUD_HEAD_LEFT,
    PC_HUD_HEAD_RIGHT,
    PC_HUD_CONTINUE,                    // the button after a game of Mario vs. Luigi
    PC_HUD_MESSAGE,                     // connecting for it: what the DS's upper screen says
    PC_HUD_RESULT_BUTTONS               // the two after a match, once they come
};
