// ov011
#include "Actors/Goomba.hpp"
#include "Actors/Item.hpp"
#include "Actors/KoopaTroopa.hpp"
#include "Game/Effect.hpp"
#include "Game/Fireball.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteFiles.hpp"
#include "System/FS.hpp"

OAM::FileEntry OAM::fileEntries[28] = {
    { SpriteFiles::textWindow, 0 },
    { SpriteFiles::worldMap, 0 },
    { SpriteFiles::stageIntro, 0 },
    { SpriteFiles::vsIntro, 0 },
    { SpriteFiles::titleLogo, 0 },
    { SpriteFiles::titleLogoTilted, 0 },
    { SpriteFiles::gameOver, 0 },
    { SpriteFiles::counters, 0 },
    { SpriteFiles::vsCounters, 0 },
    { SpriteFiles::common, 0 },
    { SpriteFiles::stageObjects, 0 },
    { SpriteFiles::vsMessages, 0 },
    { SpriteFiles::marioMessages, 0 },
    { SpriteFiles::luigiMessages, 0 },
    { SpriteFiles::marioResults, 0 },
    { SpriteFiles::luigiResults, 0 },
    { SpriteFiles::goomba, 0 },
    { SpriteFiles::koopaTroopa, 0 },
    { SpriteFiles::bubble, 0 },
    { SpriteFiles::lavaRock, 0 },
    { SpriteFiles::volcanoDebris, 0 },
    { SpriteFiles::podoboo, 0 },
    { SpriteFiles::boo, 0 },
    { SpriteFiles::toadHouseBlocks, 0 },
    { SpriteFiles::pipeArrows, 0 },
    { SpriteFiles::hiddenDoor, 0 },
    { SpriteFiles::toadHouseCards, 0 },
    { SpriteFiles::mushrooms, 0 }
};

OAM::File SpriteFiles::goomba[] = {
    { FS_EXT_FILE_ID(0x6A9, 0xC50E), Goomba::pictures, 34, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::koopaTroopa[] = {
    { FS_EXT_FILE_ID(0x6AD, 0xC007), KoopaTroopa::pictures, 42, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::textWindow[] = {
    { FS_EXT_FILE_ID(0x799, 0xC51A), SpriteFiles::textWindowPictures, 4, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::common[] = {
    { FS_EXT_FILE_ID(0x6A8, 0xC50D), Effect::glitterPictures, 19, 0 },
    { FS_EXT_FILE_ID(0x6A2, 0xC50A), Fireball::pictures, 8, 0 },
    { FS_EXT_FILE_ID(0x6B2, 0xC511), Effect::shinePictures, 6, 0 },
    { FS_EXT_FILE_ID(0x6B1, 0xC510), Effect::starPictures, 5, 0 },
    { FS_EXT_FILE_ID(0x69B, 0xC509), Effect::pipeShardPictures, 2, 0 },
    { FS_EXT_FILE_ID(0x68B, 0xC502), Stage::anmTilesOamTable, 23, 0 },
    { FS_EXT_FILE_ID(0x68A, 0xC501), Effect::brickPictures[0], 32, 0 },
    { FS_EXT_FILE_ID(0x6A3, 0xC50C), Item::pictures, 21, 0 },
    { FS_EXT_FILE_ID(0x6BC, 0xC513), Effect::redNumberPictures, 8, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};
