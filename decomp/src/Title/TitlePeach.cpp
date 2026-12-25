// ov009
#include "Title/TitlePeach.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleBowserJr.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleSounds.hpp"

enum File { FILE_MODEL = 0x5B7, FILE_ANIMATIONS };

const ActorProfile TitlePeach::profile = { TitlePeach::construct, 0x135, 0x12C, TitlePeach::loadResources };

const TitlePeach::StateFunction TitlePeach::stateFunctions[STATE_COUNT] = {
    &TitlePeach::updateEntering,
    &TitlePeach::updateWalking,
    &TitlePeach::updateNoticing,
    &TitlePeach::updateWatching,
    &TitlePeach::updateSurprised,
    &TitlePeach::updateLeftBehind,
    &TitlePeach::updateCaught,
    &TitlePeach::updateCarried,
    &TitlePeach::updateOnHill
};

bool TitlePeach::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATIONS, false);
    return true;
}

void TitlePeach::setState(s32 newState)
{
    state = newState;
    stateFunction = stateFunctions[newState];
    timer = 0;
}

void TitlePeach::updateOnHill()
{
    position.x = demo->bowserJr->position.x;
    position.y = demo->bowserJr->position.y;
}

void TitlePeach::updateCarried()
{
    position.x = demo->bowserJr->position.x;
    if (timer == 4)
        SND::playSFX(SFX_TITLE_PEACH_HELP, &position);
    if (demo->state == TitleDemo::HILL_CHASE) {
        scale.x = FX32(0.25);
        scale.y = FX32(0.25);
        scale.z = FX32(0.25);
        rotation.x = 0;
        rotation.y = -0x4000;
        rotation.z = 0;
        setState(STATE_ON_HILL);
    }
}

void TitlePeach::updateCaught()
{
    if (model.finished()) {
        velH = FX32(2.1875);
        lastRotation.x = 0;
        lastRotation.y = -0x4000;
        lastRotation.z = 0;
    }
    if (demo->state == TitleDemo::CHASE) {
        rotation.x = 0;
        rotation.y = 0x4000;
        rotation.z = 0;
        model.init(ANIMATION_CARRIED, FrameCtrl::LOOPING, FX32(1), 0);
        velH = 0;
        accelH = 0;
        setState(STATE_CARRIED);
    }
}

void TitlePeach::updateLeftBehind()
{
    if (demo->state != TitleDemo::KIDNAPPING)
        return;
    rotation.x = 0;
    rotation.y = -0x8000;
    rotation.z = 0;
    model.init(ANIMATION_CAUGHT, FrameCtrl::ONCE, FX32(1), 0);
    SND::playSFX(SFX_TITLE_PEACH_CRY, &position);
    setState(STATE_CAUGHT);
}

void TitlePeach::updateSurprised()
{
    if (model.finished()) {
        model.init(ANIMATION_ALONE, FrameCtrl::LOOPING, FX32(1), 0);
        setState(STATE_LEFT_BEHIND);
    }
}

void TitlePeach::updateWatching()
{
    if (demo->state != TitleDemo::LIGHTNING)
        return;
    rotation.x = 0;
    rotation.y = 0x4000;
    rotation.z = 0;
    model.init(ANIMATION_SURPRISE, FrameCtrl::ONCE, FX32(1), 0);
    SND::playSFX(SFX_TITLE_PEACH_OH, &position);
    setState(STATE_SURPRISED);
}

void TitlePeach::updateNoticing()
{
    if (model.finished()) {
        model.init(ANIMATION_WATCH, FrameCtrl::LOOPING, FX32(1), 0);
        setState(STATE_WATCHING);
    }
}

void TitlePeach::updateWalking()
{
    if (timer < 30)
        return;
    velH = 0;
    targetVelH = 0;
    model.init(ANIMATION_NOTICE, FrameCtrl::ONCE, FX32(1), 0);
    setState(STATE_NOTICING);
}

void TitlePeach::updateEntering()
{
    if (demo->state == TitleDemo::CLOUD_APPEARS)
        setState(STATE_WALKING);
}

s32 TitlePeach::onUpdate()
{
    if (demo->paused)
        return true;
    timer++;
    updateHorizontalVelocityClamped();
    applyDirectionalVelocity3D();
    (this->*stateFunction)();
    model.update();
    return true;
}

s32 TitlePeach::onRender()
{
    if (demo->hidden)
        return true;
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateReversed(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

void TitlePeach::onCleanupResources()
{
}

s32 TitlePeach::onDestroy()
{
    return true;
}

bool TitlePeach::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0);
}

void TitlePeach::reset()
{
    position.x = FX32(-116);
    position.y = FX32(-160);
    position.z = 0;
    rotation.x = 0;
    rotation.y = 0x4000;
    rotation.z = 0;
    lastRotation.x = 0;
    lastRotation.y = 0x4000;
    lastRotation.z = 0;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    velH = FX32(0.5);
    model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
    setState(STATE_ENTERING);
}

s32 TitlePeach::onCreate()
{
    return prepareResourcesSafe(0xA0, Memory::gameHeapPtr);
}

Object* TitlePeach::construct()
{
    return new TitlePeach;
}
