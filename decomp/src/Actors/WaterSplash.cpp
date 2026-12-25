// ov054
#include "Actors/WaterSplash.hpp"
#include "Game/Game.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4F6,
    FILE_MATERIAL_ANIMATION = 0x4F7,
    FILE_MODEL = 0x4F8
};

const ActorProfile WaterSplash::profile = { WaterSplash::construct, 0x12E, 0x112, WaterSplash::loadResources };

s32 WaterSplash::onUpdate()
{
    if (model.finished())
        destroy();
    model.update();
    materialAnimation.setFrame(model.frameController.currentFrame);
    return 1;
}

s32 WaterSplash::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

s32 WaterSplash::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    model.frameController.setAnimationType(FrameCtrl::ONCE);
    NNSi_G3dModifyPolygonAttrMask(model.data, true, GX_POLYGON_ATTR_MISC_FOG);
    NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    NNSi_G3dModifyPolygonAttrMask(model.data, true, GX_POLYGON_ATTR_ID_MASK);
    NNS_G3dMdlSetMdlPolygonID(model.data, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(model.data, 1, 6);
    return 1;
}

bool WaterSplash::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return materialAnimation.create(&model.renderObj, FS::Cache::getFile(FILE_MATERIAL_ANIMATION), 0, NULL);
}

WaterSplash::~WaterSplash()
{
}

WaterSplash::WaterSplash()
{
}

bool WaterSplash::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_MATERIAL_ANIMATION, false);
    return true;
}

Object* WaterSplash::construct()
{
    return new WaterSplash;
}
