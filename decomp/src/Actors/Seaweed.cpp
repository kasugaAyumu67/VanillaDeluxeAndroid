// ov025
#include "Actors/Seaweed.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x5AE,
    FILE_MODEL = 0x5AF
};

const ActorProfile Seaweed::profile = { Seaweed::construct, 0x12D, 0x111, Seaweed::loadResources };

bool Seaweed::updateMain()
{
    model.frameController.update();
    destroyInactive(0);
    return true;
}

s32 Seaweed::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(2.25);
    scale.y = FX32(2.25);
    scale.z = FX32(2.25);
    rotationTranslation.x = FX32(16);
    rotationTranslation.y = FX32(16);
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    position.z = FX32(-384);
    model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    return 1;
}

bool Seaweed::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 3);
}

bool Seaweed::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Seaweed::construct()
{
    return new Seaweed;
}
