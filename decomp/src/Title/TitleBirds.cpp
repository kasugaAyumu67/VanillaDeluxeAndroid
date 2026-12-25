// ov009
#include "Title/TitleBirds.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define LEFT_END FX32(-32)
#define RIGHT_END FX32(288)

#define ENTRY_SPEED 0x733               // 0.45
#define SLOW_SPEED 0x333                // 0.2
#define FLEE_SPEED 0x14CD               // 1.3

enum File { FILE_ANIMATIONS = 0x5EE, FILE_MODEL };

TitleBirds* TitleBirds::instance;

const TitleBirds::Bird::Settings TitleBirds::Bird::settings[BIRD_COUNT] = {
    { 40, -30, 0x6500 },
    { 50, -40, -0x6000 }
};

const TitleBirds::Bird::StateFunction TitleBirds::Bird::stateFunctions[STATE_COUNT] = {
    &TitleBirds::Bird::updateAway,
    &TitleBirds::Bird::updateFlyingIn,
    &TitleBirds::Bird::updateFlying,
    &TitleBirds::Bird::updateFleeing
};

const ActorProfile TitleBirds::profile = { TitleBirds::construct, 0x139, 0x130, TitleBirds::loadResources };

// They don't go up and down in the same rhythm.
static inline void flutter(s16& angle)
{
    angle += (Net::getRandom() >> 16 & 0x7FF) + 0x100;
}

void TitleBirds::Bird::init(s32 birdNumber)
{
    const Settings* mine = &settings[birdNumber];
    state = STATE_AWAY;
    position.x = LEFT_END - FX32(mine->startX);
    position.y = FX32(mine->startY);
    position.z = 0;
    number = birdNumber;
    speed = ENTRY_SPEED;
    flutterSpeed = FX32(0.25);
    direction = 0x4000;
    flutterAngle = birdNumber * 0x4000;
    scale = FX32(0.75);
}

void TitleBirds::Bird::updateFleeing()
{
    Math::stepFx(direction, settings[number].fleeDirection, (s16)0x550);
    Math::stepFx(scale, (fx32)0, (fx32)10);
#ifdef NSMB_PC
    fx32 beyond = FX32(PC_value(PC_INTRO_BEYOND));
#else
    const fx32 beyond = 0;
#endif
    if (position.x > RIGHT_END + beyond || position.x < LEFT_END - beyond) {
        state = STATE_AWAY;
        speed = 0;
        flutterSpeed = 0;
    }
}

void TitleBirds::Bird::updateFlying()
{
    if (instance->demo->state == TitleDemo::LIGHTNING) {
        instance->model.setSpeed(FX32(0.5));
        state = STATE_FLEEING;
        speed = FLEE_SPEED;
        flutterAngle = 0x4000;
    } else {
        Math::stepFx(speed, (fx32)SLOW_SPEED, (fx32)4);
        flutter(flutterAngle);
    }
}

void TitleBirds::Bird::updateFlyingIn()
{
    if (instance->demo->state == TitleDemo::CLOUD_APPEARS) {
        state = STATE_FLYING;
        instance->model.setSpeed(FX32(0.5));
    } else {
        flutter(flutterAngle);
    }
}

void TitleBirds::Bird::updateAway()
{
    if (instance->demo->state == TitleDemo::WALK)
        state = STATE_FLYING_IN;
}

void TitleBirds::Bird::update()
{
    if (isSet(stateFunctions[state]))
        (this->*stateFunctions[state])();
    if (state != STATE_AWAY) {
        position.y += FX_Mul(FX_Sin(flutterAngle), flutterSpeed);
        position.x += FX_Mul(FX_Sin(direction), speed);
    }
}

bool TitleBirds::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATIONS, false);
    return true;
}

void TitleBirds::reset()
{
    model.init(0, FrameCtrl::LOOPING, FX32(0.25), 0);
    for (s32 i = 0; i < BIRD_COUNT; i++)
        birds[i].init(i);
}

s32 TitleBirds::onUpdate()
{
    if (demo->paused)
        return true;
    for (s32 i = 0; i < BIRD_COUNT; i++)
        birds[i].update();
    model.update();
    return true;
}

// One model for both.
s32 TitleBirds::onRender()
{
    if (demo->hidden)
        return true;
    for (s32 i = 0; i < BIRD_COUNT; i++) {
        const Bird& bird = birds[i];
        if (bird.state != Bird::STATE_AWAY) {
            Vec3 size(bird.scale, bird.scale, bird.scale);
            MTX::setTranslation(Game::modelMatrix, bird.position.x, bird.position.y, bird.position.z);
            MTX::rotateY(Game::modelMatrix, bird.direction);
            model.draw(Game::modelMatrix, &size);
        }
    }
    return true;
}

s32 TitleBirds::onDestroy()
{
    instance = NULL;
    return true;
}

bool TitleBirds::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0);
}

s32 TitleBirds::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return false;
    instance = this;
    reset();
    return true;
}

TitleBirds::Bird::~Bird()
{
}

TitleBirds::Bird::Bird()
{
    state = STATE_AWAY;
}

TitleBirds::~TitleBirds()
{
}

TitleBirds::TitleBirds()
{
    demo = NULL;
}

Object* TitleBirds::construct()
{
    return new TitleBirds;
}
