// ov054
#include "Actors/Door.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

// The animations come right before the models.
enum {
    FILE_DOOR_ANIMATION = FILE_DOOR - 1,
    FILE_BOSS_DOOR_ANIMATION = FILE_BOSS_DOOR - 1,
    FILE_BOSS_CASTLE_DOOR_ANIMATION = FILE_BOSS_CASTLE_DOOR - 1,
    FILE_GHOST_HOUSE_DOOR_ANIMATION = FILE_GHOST_HOUSE_DOOR - 1
};

enum { SFX_CASTLE_DOOR_MOVES = 0x1A3 };

// Of the area's tiles; the others where a boss is.
enum {
    TILESET_CASTLE = 0x01,
    TILESET_UNK27 = 0x27,
    TILESET_GHOST_HOUSE = 0x28,
    TILESET_LAST_CASTLE = 0x2D,
    TILESET_UNK3A = 0x3A,
    TILESET_UNK41 = 0x41
};

const u32 Door::openSfxIDsForType[4] = { 0xC, 0xC, 0xE, 0x1A2 };
const u32 Door::closeSfxIDsForType[4] = { 0xD, 0xD, 0xF, 0x1A4 };
const Door::Animations Door::animIDsForType[4] = { { 0, 1 }, { 0, 1 }, { 0, 1 }, { 0, 1 } };

bool Door::close()
{
    if (animation != animations->close) {
        animation = animations->close;
        model.init(animation, FrameCtrl::ONCE, FX32(1), 0);
        closed = false;
        return false;
    }
    model.update();
    if (!model.finished()) {
        if (type == BOSS_CASTLE)
            SND::playSFXHold(SFX_CASTLE_DOOR_MOVES, &position);
    }
    else if (!closed) {
        SND::playSFXUnique(closeSfxIDsForType[type], &position);
        closed = true;
    }
    return model.finished();
}

bool Door::open()
{
    if (animation != animations->open) {
        animation = animations->open;
        model.init(animation, FrameCtrl::ONCE, FX32(1), 0);
        return false;
    }
    if (model.frameController.passing(0) && type != BOSS_CASTLE)
        SND::playSFXUnique(openSfxIDsForType[type], &position);
    model.update();
    if (type == BOSS_CASTLE && !model.finished())
        SND::playSFXHold(openSfxIDsForType[type], &position);
    return model.finished();
}

bool Door::render()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

bool Door::init(bool boss_)
{
    boss = boss_;
    switch (boss) {
    case true:
        switch (Stage::stageBlocks.header->tilesetTheme[0]) {
        case TILESET_CASTLE:
        default:
            type = BOSS;
            modelFileID = FILE_BOSS_DOOR;
            animationFileID = FILE_BOSS_DOOR_ANIMATION;
            animations = &animIDsForType[type];
            break;
        case TILESET_LAST_CASTLE:
            type = BOSS_CASTLE;
            modelFileID = FILE_BOSS_CASTLE_DOOR;
            animationFileID = FILE_BOSS_CASTLE_DOOR_ANIMATION;
            animations = &animIDsForType[type];
            break;
        }
        break;
    default:
        if (Stage::stageBlocks.header->tilesetTheme[0] == TILESET_GHOST_HOUSE) {
            type = STANDARD_GHOST_HOUSE;
            modelFileID = FILE_GHOST_HOUSE_DOOR;
            animationFileID = FILE_GHOST_HOUSE_DOOR_ANIMATION;
            animations = &animIDsForType[type];
        }
        else {
            type = STANDARD;
            modelFileID = FILE_DOOR;
            animationFileID = FILE_DOOR_ANIMATION;
            animations = &animIDsForType[type];
        }
        break;
    }
    animation = animations->close;
    void* modelFile = FS::Cache::getFile(modelFileID);
    if (!model.create(modelFile, FS::Cache::getFile(animationFileID), 0, 0, 0))
        return false;
    model.init(animation, FrameCtrl::ONCE, FX32(1), 0);
    closed = false;
    return true;
}

Door::~Door()
{
}

Door::Door()
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
}

bool Door::loadModels()
{
    u32 modelFile;
    u32 animationFile;
    if (Stage::stageBlocks.header->tilesetTheme[0] == TILESET_GHOST_HOUSE) {
        modelFile = FILE_GHOST_HOUSE_DOOR;
        animationFile = FILE_GHOST_HOUSE_DOOR_ANIMATION;
    }
    else {
        modelFile = FILE_DOOR;
        animationFile = FILE_DOOR_ANIMATION;
    }
    FS::Cache::loadFile(modelFile, false);
    FS::Cache::loadFile(animationFile, false);
    switch (Stage::stageBlocks.header->tilesetTheme[0]) {
    case TILESET_CASTLE:
    case TILESET_UNK27:
    case TILESET_UNK3A:
    case TILESET_UNK41:
        FS::Cache::loadFile(FILE_BOSS_DOOR, false);
        FS::Cache::loadFile(FILE_BOSS_DOOR_ANIMATION, false);
        break;
    case TILESET_LAST_CASTLE:
        FS::Cache::loadFile(FILE_BOSS_CASTLE_DOOR, false);
        FS::Cache::loadFile(FILE_BOSS_CASTLE_DOOR_ANIMATION, false);
        break;
    }
    return true;
}
