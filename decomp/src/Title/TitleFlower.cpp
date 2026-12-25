// ov009
#include "Title/TitleFlower.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"

#define SCROLL_END 0x58D9C              // as in TitleDemo: where the picture comes to a halt
#define FAR_BEHIND FX32(-200)
#define FAR_IN_FRONT FX32(200)

enum File { FILE_ANIMATIONS = 0x5C6, FILE_LEFT_MODEL, FILE_RIGHT_MODEL };

const fx32 TitleFlower::positionsX[FLOWER_COUNT] = { SCROLL_END + FX32(89), SCROLL_END + FX32(216) };

const ActorProfile TitleFlower::profile = { TitleFlower::construct, 0x138, 0x12F, TitleFlower::loadResources };

bool TitleFlower::loadResources()
{
    FS::Cache::loadFile(FILE_LEFT_MODEL, false);
    FS::Cache::loadFile(FILE_RIGHT_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATIONS, false);
    return true;
}

void TitleFlower::bend(const Actor* actor, u32 animationID)
{
    if (actor == passer && animationID == model.animID)
        return;
    passer = actor;
    model.init(animationID, FrameCtrl::ONCE, FX32(1), 0);
}

s32 TitleFlower::onUpdate()
{
    if (demo->planes.order == TitlePlanes::ACTORS_IN_FRONT)
        position.z = FAR_BEHIND;
    else
        position.z = FAR_IN_FRONT;
    model.update();
    switch (model.animID) {
    case ANIMATION_BEND_RIGHT:
    case ANIMATION_BEND_LEFT:
        if (model.finished()) {
            model.init(ANIMATION_BREEZE, FrameCtrl::LOOPING, FX32(1), 0);
            passer = NULL;
        }
        break;
    }
    return true;
}

s32 TitleFlower::onRender()
{
    Vec3 place(position);
    place.x -= demo->scrollX;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

void TitleFlower::onCleanupResources()
{
}

s32 TitleFlower::onDestroy()
{
    return true;
}

bool TitleFlower::onPrepareResources()
{
    if (settings == 0) {
        void* modelFile = FS::Cache::getFile(FILE_LEFT_MODEL);
        if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0))
            return false;
    } else {
        void* modelFile = FS::Cache::getFile(FILE_RIGHT_MODEL);
        if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0))
            return false;
    }
    return true;
}

void TitleFlower::reset()
{
    position.x = positionsX[settings];
    position.y = FX32(-160);
    position.z = FAR_BEHIND;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    model.init(ANIMATION_BREEZE, FrameCtrl::LOOPING, FX32(1), 0);
    passer = NULL;
}

s32 TitleFlower::onCreate()
{
    return prepareResourcesSafe(0x80, Memory::gameHeapPtr);
}

Object* TitleFlower::construct()
{
    return new TitleFlower;
}
