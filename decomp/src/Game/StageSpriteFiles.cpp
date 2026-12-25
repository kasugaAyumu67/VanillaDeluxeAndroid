// ov054
#include "Actors/Boo.hpp"
#include "Actors/DonutLift.hpp"
#include "Actors/HiddenDoor.hpp"
#include "Actors/Item.hpp"
#include "Actors/Podoboo.hpp"
#include "Actors/Switch.hpp"
#include "Actors/ToadHouseBlock.hpp"
#include "Actors/VolcanoEruption.hpp"
#include "Game/Effect.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageIntroScene.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/SpriteFiles.hpp"
#include "Graphics/SpriteList.hpp"
#include "WorldMap/WorldMapPictures.hpp"

GXOamAttr SpriteFiles::gameOverG[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 0, 0)
};

static GXOamAttr gameOverLeftArrow[] = {
    LAST_SPRITE(0, -8, SPRITE_8X16 | SPRITE_FLIP_H, 28, 0)
};

static GXOamAttr gameOverRightArrow[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X16, 28, 0)
};

GXOamAttr SpriteFiles::gameOverR[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 24, 0)
};

GXOamAttr SpriteFiles::gameOverV[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 20, 0)
};

GXOamAttr SpriteFiles::gameOverO[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 16, 0)
};

GXOamAttr SpriteFiles::gameOverE[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 12, 0)
};

GXOamAttr SpriteFiles::gameOverM[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 8, 0)
};

GXOamAttr SpriteFiles::gameOverA[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 4, 0)
};

static GXOamAttr gameOverShade[] = {
    SPRITE(44, -8, SPRITE_64X64 | SPRITE_FLIP_H | SPRITE_FLIP_V, 29, 0),
    SPRITE(-8, -8, SPRITE_64X64 | SPRITE_FLIP_H | SPRITE_FLIP_V, 29, 0),
    SPRITE(-108, -8, SPRITE_64X64 | SPRITE_FLIP_V, 29, 0),
    SPRITE(-56, -8, SPRITE_64X64 | SPRITE_FLIP_V, 29, 0),
    SPRITE(44, -56, SPRITE_64X64 | SPRITE_FLIP_H, 29, 0),
    SPRITE(-8, -56, SPRITE_64X64 | SPRITE_FLIP_H, 29, 0),
    SPRITE(-108, -56, SPRITE_64X64, 29, 0),
    LAST_SPRITE(-56, -56, SPRITE_64X64, 29, 0)
};

static GXOamAttr pipeArrowUpLeft[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 16, 3)
};

static GXOamAttr bubbleSprite[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 2)
};

static GXOamAttr pipeArrowUp[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 3)
};

static GXOamAttr pipeArrowRight[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 8, 3)
};

static GXOamAttr pipeArrowDownLeft[] = {
    LAST_SPRITE(-17, -18, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_FLIP_V | SPRITE_256_COLORS, 16, 3)
};

static GXOamAttr pipeArrowDownRight[] = {
    LAST_SPRITE(-17, -15, SPRITE_32X32 | SPRITE_FLIP_V | SPRITE_256_COLORS, 16, 3)
};

static GXOamAttr pipeArrowLeft[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_FLIP_H | SPRITE_256_COLORS, 8, 3)
};

static GXOamAttr pipeArrowDown[] = {
    LAST_SPRITE(-15, -16, SPRITE_32X32 | SPRITE_FLIP_V | SPRITE_256_COLORS, 0, 3)
};

static GXOamAttr pipeArrowUpRight[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 16, 3)
};

GXOamAttr* SpriteFiles::gameOverPictures[10] = {
    gameOverG, gameOverA, gameOverM, gameOverE, gameOverO, gameOverV, gameOverR, gameOverRightArrow,
    gameOverLeftArrow, gameOverShade
};

GXOamAttr* SpriteFiles::clearPictures[1] = { MessagePictures::clear };
GXOamAttr* SpriteFiles::timeUpPictures[1] = { MessagePictures::timeUp };
GXOamAttr* SpriteFiles::bubblePictures[1] = { bubbleSprite };
GXOamAttr* SpriteFiles::lavaRockPictures[1] = { VolcanoEruption::rockPicture };
OAM::File SpriteFiles::boo[] = { { 0x6BA, Boo::pictures, 7, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };

OAM::File SpriteFiles::toadHouseBlocks[] = {
    { 0x6AB, ToadHouseBlock::cardPictures, 5, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::worldMap[] = { { 0x783, WorldMapPictures::all, 47, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::stageIntro[] = { { 0x77C, StageIntroPictures::all, 32, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::counters[] = { { 0x789, CounterPictures::all, 53, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::bubble[] = { { 0x699, SpriteFiles::bubblePictures, 1, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::lavaRock[] = { { 0x6B5, SpriteFiles::lavaRockPictures, 1, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };

GXOamAttr* SpriteFiles::pipeArrowPictures[8] = {
    pipeArrowUp, pipeArrowDown, pipeArrowRight, pipeArrowLeft, pipeArrowUpRight, pipeArrowUpLeft,
    pipeArrowDownRight, pipeArrowDownLeft
};

OAM::File SpriteFiles::pipeArrows[] = { { 0x69C, SpriteFiles::pipeArrowPictures, 8, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::volcanoDebris[] = { { 0x6A6, Effect::debrisPictures, 8, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::hiddenDoor[] = { { 0x6A5, &HiddenDoor::picture, 1, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::toadHouseCards[] = { { 0x6AC, Item::cardPictures, 4, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::podoboo[] = { { 0x69A, Podoboo::pictures, 11, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::gameOver[] = { { 0x78A, SpriteFiles::gameOverPictures, 10, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };
OAM::File SpriteFiles::mushrooms[] = { { 0x6BF, Item::prizePictures, 29, 0 }, { OAM_NO_FILE, NULL, 1, 0 } };

OAM::File SpriteFiles::marioMessages[] = {
    { 0x692, SpriteFiles::clearPictures, 1, 0 },
    { 0x697, SpriteFiles::timeUpPictures, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::luigiMessages[] = {
    { 0x68E, SpriteFiles::clearPictures, 1, 0 },
    { 0x697, SpriteFiles::timeUpPictures, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};

OAM::File SpriteFiles::stageObjects[] = {
    { 0x6B7, Effect::pointsPictures, 10, 0 },
    { 0x6B9, Switch::pictures, 12, 0 },
    { 0x6B6, &WideDonutLift::picture, 1, 0 },
    { 0x698, &DonutLift::picture, 1, 0 },
    { OAM_NO_FILE, NULL, 1, 0 }
};
