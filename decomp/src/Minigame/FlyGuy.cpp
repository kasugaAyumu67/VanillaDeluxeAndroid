// ov127
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/FlyGuy.hpp"
#include "Minigame/Games/JumpingBrothers.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/StompNumber.hpp"
#include "Minigame/VersusGame.hpp"
#include "Net/Net.hpp"

// The points that a player gets in the two versus games.

namespace Minigame {

// The hit area: a circle of RADIUS around the middle, for a scale of 1.
#define RADIUS FX32(18)
#define STOMPER_HEIGHT FX32(24)

#define NORMAL_SCALE FX32(1.25)         // of the model
#define SIDE_ANGLE 0x3000               // how far it turns to the side it flies to
#define TURN_SPEED 0x200
#define SCREEN_SIDE FX32(104)           // as far as the motions go to the left and to the right

static ModelFile flyGuyModelFile(0xDC00);
static DataFile flyGuyWaitFile(0xDC01);

static inline bool isVersusGame()
{
    u16 id = Scene::currentScene->id;
    return id == SCENE_VS_JUMPING_SUDDEN_DEATH || id == SCENE_VS_JUMPING_BROTHERS;
}

static inline void lookAhead(FlyGuy& flyGuy)
{
    if (flyGuy.velocity.x > 0)
        Math::stepFx<s16>(flyGuy.rotation.y, SIDE_ANGLE, TURN_SPEED);
    else
        Math::stepFx<s16>(flyGuy.rotation.y, -SIDE_ANGLE, TURN_SPEED);
}

bool FlyGuy::canBePushed()
{
    return !isInState(&FlyGuy::updateLeave) && !(isInState(&FlyGuy::updateEvade) && rotation.y != 0);
}

// From the Fly Guy to the nearest part of a stomper, whose position is that of its feet.
static inline Vec3 getDistance(const FlyGuy& flyGuy, Stomper* stomper, fx32 radius)
{
    Vec3 distance = Vec3::sub(*stomper->getPosition(), flyGuy.position);
    distance.y -= radius >> 1;
    if (distance.y < 0) {
        if (distance.y > -STOMPER_HEIGHT)
            distance.y = 0;
        else
            distance.y += STOMPER_HEIGHT;
    } else {
        if (distance.x > FX32(2))
            distance.x -= FX32(2);
        else if (distance.x < -FX32(2))
            distance.x += FX32(2);
        else
            distance.x = 0;
    }
    return distance;
}

static inline void beStomped(FlyGuy& flyGuy, Stomper* stomper)
{
    stomper->contact = Stomper::STOMPED;
    stomper->contactPosition = flyGuy.position;
    flyGuy.stomper = stomper->getPlayer();
    flyGuy.pop();
}

void FlyGuy::checkStompersOnEntry()
{
    fx32 radius = FX_Mul(scale, RADIUS);
    for (s32 i = 0; i < FlyGuys::stomperCount; i++) {
        if (!FlyGuys::stompers[i]->canStomp())
            continue;

        Vec3 distance = getDistance(*this, FlyGuys::stompers[i], radius);
        Vec3 relativeVelocity = Vec3::sub(*FlyGuys::stompers[i]->getVelocity(), velocity);
        if (Vec3::add(distance, relativeVelocity).length() > radius)
            continue;

        if (!distance.normalizeSafe())
            beStomped(*this, FlyGuys::stompers[i]);
        Vec3 up(0, FX32(1), 0);
        if (VEC_DotProduct(&up, &distance) > 0 && relativeVelocity.y < 0) {
            beStomped(*this, FlyGuys::stompers[i]);
            return;
        }
    }
}

void FlyGuy::checkStompers()
{
    fx32 radius = FX_Mul(scale, RADIUS);
    for (s32 i = 0; i < FlyGuys::stomperCount; i++) {
        // Every second frame from the last one on, so that none has an advantage.
        s32 index;
        if (Net::getPacketTick(Net::localAid) & 1)
            index = i;
        else
            index = FlyGuys::stomperCount - i - 1;
        if (!FlyGuys::stompers[index]->canStomp())
            continue;

        Vec3 distance = getDistance(*this, FlyGuys::stompers[index], radius);
        Vec3 relativeVelocity = Vec3::sub(*FlyGuys::stompers[index]->getVelocity(), velocity);
        if (Vec3::add(distance, relativeVelocity).length() > radius)
            continue;

        if (!distance.normalizeSafe()) {
            beStomped(*this, FlyGuys::stompers[index]);
            return;
        }
        Vec3 up(0, FX32(1), 0);
        if (VEC_DotProduct(&up, &distance) > 0) {
            beStomped(*this, FlyGuys::stompers[index]);
            return;
        }
        FlyGuys::stompers[index]->contact = Stomper::HURT;
        FlyGuys::stompers[index]->contactPosition = position;
    }
}

void FlyGuy::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

void FlyGuy::draw()
{
    if (isInState(&FlyGuy::updateHidden))
        return;
    Vec3 drawScale = Vec3::mul(modelScale, scale);
    model.draw(&drawScale);
}

void FlyGuy::update()
{
    (this->*updateFunction)();
    model.update();
    updateMatrix();
}

void FlyGuy::updateHidden()
{
}

void FlyGuy::hide()
{
    setState(&FlyGuy::updateHidden);
}

void FlyGuy::vanish()
{
    // Two mistakes of the game: size isn't the scale but its lowest bits, and the second part never gets it.
    SPLEmitter* smoke = Particle::Handler::createParticle(9, Vec3(position));
    SPLEmitter* smoke2 = Particle::Handler::createParticle(10, Vec3(position));
    fx16 size = scale << 12;
    if (smoke)
        smoke->baseScale = size;
    if (smoke2)
        smoke->baseScale = size;

    Math::stepFx<s32>(FlyGuys::flyingCount, 0, 1);
    Math::stepFx<s32>(FlyGuys::score, 9999, 1);

    if (FlyGuys::showScore) {
        u32 sceneID = Scene::currentScene->id;
        s32 x, y;
        if (position.y > 0) {
            Camera* camera = isVersusGame() ? VersusGameDouble3D::upperCamera : OnePlayerGameDouble3D::upperCamera;
            camera->project(position, &x, &y);
            y -= getScreenGap() + 192;
        } else {
            Camera* camera = isVersusGame() ? VersusGameDouble3D::lowerCamera : OnePlayerGameDouble3D::lowerCamera;
            camera->project(position, &x, &y);
        }
        y -= 32;
        if (isActionObject(sceneID))
            StompNumber::add(x << 12, y << 12, FlyGuys::score);
    }
    hide();
}

void FlyGuy::updatePop()
{
    if (phase < 0x4000) {
        phase += 0x400;
        modelScale.x = FX_Mul((FX_Sin(phase) >> 1) + FX32(1), NORMAL_SCALE);
        modelScale.y = FX_Mul((FX_Cos(phase) >> 1) + FX32(0.5), NORMAL_SCALE);
        modelScale.z = modelScale.x;
        return;
    }
    Sound::playSFXAt(Sound::SFX_MGS_KIERU, position.x + FX32(128));
    vanish();
}

void FlyGuy::pop()
{
    phase = 0;
    Sound::playSFXAt(Sound::SFX_MGS_MUGYU, position.x + FX32(128));
    if (isVersusGame()) {
        s32 x, y;
        VersusGameDouble3D::lowerCamera->project(position, &x, &y);
        Minigame::JumpingBrothers::addFlyGuyPoints(Vec2(x << 12, y << 12), stomper, 1);
    }
    setState(&FlyGuy::updatePop);
}

void FlyGuy::updateEvade()
{
    if (pushed) {
        Math::stepFx<fx32>(target.x, position.x, FX32(1));
        Math::stepFx<fx32>(target.y, position.y, FX32(1));
    }

    bool thereX = Math::stepFx<fx32>(position.x, target.x, MATH_ABS(velocity.x));
    bool thereY = Math::stepFx<fx32>(position.y, target.y, MATH_ABS(velocity.y));
    if (thereX)
        velocity.x = 0;
    if (thereY)
        velocity.y = 0;

    if (thereX && thereY && Math::stepFx<s16>(rotation.y, 0, TURN_SPEED) && Math::step<s16>(timer, 0, 1)) {
        // Who comes nearest on its way, if it goes on like now?
        Stomper* nearest = NULL;
        Vec3 nearestPlace;
        fx32 nearestDistance = FX32(32);
        for (s32 i = 0; i < FlyGuys::stomperCount; i++) {
            if (!FlyGuys::stompers[i]->canStomp())
                continue;
            Vec3 place(*FlyGuys::stompers[i]->getPosition());
            Vec3 toHere = Vec3::sub(position, place);
            Vec3 direction(*FlyGuys::stompers[i]->getVelocity());
            if (!direction.normalizeSafe())
                continue;
            fx32 way = VEC_DotProduct(&direction, &toHere);
            if (way > 0) {
                Vec3 nearPlace = Vec3::add(place, Vec3::mul(direction, way));
                fx32 distance = position.distance(nearPlace);
                if (distance < nearestDistance) {
                    nearestDistance = distance;
                    nearest = FlyGuys::stompers[i];
                    nearestPlace = nearPlace;
                }
            }
        }

        if (nearest) {
            Vec3 away = Vec3::sub(position, nearestPlace);
            if (!away.normalizeSafe())
                away = Vec3(FX32(1), 0, 0);
            target = Vec3::add(position, Vec3::mul(away, FX32(64)));
            if (target.x < -SCREEN_SIDE)
                target.x = -SCREEN_SIDE;
            else if (target.x > SCREEN_SIDE)
                target.x = SCREEN_SIDE;
            if (target.y < FX32(-168))
                target.y = FX32(-168);
            else if (target.y > FX32(160))
                target.y = FX32(160);

            Vec3 direction = Vec3::sub(target, position);
            fx32 length = VEC_Mag(&setup.velocity);
            if (direction.normalizeSafe()) {
                velocity = Vec3::mul(direction, length);
            } else {
                velocity.x = FX_Mul(length, FX32(0.70711));
                velocity.y = velocity.x;
            }
            timer = ((s32)(Net::getRandom12() * 45) >> 12) + 15;
        }
    } else {
        fx32 way = target.x - position.x;
        if (way > 0)
            Math::stepFx<s16>(rotation.y, SIDE_ANGLE, TURN_SPEED);
        else if (way < 0)
            Math::stepFx<s16>(rotation.y, -SIDE_ANGLE, TURN_SPEED);
    }
    checkStompers();
}

void FlyGuy::startEvade()
{
    rotation.y = 0;
    timer = ((s32)(Net::getRandom12() * 45) >> 12) + 15;
    target = position;
    velocity = setup.velocity;
    setState(&FlyGuy::updateEvade);
}

void FlyGuy::updateAroundBottomScreen()
{
    if ((velocity.x < 0 && position.x < -SCREEN_SIDE) || (velocity.x > 0 && position.x > SCREEN_SIDE)) {
        velocity.y = velocity.x;
        velocity.x = 0;
    }
    if ((velocity.y < 0 && position.y < FX32(-200)) || (velocity.y > 0 && position.y > FX32(-32))) {
        velocity.x = -velocity.y;
        velocity.y = 0;
    }
    position += velocity;
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startAroundBottomScreen()
{
    rotation.y = 0;
    velocity = setup.velocity;
    setState(&FlyGuy::updateAroundBottomScreen);
}

void FlyGuy::updateAroundTopScreen()
{
    if ((velocity.x < 0 && position.x < -SCREEN_SIDE) || (velocity.x > 0 && position.x > SCREEN_SIDE)) {
        velocity.y = -velocity.x;
        velocity.x = 0;
    }
    if ((velocity.y < 0 && position.y < FX32(32)) || (velocity.y > 0 && position.y > FX32(192))) {
        velocity.x = velocity.y;
        velocity.y = 0;
    }
    position += velocity;
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startAroundTopScreen()
{
    rotation.y = 0;
    velocity = setup.velocity;
    setState(&FlyGuy::updateAroundTopScreen);
}

static inline void turnTo(FlyGuy& flyGuy, fx32 x, fx32 y)
{
    flyGuy.target.x = x;
    flyGuy.target.y = y;
    flyGuy.velocity = Vec3::sub(flyGuy.target, flyGuy.position);
    flyGuy.velocity.normalize();
    flyGuy.velocity *= flyGuy.speed;
    flyGuy.phase = 0;
}

void FlyGuy::updateRisingLine()
{
    bool thereX = Math::stepFx<fx32>(position.x, target.x, MATH_ABS(velocity.x));
    bool thereY = Math::stepFx<fx32>(position.y, target.y, MATH_ABS(velocity.y));
    if (thereX && thereY && target.y == setup.minY)
        turnTo(*this, setup.maxX, setup.maxY);
    else if (thereX && thereY && target.y == setup.maxY)
        turnTo(*this, setup.minX, setup.minY);
    lookAhead(*this);
    checkStompers();
}

// Towards target, as fast as the setup says.
static inline void startLine(FlyGuy& flyGuy)
{
    flyGuy.velocity = Vec3::sub(flyGuy.target, flyGuy.position);
    if (flyGuy.velocity.normalizeSafe())
        flyGuy.velocity *= flyGuy.speed;
    else
        flyGuy.velocity = flyGuy.setup.velocity;
}

void FlyGuy::startRisingLine()
{
    velocity = setup.velocity;
    speed = velocity.length();
    rotation.y = 0;

    // First to the end that is further away.
    Vec3 upper(setup.maxX, setup.maxY, 0);
    Vec3 lower(setup.minX, setup.minY, 0);
    Vec3 toUpper = Vec3::sub(upper, position);
    fx32 upperDistance = toUpper.length();
    Vec3 toLower = Vec3::sub(lower, position);
    if (toLower.length() < upperDistance)
        target = upper;
    else
        target = lower;
    startLine(*this);
    setState(&FlyGuy::updateRisingLine);
}

void FlyGuy::updateFallingLine()
{
    bool thereX = Math::stepFx<fx32>(position.x, target.x, MATH_ABS(velocity.x));
    bool thereY = Math::stepFx<fx32>(position.y, target.y, MATH_ABS(velocity.y));
    if (thereX && thereY && target.y == setup.minY)
        turnTo(*this, setup.minX, setup.maxY);
    else if (thereX && thereY && target.y == setup.maxY)
        turnTo(*this, setup.maxX, setup.minY);
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startFallingLine()
{
    velocity = setup.velocity;
    speed = velocity.length();
    rotation.y = 0;

    Vec3 upper(setup.minX, setup.maxY, 0);
    Vec3 lower(setup.maxX, setup.minY, 0);
    Vec3 toUpper = Vec3::sub(upper, position);
    fx32 upperDistance = toUpper.length();
    Vec3 toLower = Vec3::sub(lower, position);
    if (toLower.length() < upperDistance)
        target = upper;
    else
        target = lower;
    startLine(*this);
    setState(&FlyGuy::updateFallingLine);
}

void FlyGuy::updateDiagonalBounds()
{
    if ((velocity.x < 0 && position.x < setup.place.x + setup.minX) ||
        (velocity.x > 0 && position.x > setup.place.x + setup.maxX))
        velocity.x = -velocity.x;
    if ((velocity.y < 0 && position.y < setup.place.y + setup.minY) ||
        (velocity.y > 0 && position.y > setup.place.y + setup.maxY))
        velocity.y = -velocity.y;
    position += velocity;
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startDiagonalBounds()
{
    velocity = setup.velocity;
    setState(&FlyGuy::updateDiagonalBounds);
}

void FlyGuy::updateTriangle()
{
    bool thereX = Math::stepFx<fx32>(position.x, target.x, MATH_ABS(velocity.x));
    bool thereY = Math::stepFx<fx32>(position.y, target.y, MATH_ABS(velocity.y));
    if (thereX && thereY && target.y == setup.minY)
        turnTo(*this, velocity.x > 0 ? setup.maxX : setup.minX, setup.maxY);
    else if (thereX && thereY && target.y == setup.maxY)
        turnTo(*this, (setup.minX + setup.maxX) >> 1, setup.minY);
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startTriangle()
{
    rotation.y = 0;
    velocity = setup.velocity;
    speed = velocity.length();

    // First to the nearest corner.
    Vec3 left(setup.minX, setup.maxY, 0);
    Vec3 right(setup.maxX, setup.maxY, 0);
    Vec3 bottom((setup.minX + setup.maxX) >> 1, setup.minY, 0);
    Vec3 toLeft = Vec3::sub(left, position);
    fx32 leftDistance = toLeft.length();
    Vec3 toRight = Vec3::sub(right, position);
    fx32 rightDistance = toRight.length();
    Vec3 toBottom = Vec3::sub(bottom, position);
    fx32 bottomDistance = toBottom.length();
    if (bottomDistance < rightDistance && bottomDistance < leftDistance)
        target = bottom;
    else if (rightDistance < leftDistance)
        target = right;
    else
        target = left;
    startLine(*this);
    setState(&FlyGuy::updateTriangle);
}

void FlyGuy::updateDiagonalBox()
{
    if (position.y < setup.place.y && velocity.y < 0) {
        velocity.y = -velocity.y;
        phase = 0;
    } else if (position.y > setup.place.y + FX32(96) && velocity.y > 0) {
        velocity.y = -velocity.y;
        phase = 0;
    }
    if (position.x < setup.place.x - FX32(96) && velocity.x < 0) {
        velocity.x = -velocity.x;
        phase = 0;
    } else if (position.x > setup.place.x + FX32(96) && velocity.x > 0) {
        velocity.x = -velocity.x;
        phase = 0;
    }
    position += velocity;
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startDiagonalBox()
{
    rotation.y = 0;
    velocity = setup.velocity;
    setState(&FlyGuy::updateDiagonalBox);
}

void FlyGuy::updateUpAndDown()
{
    if (position.y < setup.place.y + setup.minY && velocity.y < 0) {
        velocity.y = -velocity.y;
        phase = 0;
    } else if (position.y > setup.place.y + setup.maxY && velocity.y > 0) {
        velocity.y = -velocity.y;
        phase = 0;
    }
    position += velocity;
    checkStompers();
}

void FlyGuy::startUpAndDown()
{
    velocity.x = 0;
    velocity.y = FX32(0.5);
    velocity.z = 0;
    setState(&FlyGuy::updateUpAndDown);
    rotation.y = 0;
}

void FlyGuy::updateSideToSide()
{
    phase += 0x200;
    velocity.y = FX_Sin(phase) >> 3;
    position += velocity;
    if ((velocity.x < 0 && position.x < -SCREEN_SIDE) || (velocity.x > 0 && position.x > SCREEN_SIDE))
        velocity.x = -velocity.x;
    lookAhead(*this);
    checkStompers();
}

void FlyGuy::startSideToSide()
{
    velocity.x = FX32(0.5);
    velocity.y = 0;
    velocity.z = 0;
    setState(&FlyGuy::updateSideToSide);
}

void FlyGuy::updateHover()
{
    phase += 0x200;
    velocity.x = 0;
    velocity.y = FX_Sin(phase) >> 3;
    position.y += velocity.y;
    checkStompers();
}

void FlyGuy::startHover()
{
    rotation.y = 0;
    setState(&FlyGuy::updateHover);
}

void FlyGuy::updateLeave()
{
    phase += 0x200;
    velocity = Vec3::mul(Vec3::sub(target, position), FX32(0.0625));
    position += velocity;
    lookAhead(*this);
    if (MATH_ABS(velocity.x) < 0x20 && MATH_ABS(velocity.y) < 0x20)
        hide();
}

void FlyGuy::leave()
{
    if (isInState(&FlyGuy::updateHidden) || isInState(&FlyGuy::updatePop))
        return;

    static Vec3 toLeft(FX32(-256), 0, 0);
    static Vec3 toRight(FX32(256), 0, 0);
    if (position.x > 0)
        target = Vec3::add(position, toRight);
    else
        target = Vec3::add(position, toLeft);
    modelScale.x = NORMAL_SCALE;
    modelScale.y = NORMAL_SCALE;
    modelScale.z = NORMAL_SCALE;
    setState(&FlyGuy::updateLeave);
}

static inline void approachPlace(FlyGuy& flyGuy)
{
    flyGuy.velocity.x = FX_Mul(flyGuy.setup.place.x - flyGuy.position.x, FX32(0.0625));
    flyGuy.velocity.y = FX_Mul(flyGuy.setup.place.y - flyGuy.position.y, FX32(0.0625));
    flyGuy.velocity.z = FX_Mul(flyGuy.setup.place.z - flyGuy.position.z, FX32(0.0625));
    flyGuy.position += flyGuy.velocity;
}

static inline void startMotion(FlyGuy& flyGuy)
{
    flyGuy.position = flyGuy.setup.place;
    switch (flyGuy.setup.motion) {
    default:
    case FlyGuy::HOVER:
        flyGuy.startHover();
        break;
    case FlyGuy::SIDE_TO_SIDE:
        flyGuy.startSideToSide();
        break;
    case FlyGuy::UP_AND_DOWN:
        flyGuy.startUpAndDown();
        break;
    case FlyGuy::DIAGONAL_BOX:
        flyGuy.startDiagonalBox();
        break;
    case FlyGuy::TRIANGLE:
        flyGuy.startTriangle();
        break;
    case FlyGuy::DIAGONAL_BOUNDS:
        flyGuy.startDiagonalBounds();
        break;
    case FlyGuy::FALLING_LINE:
        flyGuy.startFallingLine();
        break;
    case FlyGuy::RISING_LINE:
        flyGuy.startRisingLine();
        break;
    case FlyGuy::AROUND_TOP_SCREEN:
        flyGuy.startAroundTopScreen();
        break;
    case FlyGuy::AROUND_BOTTOM_SCREEN:
        flyGuy.startAroundBottomScreen();
        break;
    case FlyGuy::EVADE:
        flyGuy.startEvade();
        break;
    }
}

void FlyGuy::updateEnter()
{
    phase += 0x200;
    approachPlace(*this);
    if (MATH_ABS(velocity.x) < 0x18 && MATH_ABS(velocity.y) < 0x18) {
        startMotion(*this);
        Sound::playSFXAt(Sound::SFX_MGS_HEIHOFLY, position.x + FX32(128));
    }

    Math::step<s16>(timer, 0, 1);
    if (timer == 1)
        Sound::playSFXAt(Sound::SFX_MGS_HEIHOFLY, position.x + FX32(128));

    if (velocity.length() < FX32(1))
        checkStompers();
    else
        checkStompersOnEntry();
}

void FlyGuy::enter(const Setup* setup)
{
    static Vec3 fromLeft(FX32(-256), 0, 0);
    static Vec3 fromRight(FX32(256), 0, 0);

    this->setup = *setup;
    position = this->setup.place;
    if (this->setup.place.x > 0)
        position += fromRight;
    else
        position += fromLeft;
    timer = 8;
    modelScale.x = NORMAL_SCALE;
    modelScale.y = NORMAL_SCALE;
    modelScale.z = NORMAL_SCALE;
    scale = this->setup.scale;
    rotation.y = 0;
    pushed = false;
    setState(&FlyGuy::updateEnter);
}

void FlyGuy::updateStart()
{
    phase += 0x200;
    approachPlace(*this);
    if (MATH_ABS(velocity.x) < 0x10 && MATH_ABS(velocity.y) < 0x10)
        startMotion(*this);

    Math::step<s16>(timer, 0, 1);
    if (timer == 1)
        Sound::playSFXAt(Sound::SFX_MGS_HEIHOFLY, position.x + FX32(128));
}

void FlyGuy::start(const Setup* setup)
{
    static Vec3 fromLeft(FX32(-256), 0, 0);
    static Vec3 fromRight(FX32(256), 0, 0);

    this->setup = *setup;
    position = this->setup.place;
    if (this->setup.place.x > 0)
        position += fromRight;
    else
        position += fromLeft;
    modelScale.x = NORMAL_SCALE;
    modelScale.y = NORMAL_SCALE;
    modelScale.z = NORMAL_SCALE;
    scale = this->setup.scale;
    rotation.y = 0;
    timer = 8;
    pushed = false;
    setState(&FlyGuy::updateStart);
}

bool FlyGuy::create()
{
    void* modelFile = flyGuyModelFile.load();
    void* waitFile = flyGuyWaitFile.load();
    if (!model.create(modelFile, waitFile, 0, 0, 0))
        return false;
    model.init(waitFile, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    NNS_G3dMdlSetMdlLightEnableFlagAll(model.data, 2);

    u16 sceneID = Scene::currentScene->id;
    if (sceneID == SCENE_BOUNCE_AND_TROUNCE || sceneID == SCENE_VS_JUMPING_BROTHERS) {
        NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 24));
        NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(20, 16, 24));
    }
    updateMatrix();
    hide();
    return true;
}

FlyGuy::~FlyGuy()
{
    flyGuyModelFile.release();
    flyGuyWaitFile.release();
}

FlyGuy::FlyGuy()
{
}

}
