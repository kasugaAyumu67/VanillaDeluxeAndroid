// ov009
#include "Title/TitleBowserJr.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleFlower.hpp"
#include "Title/TitleHill.hpp"
#include "Title/TitleParticles.hpp"
#include "Title/TitleSounds.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define NO_MORE_STEPS 0xFFFF
#define GROUND_Y FX32(-160)
#ifdef NSMB_PC
#define LEFT_END (FX32(-32) - FX32(PC_value(PC_INTRO_BEYOND)))
#define RIGHT_END (FX32(288) + FX32(PC_value(PC_INTRO_BEYOND)))
#else
#define LEFT_END FX32(-32)
#define RIGHT_END FX32(288)
#endif

enum File { FILE_MODEL = 0x57E, FILE_ANIMATIONS = 0x581 };

const u16 TitleBowserJr::catchStepFrames[5] = { 7, 20, 30, 39, NO_MORE_STEPS };
const u16 TitleBowserJr::sneakStepFrames[7] = { 10, 40, 80, 113, 154, 185, NO_MORE_STEPS };

const ActorProfile TitleBowserJr::profile = { TitleBowserJr::construct, 0x132, 0x129, TitleBowserJr::loadResources };

const TitleBowserJr::StateFunction TitleBowserJr::stateFunctions[STATE_COUNT] = {
    &TitleBowserJr::updateAway,
    &TitleBowserJr::updateSneaking,
    &TitleBowserJr::updateCatching,
    &TitleBowserJr::updateCarryingLeft,
    &TitleBowserJr::updateOffLeft,
    &TitleBowserJr::updateCarryingRight,
    &TitleBowserJr::updateOffRight,
    &TitleBowserJr::updateOnHill
};

bool TitleBowserJr::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATIONS, false);
    return true;
}

void TitleBowserJr::setState(s32 newState)
{
    state = newState;
    dustEmitter = 0;
    stateFunction = stateFunctions[newState];
}

void TitleBowserJr::updateOnHill()
{
    hillAngle += TITLE_HILL_SPEED;
    if (hillAngle >= TITLE_HILL_END)
        hillAngle = TITLE_HILL_END;
    placeOnTitleHill(position, hillAngle);
}

void TitleBowserJr::updateOffRight()
{
    if (demo->state != TitleDemo::HILL_CHASE)
        return;
    hillAngle = 0x7400;
    scale.x = FX32(0.25);
    scale.y = FX32(0.25);
    scale.z = FX32(0.25);
    rotation.x = 0;
    rotation.y = -0x4000;
    rotation.z = 0;
    setState(STATE_ON_HILL);
}

void TitleBowserJr::updateCarryingRight()
{
    u16 frame = model.getFrame();
    if (frame == 3 || frame == 13)
        SND::playSFX(SFX_TITLE_BOWSER_JR_STEP, &position);
    dustEmitter = Particle::Handler::runEmitter(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL, NULL, NULL, NULL);
    if (position.x > RIGHT_END) {
        velH = 0;
        setState(STATE_OFF_RIGHT);
    }
}

void TitleBowserJr::updateOffLeft()
{
    if (demo->state != TitleDemo::CHASE)
        return;
    velH = FX32(2.375);
    accelH = 0;
    lastRotation.x = 0;
    lastRotation.y = 0x4000;
    lastRotation.z = 0;
    rotation.x = 0;
    rotation.y = 0x4000;
    rotation.z = 0;
    model.init(ANIMATION_CARRY, FrameCtrl::LOOPING, FX32(1), 0);
    setState(STATE_CARRYING_RIGHT);
}

void TitleBowserJr::updateCarryingLeft()
{
    if (position.x < LEFT_END) {
        velH = 0;
        setState(STATE_OFF_LEFT);
    }
}

void TitleBowserJr::updateCatching()
{
    if (catchStepFrames[stepIndex] == model.getFrame()) {
        SND::playSFX(SFX_TITLE_BOWSER_JR_STEP, &position);
        stepIndex++;
    }
    if (model.finished()) {
        velH = FX32(2.1875);
        lastRotation.x = 0;
        lastRotation.y = -0x4000;
        lastRotation.z = 0;
        setState(STATE_CARRYING_LEFT);
    }
}

void TitleBowserJr::updateSneaking()
{
    if (sneakStepFrames[stepIndex] == model.getFrame()) {
        SND::playSFX(SFX_TITLE_BOWSER_JR_STEP, &position);
        if (settings != 0 && stepIndex == 1)
            SND::playBGM(BGM_OPENING_DEMO_2, false);
        stepIndex++;
    }
    if (model.finished()) {
        demo->leftFlower->bend(this, TitleFlower::ANIMATION_BEND_LEFT);
        model.init(ANIMATION_CATCH, FrameCtrl::ONCE, FX32(1), 0);
        setState(STATE_CATCHING);
        demo->switchState(TitleDemo::KIDNAPPING);
        stepIndex = 0;
    }
}

void TitleBowserJr::updateAway()
{
    if (demo->state != TitleDemo::BOWSER_JR_COMES)
        return;
    position.x = FX32(64);
    model.init(ANIMATION_SNEAK, FrameCtrl::ONCE, FX32(1), 0);
    setState(STATE_SNEAKING);
    stepIndex = 0;
}

s32 TitleBowserJr::onUpdate()
{
    if (demo->paused)
        return true;
    updateHorizontalVelocityClamped();
    applyDirectionalVelocity3D();
    model.update();
    (this->*stateFunction)();
    if (state < STATE_OFF_RIGHT)
        demo->brushFlowers(this);
    return true;
}

s32 TitleBowserJr::onRender()
{
    if (demo->hidden)
        return true;
#ifdef NSMB_PC
    if (state == STATE_AWAY)            // beside the DS's screen, but in a wide view
        return true;
#endif
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateReversed(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.draw(Game::modelMatrix, &scale);
    return true;
}

void TitleBowserJr::onCleanupResources()
{
}

s32 TitleBowserJr::onDestroy()
{
    return true;
}

bool TitleBowserJr::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0);
}

void TitleBowserJr::reset()
{
    model.init(ANIMATION_CARRY, FrameCtrl::LOOPING, FX32(0.5), 0);
    position.x = FX32(-64);
    position.y = GROUND_Y;
    position.z = 0;
    rotation.x = 0;
    rotation.y = -0x8000;
    rotation.z = 0;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    velH = 0;
    accelH = 0;
    setState(STATE_AWAY);
}

s32 TitleBowserJr::onCreate()
{
    return prepareResourcesSafe(0x80, Memory::gameHeapPtr);
}

Object* TitleBowserJr::construct()
{
    return new TitleBowserJr;
}
