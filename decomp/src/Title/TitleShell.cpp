// ov009
#include "Title/TitleShell.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleFlower.hpp"
#include "Title/TitleParticles.hpp"
#include "Title/TitleSounds.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define GROUND_Y FX32(-160)
#ifdef NSMB_PC
#define RIGHT_END (FX32(288) + FX32(PC_value(PC_INTRO_BEYOND)))
#define START_X (RIGHT_END > FX32(336) ? RIGHT_END : FX32(336))
#define LEFT_END (FX32(-32) - FX32(PC_value(PC_INTRO_BEYOND)))
#else
#define START_X FX32(336)
#define LEFT_END FX32(-32)
#endif
#define SIZE 0x1932                     // 1.57
#define SPIN 0x1000                     // an angle, each frame

enum File { FILE_MODEL = 0x5D5 };

const ActorProfile TitleShell::profile = { TitleShell::construct, 0x133, 0x12A, TitleShell::loadResources };

const TitleShell::StateFunction TitleShell::stateFunctions[STATE_COUNT] = {
    &TitleShell::updateAway,
    &TitleShell::updateSliding,
    &TitleShell::updateHitting,
    &TitleShell::updateGone
};

bool TitleShell::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

void TitleShell::setState(s32 newState)
{
    state = newState;
    dustEmitter = 0;
    timer = 0;
    stateFunction = stateFunctions[newState];
}

// The bang gets to the flowers.
void TitleShell::updateGone()
{
    if (timer == 4)
        demo->leftFlower->bend(this, TitleFlower::ANIMATION_BEND_RIGHT);
    else if (timer == 8)
        demo->rightFlower->bend(this, TitleFlower::ANIMATION_BEND_RIGHT);
}

void TitleShell::updateHitting()
{
    if (timer < 30)
        return;
    demo->shake.startStrongest();
    demo->switchState(TitleDemo::LOGO_FALLS);
    SND::playSFX(SFX_TITLE_BABEL);
    setState(STATE_GONE);
}

void TitleShell::updateSliding()
{
    dustEmitter = Particle::Handler::runEmitter(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, NULL, NULL, NULL,
                                                NULL);
    if (position.x < LEFT_END) {
        position.x = LEFT_END;
        velH = 0;
        setState(STATE_HITTING);
    }
}

void TitleShell::updateAway()
{
    if (demo->state != TitleDemo::SHELL_COMES)
        return;
    velH = FX32(3.0625);
    lastRotation.x = 0;
    lastRotation.y = -0x4000;
    lastRotation.z = 0;
    setState(STATE_SLIDING);
}

s32 TitleShell::onUpdate()
{
    if (demo->paused)
        return true;
    timer++;
    updateHorizontalVelocityClamped();
    applyDirectionalVelocity3D();
    (this->*stateFunction)();
    rotation.y += SPIN;
    demo->brushFlowers(this);
    return true;
}

s32 TitleShell::onRender()
{
    if (demo->hidden)
        return true;
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateReversed(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

void TitleShell::onCleanupResources()
{
}

s32 TitleShell::onDestroy()
{
    return true;
}

bool TitleShell::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

void TitleShell::reset()
{
    position.x = START_X;
    position.y = GROUND_Y;
    position.z = 0;
    rotation.x = 0;
    rotation.y = -0x4000;
    rotation.z = 0;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    velH = 0;
    setState(STATE_AWAY);
}

s32 TitleShell::onCreate()
{
    return prepareResourcesSafe(0x40, Memory::gameHeapPtr);
}

Object* TitleShell::construct()
{
    return new TitleShell;
}
