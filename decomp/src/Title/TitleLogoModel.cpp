// ov009
#include "Title/TitleLogoModel.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"

#define SOLID (32 << 8)

enum File { FILE_MODEL = 0x5C9 };

const ActorProfile TitleLogoModel::profile = {
    TitleLogoModel::construct, 0x137, 0x12E, TitleLogoModel::loadResources
};

const TitleLogoModel::StateFunction TitleLogoModel::stateFunctions[STATE_COUNT] = {
    &TitleLogoModel::updateHidden,
    &TitleLogoModel::updateFadingIn,
    &TitleLogoModel::updateDone
};

bool TitleLogoModel::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

void TitleLogoModel::setState(s32 newState)
{
    state = newState;
    stateFunction = stateFunctions[newState];
}

void TitleLogoModel::updateDone()
{
}

void TitleLogoModel::updateFadingIn()
{
    alpha += 1 << 8;
    if (alpha >= SOLID) {
        alpha = SOLID - 1;
        if (!demo->luigiComes)
            demo->switchState(TitleDemo::LOGO_SHOWN);
        else
            demo->switchState(TitleDemo::LUIGI_STAYS);
        demo->logo.complete = true;
        setState(STATE_DONE);
    }
    NNS_G3dMdlSetMdlAlphaAll(model.data, alpha >> 8);
}

void TitleLogoModel::updateHidden()
{
    if (demo->state != TitleDemo::LOGO_SET)
        return;
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3, 0, 31);
    alpha = 0;
    NNS_G3dMdlSetMdlAlphaAll(model.data, 0);
    setState(STATE_FADING_IN);
}

s32 TitleLogoModel::onUpdate()
{
    if (demo->paused)
        return true;
    (this->*stateFunction)();
    return true;
}

s32 TitleLogoModel::onRender()
{
    if (demo->hidden)
        return true;
    if (state == STATE_FADING_IN) {
        MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
        model.drawAt(Game::modelMatrix, &scale);
    }
    return true;
}

void TitleLogoModel::onCleanupResources()
{
}

s32 TitleLogoModel::onDestroy()
{
    return true;
}

bool TitleLogoModel::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

void TitleLogoModel::reset()
{
    position.x = FX32(129);
    position.y = FX32(-128);
    position.z = 0;
    scale.x = FX32(0.5);
    scale.y = FX32(0.5);
    scale.z = FX32(0.5);
    setState(STATE_HIDDEN);
}

s32 TitleLogoModel::onCreate()
{
    return prepareResourcesSafe(0x40, Memory::gameHeapPtr);
}

Object* TitleLogoModel::construct()
{
    return new TitleLogoModel;
}
