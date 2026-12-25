// ov054
#include "Actors/Checkpoint.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageHUD.hpp"
#include "Game/StageObjects.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

#define OBJECT_VERTICAL_CHECKPOINT 0x9E

enum {
    FILE_ANIMATION = 0x5C4,
    FILE_MODEL = 0x5C5
};

enum { SFX_CHECKPOINT = 0x13A };

#define FLAG_Z FX32(512)
#define FLAG_WAIT 48                        // frames
#define FLAG_FLIGHT 64
#define FLAG_ABOVE_HEAD FX32(8)

const ActorProfile Checkpoint::profile = { Checkpoint::construct, 0x9F, 0xBB, Checkpoint::loadResources };
const ActorProfile VerticalCheckpoint::profile = {
    VerticalCheckpoint::construct, OBJECT_VERTICAL_CHECKPOINT, 0xBA, Checkpoint::loadResources
};

s32 Checkpoint::onDestroy()
{
    if (permanentDestroy)
        StageHUD::flagArrives = true;
    return 1;
}

void Checkpoint::onCleanupResources()
{
}

s32 Checkpoint::onRender()
{
    flag.render();
    return 1;
}

bool Checkpoint::updateMain()
{
    if (!collected) {
        if (checkPlayerInRange()) {
            Player* player = Game::getPlayer(0);
            Game::setStageCheckpoint();
            progress.updateCheckpoint();
            flag.visible = true;
            SND::playSFX(SFX_CHECKPOINT, &player->position);
            collected = true;
            forceRender = true;
            permanentDestroy = true;
        }
        else {
            destroyInactive(0);
        }
    }
    else if (flag.update()) {
        destroy(true);
        return true;
    }
    return true;
}

s32 Checkpoint::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    progress.init(this);
    if (Game::checkpointCollected || Game::getStageCheckpoint()) {
        if (Stage::spawningFlags != NULL)
            *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
        progress.updateCheckpoint();
        return 0;
    }
    if (id == OBJECT_VERTICAL_CHECKPOINT) {
        side = getVerticalDirectionToPlayer(position);
        if (settings & SETTING_HALF_TILE)
            position.x += FX32(8);
    }
    else {
        side = getHorizontalDirectionToPlayer(position);
        if (settings & SETTING_HALF_TILE)
            position.y += FX32(8);
    }
    collected = false;
    flag.model = &model;
    return 1;
}

bool Checkpoint::checkPlayerInRange() const
{
    if (Game::getPlayer(0)->constrainedMovement == PlayerBase::CONSTRAINED_DAMAGED)
        return false;
    u8 direction;
    if (id == OBJECT_VERTICAL_CHECKPOINT)
        direction = getVerticalDirectionToPlayer(position);
    else
        direction = getHorizontalDirectionToPlayer(position);
    return direction != side;
}

bool Checkpoint::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Checkpoint::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

void CheckpointFlag::render()
{
    Vec3 place = position;
    if (!visible)
        return;
    place.x += Stage::cameraX[0];                   // position is on the screen
    place.y -= Stage::cameraY[0];
    if (waitTimer & 0x8000)
        return;
    Vec3s angles(0, 0, rotation);
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model->drawAt(Game::modelMatrix, &scale);
}

bool CheckpointFlag::update()
{
    Player* player = Game::getPlayer(0);
    model->update();
    if (waitTimer != 0) {
        waitTimer--;
        fx32 size = scale.x;
        if (shrinks) {
            size -= FX32(0.03125);
            if (size < FX32(0.75))
                size = FX32(0.75);
        }
        else {
            size += FX32(0.0546875);
            if (size > FX32(1)) {
                shrinks = true;
                size = FX32(1);
            }
        }
        scale.x = size;
        scale.y = size;
        scale.z = size;
        position.x = (player->position.x & Game::wrapX) - FX32(16) - Stage::cameraX[0];
        position.y = player->getHeadPosition().y + FLAG_ABOVE_HEAD + Stage::cameraY[0];
        Vec3 target(StageHUD::getFlagX() << 12, -(Stage::cameraHeight[0] + FX32(32)), FLAG_Z);
        flight.init(target, position, FX32(96), FLAG_FLIGHT);
        return false;
    }
    return flight.process(position);
}

CheckpointFlag::CheckpointFlag()
{
    scale.x = FX32(0.375);
    scale.y = FX32(0.375);
    scale.z = FX32(0.375);
    rotation = 0;
    visible = false;
    waitTimer = FLAG_WAIT;
    shrinks = false;
    position.z = FLAG_Z;
    model = NULL;
}

Object* Checkpoint::construct()
{
    return new Checkpoint;
}

Object* VerticalCheckpoint::construct()
{
    return new Checkpoint;
}
