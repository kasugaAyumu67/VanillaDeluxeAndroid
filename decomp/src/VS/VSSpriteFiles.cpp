// ov052
#include "Actors/BattleStar.hpp"
#include "Game/Effect.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/SpriteFiles.hpp"
#include "System/FS.hpp"
#include "VS/VSIntroScene.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#endif

GXOamAttr* SpriteFiles::vsIntroPictures[3] = {
    VSIntroScene::marioPicture, VSIntroScene::luigiPicture, VSIntroScene::readyPicture
};

GXOamAttr* SpriteFiles::vsStarMarkPictures[1] = { Effect::cardPicture };
GXOamAttr* SpriteFiles::vsNamePictures[2] = { MessagePictures::marioName, MessagePictures::luigiName };
OAM::File SpriteFiles::vsIntro[] = { { 0x78D, SpriteFiles::vsIntroPictures, 3, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };

OAM::File SpriteFiles::vsCounters[] = {
    { FS_EXT_FILE_ID(0x798, 0xC00F), BattleCounterPictures::all, 25, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::marioResults[] = {
    { FS_EXT_FILE_ID(0x696, 0xC508), SpriteFiles::vsWinPictures, 1, 0 },
    { FS_EXT_FILE_ID(0x693, 0xC506), SpriteFiles::vsLosePictures, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::luigiResults[] = {
    { FS_EXT_FILE_ID(0x691, 0xC505), SpriteFiles::vsWinPictures, 1, 0 },
    { FS_EXT_FILE_ID(0x68F, 0xC504), SpriteFiles::vsLosePictures, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::vsMessages[] = {
    { FS_EXT_FILE_ID(0x68D, 0xC500), MessagePictures::digits, 10, 0 },
    { FS_EXT_FILE_ID(0x694, 0xC507), SpriteFiles::vsNamePictures, 2, 0 },
#ifdef NSMB_PC
    { FS_EXT_FILE_ID(0x68C, 0xC503), PC_headPictures, 3, 0 },
#else
    { FS_EXT_FILE_ID(0x68C, 0xC503), &MessagePictures::marioHead, 3, 0 },
#endif
    { FS_EXT_FILE_ID(0x6B8, 0xC512), BattleStar::pictures, 1, 0 },
    { FS_EXT_FILE_ID(0x6AA, 0xC50F), SpriteFiles::vsStarMarkPictures, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

GXOamAttr* SpriteFiles::vsWinPictures[1] = { MessagePictures::battleWin };
GXOamAttr* SpriteFiles::vsLosePictures[1] = { MessagePictures::battleLose };
