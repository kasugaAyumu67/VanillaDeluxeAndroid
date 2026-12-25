// ov009
#include "Title/TitleToads.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"

#define DOOR_X FX32(192)
#define DOOR_Y FX32(-138)

// The hill they are on, nearly TitleHill's.
#define HILL_X FX32(187)
#define HILL_Y FX32(-383)
#define HILL_RADIUS 246
#define LOWEST_Y FX32(-146)

#define FULL_SCALE 0x11F                // 0.07
#define SCALE_STEP 0x29                 // 0.01
#define RUN_SPEED 0x4CD                 // 0.3
#define HOP_SPEED 0x11F
#define TURN_SPEED 0x222

enum File { FILE_ANIMATIONS = 0x570, FILE_MODEL };

TitleToads* TitleToads::instance;

const TitleToads::Toad::Settings TitleToads::Toad::settings[TOAD_COUNT] = {
    { 164, -128, 168, -141, 30 },
    { 210, -128, 197, -140, 35 },
    { 170, -135, 168, -146, 25 },
    { 147, -131, 150, -144, 20 },
    { 170, -128, 174, -146, 20 }
};

const TitleToads::Toad::StateFunction TitleToads::Toad::stateFunctions[STATE_COUNT] = {
    &TitleToads::Toad::updateHidden,
    &TitleToads::Toad::updateComingOut,
    &TitleToads::Toad::updateRunningAbout,
    &TitleToads::Toad::updateCalling
};

const ActorProfile TitleToads::profile = { TitleToads::construct, 0x136, 0x12D, TitleToads::loadResources };

void TitleToads::Toad::init(s32 toadNumber)
{
    const Settings* mine = &settings[toadNumber];
    state = STATE_HIDDEN;
    position.x = FX32(mine->startX);
    position.y = FX32(mine->startY);
    position.z = FX32(-100);
    scale = 0x66;
    timer = 0;
    moveTimer = 0;
    number = toadNumber;
    move = MOVE_HOP_ALONG;
    side = 1;
    tilt = 0;
    targetTilt = 0x2000;
}

void TitleToads::Toad::keepOnHill()
{
    if (position.y < LOWEST_Y) {
        position.y = LOWEST_Y;
        return;
    }
    fx32 x = position.x - HILL_X;
    fx32 y = position.y - HILL_Y;
    fx32 highest = FX32(HILL_RADIUS * HILL_RADIUS) - FX_Mul(x, x);      // its square
    if (FX_Mul(y, y) > highest)
        position.y = FX_Sqrt(highest) + HILL_Y;
}

void TitleToads::Toad::keepInFront()
{
    if (position.x < FX32(120))
        position.x = FX32(120);
    else if (position.x > FX32(195))
        position.x = FX32(195);
}

void TitleToads::Toad::startOneOf(s32 move1, s32 move2, fx32 velocity, bool chooseSide)
{
    start(Net::getRandom() >> 16 & 1 ? move1 : move2, velocity);
    if (chooseSide)
        side = Net::getRandom() >> 16 & 1 ? 1 : -1;
}

void TitleToads::Toad::start(s32 newMove, fx32 velocity)
{
    move = newMove;
    moveTimer = 0;
    hopVelocity = velocity;
    floorY = position.y;
}

bool TitleToads::Toad::updateHop()
{
    fx32 step = hopVelocity * moveTimer - (gravity * (moveTimer * moveTimer) >> 1);
    position.y += step;
    if (step < 0 && position.y < floorY) {
        position.y = floorY;
        return true;
    }
    return false;
}

s16 TitleToads::Toad::getHeading(const Vec3& from, const Vec3& to)
{
    return Math::atan2(to.x - from.x, to.y - from.y);
}

void TitleToads::Toad::updateCalling()
{
    switch (move) {
    case MOVE_WAVE:
        if (Math::stepFx(heading, (s16)0x1000, (s16)TURN_SPEED)) {
            if (Math::stepFx(tilt, targetTilt, (s16)0x500))
                targetTilt = -targetTilt;
            if (timer > waitFrames) {
                for (s32 i = 0; i < TOAD_COUNT; i++) {
                    if (instance->toads[i].state == STATE_RUNNING_ABOUT)
                        return;
                }
                timer = 0;
                move = MOVE_GO_HOME;
                instance->model.setSpeed(FX32(1));
                tilt = 0;
            }
            timer++;
        } else {
            addSine(position.x, side * 0x19A, heading);
            keepInFront();
        }
        break;
    case MOVE_GO_HOME: {
        Vec3 door(DOOR_X, DOOR_Y, FX32(1));
        fx32 speed = FX32(settings[number].speed) / 100;
        homeHeading = getHeading(position, door);
        Math::stepFx(heading, homeHeading, (s16)TURN_SPEED);
        bool there = true;
        if (position.x < DOOR_X - FX32(5) || position.x > DOOR_X + FX32(5)) {
            addSine(position.x, speed, heading);
            there = false;
        }
        if (position.y < DOOR_Y) {
            position.y += 0x19A;
            there = false;
        }
        if (there) {
            state = STATE_HIDDEN;
            timer = 0;
            moveTimer = 0;
        }
        break;
    }
    }
    keepOnHill();
}

void TitleToads::Toad::updateRunningAbout()
{
    switch (move) {
    case MOVE_HOP:
        if (updateHop() && moveTimer > 30)
            startOneOf(MOVE_RUN_AROUND, MOVE_RUN_ASIDE, 0, true);
        break;
    case MOVE_HOP_ALONG:
        addCosine(position.x, RUN_SPEED, heading);
        if (updateHop() && moveTimer > 60)
            startOneOf(MOVE_RUN_AROUND, MOVE_RUN_ASIDE, 0, true);
        break;
    case MOVE_RUN_AROUND: {
        fx32 speed = side * RUN_SPEED;
        addSine(position.x, speed, heading);
        addCosine(position.y, speed, heading);
        keepOnHill();
        if (moveTimer > 25)
            startOneOf(MOVE_HOP, MOVE_HOP_ALONG, HOP_SPEED, false);
        break;
    }
    case MOVE_RUN_ASIDE:
        addSine(position.x, side * FX32(0.5), heading);
        keepOnHill();
        if (moveTimer > 25)
            startOneOf(MOVE_HOP, MOVE_HOP_ALONG, 0x171, false);
        break;
    }
    keepInFront();

    if (instance->demo->state >= TitleDemo::CHASE) {
        if (timer > waitFrames && moveTimer == 0) {
            timer = 0;
            state = STATE_CALLING;
            move = MOVE_WAVE;
            heading = 0x4000;
            waitFrames = (u8)(Net::getRandom() >> 16) + 60;
            side = side == 1 ? -1 : 1;
            instance->model.setSpeed(FX32(2));
        }
        timer++;
    }
    heading += 0x666;
    moveTimer++;
}

void TitleToads::Toad::updateComingOut()
{
    Math::lerpFx32(position.x, FX32(settings[number].x), FX32(10), RUN_SPEED);
    if (updateHop()) {
        state = STATE_RUNNING_ABOUT;
        gravity = 0x29;
        timer = 0;
        start(MOVE_HOP, HOP_SPEED);
        waitFrames = (u8)(Net::getRandom() >> 16);
    }
    Math::stepFx(scale, (fx32)FULL_SCALE, (fx32)SCALE_STEP);
    moveTimer++;
}

void TitleToads::Toad::updateHidden()
{
    if (instance->demo->state != TitleDemo::LIGHTNING)
        return;
    timer++;
    if (timer <= number * 15 + 8)
        return;
    state = STATE_COMING_OUT;
    gravity = 0x10;
    timer = 0;
    start(MOVE_HOP_ALONG, 0x87);
    floorY = FX32(settings[number].y);
}

void TitleToads::Toad::update()
{
    if (isSet(stateFunctions[state]))
        (this->*stateFunctions[state])();
}

bool TitleToads::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATIONS, false);
    return true;
}

void TitleToads::reset()
{
    model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    for (s32 i = 0; i < TOAD_COUNT; i++)
        toads[i].init(i);
}

s32 TitleToads::onUpdate()
{
    if (demo->paused)
        return true;
    for (s32 i = 0; i < TOAD_COUNT; i++)
        toads[i].update();
    model.update();
    return true;
}

// One model for all.
s32 TitleToads::onRender()
{
    if (demo->hidden)
        return true;
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        const Toad& toad = toads[i];
        if (toad.state != Toad::STATE_HIDDEN) {
            Vec3 size(toad.scale, toad.scale, toad.scale);
            MTX::setTranslation(Game::modelMatrix, toad.position.x, toad.position.y, toad.position.z);
            MTX::rotateZ(Game::modelMatrix, toad.tilt);
            MTX::rotateY(Game::modelMatrix, toad.heading);
            model.draw(Game::modelMatrix, &size);
        }
    }
    return true;
}

s32 TitleToads::onDestroy()
{
    instance = NULL;
    return true;
}

bool TitleToads::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATIONS), 0, 0, 0);
}

s32 TitleToads::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return false;
    instance = this;
    reset();
    return true;
}

TitleToads::Toad::~Toad()
{
}

TitleToads::Toad::Toad()
{
    state = STATE_HIDDEN;
}

TitleToads::~TitleToads()
{
}

TitleToads::TitleToads()
{
    demo = NULL;
}

Object* TitleToads::construct()
{
    return new TitleToads;
}

void TitleToads::Toad::addCosine(fx32& value, fx32 factor, s16 angle)
{
    value += FX_Mul(FX_Cos(angle), factor);
}

void TitleToads::Toad::addSine(fx32& value, fx32 factor, s16 angle)
{
    value += FX_Mul(FX_Sin(angle), factor);
}
