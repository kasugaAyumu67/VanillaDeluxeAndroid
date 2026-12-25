#pragma once

#include "Graphics/OAM.hpp"

// The files with tiles for sprites, and the pictures made of them.
namespace SpriteFiles {

// What OAM::loadFiles() and OAM::loadFilesToVRAM() get: entries of OAM::fileEntries. Only the overlay of the mode that is
// played is there, so the others can't be used.
enum Entry {
    TEXT_WINDOW,
    WORLD_MAP,
    STAGE_INTRO,
    VS_INTRO,
    TITLE_LOGO,
    TITLE_LOGO_TILTED,
    GAME_OVER,
    COUNTERS,
    VS_COUNTERS,
    COMMON,                         // of every stage: effects, blocks, items, fireballs
    STAGE_OBJECTS,
    VS_MESSAGES,
    MARIO_MESSAGES,                 // that he clears the stage, and that the time is up
    LUIGI_MESSAGES,
    MARIO_RESULTS,                  // that he wins or loses
    LUIGI_RESULTS,
    GOOMBA,
    KOOPA_TROOPA,
    BUBBLE,
    LAVA_ROCK,
    VOLCANO_DEBRIS,
    PODOBOO,
    BOO,
    TOAD_HOUSE_BLOCKS,
    PIPE_ARROWS,
    HIDDEN_DOOR,
    TOAD_HOUSE_CARDS,
    MUSHROOMS
};

// Of both modes (ov011).
extern OAM::File textWindow[];
extern OAM::File common[];
extern OAM::File goomba[];
extern OAM::File koopaTroopa[];
extern GXOamAttr* textWindowPictures[4];

// Of the title screen (ov009).
extern OAM::File titleLogo[];
extern OAM::File titleLogoTilted[];
extern GXOamAttr* titleLogoPictures[8];
extern GXOamAttr* titleLogoTiltedPictures[3];

// For a single player (ov054).
extern OAM::File worldMap[];
extern OAM::File stageIntro[];
extern OAM::File gameOver[];
extern OAM::File counters[];
extern OAM::File stageObjects[];
extern OAM::File marioMessages[];
extern OAM::File luigiMessages[];
extern OAM::File bubble[];
extern OAM::File lavaRock[];
extern OAM::File volcanoDebris[];
extern OAM::File podoboo[];
extern OAM::File boo[];
extern OAM::File toadHouseBlocks[];
extern OAM::File pipeArrows[];
extern OAM::File hiddenDoor[];
extern OAM::File toadHouseCards[];
extern OAM::File mushrooms[];
extern GXOamAttr gameOverG[1], gameOverA[1], gameOverM[1], gameOverE[1], gameOverO[1], gameOverV[1], gameOverR[1];
extern GXOamAttr* gameOverPictures[10];         // the letters, two arrows, and what is behind them
extern GXOamAttr* clearPictures[1];
extern GXOamAttr* timeUpPictures[1];
extern GXOamAttr* bubblePictures[1];
extern GXOamAttr* lavaRockPictures[1];
extern GXOamAttr* pipeArrowPictures[8];

// For Mario vs. Luigi (ov052).
extern OAM::File vsIntro[];
extern OAM::File vsCounters[];
extern OAM::File vsMessages[];
extern OAM::File marioResults[];
extern OAM::File luigiResults[];
extern GXOamAttr* vsIntroPictures[3];
extern GXOamAttr* vsNamePictures[2];
extern GXOamAttr* vsStarMarkPictures[1];
extern GXOamAttr* vsWinPictures[1];
extern GXOamAttr* vsLosePictures[1];

}
