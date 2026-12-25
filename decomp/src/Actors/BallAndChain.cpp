// ov101
#include "Actors/BallAndChain.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x552,
    FILE_MODEL = 0x553
};

#define BALL_RADIUS FX32(16)
#define HITBOX_LOWER FX32(3)                // than the ball

const s16 BallAndChain::turnSpeeds[2] = { 0x80, -0x80 };
const fx32 BallAndChain::placeDistances[PLACE_COUNT] = { FX32(72), FX32(32) };
const s16 BallAndChain::startAngles[4] = { 0, 0x4000, -0x8000, -0x4000 };
const AcConfig BallAndChain::acConfig = {
    { 0, 0, BALL_RADIUS, BALL_RADIUS }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL), 0, 0,
    damagePlayerCallback
};

const ActorProfile BallAndChain::profile = { BallAndChain::construct, 0x82, 0x94, BallAndChain::loadResources };

void BallAndChain::updatePlaces()
{
    fx16 cosine = FX_Cos(rotation.z);
    fx16 sine = FX_Sin(rotation.z);
    fx32 ballX = FX_Mul(placeDistances[0], cosine);
    fx32 ballY = FX_Mul(placeDistances[0], sine);
    activeCollider.config.rect.x = ballX;
    activeCollider.config.rect.y = ballY - HITBOX_LOWER;
    places[0].x = position.x + ballX;
    places[0].y = position.y + ballY;
    places[1].x = position.x + FX_Mul(placeDistances[1], cosine);
    places[1].y = position.y + FX_Mul(placeDistances[1], sine);
}

bool BallAndChain::turnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        rotation.z += turnSpeed;
        updatePlaces();
    }
    return true;
}

bool BallAndChain::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&BallAndChain::turnState, NULL);
    return (this->*updateFunction)(arg);
}

bool BallAndChain::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool BallAndChain::updateMain()
{
    updateState(NULL);
    model.update();
    destroyInactive(0);
    return true;
}

s32 BallAndChain::onRender()
{
    Vec3 fullScale(FX32(1), FX32(1), FX32(1));
    Vec3 place = position;
    Vec3s angles = rotation;
    wrapPosition(place, &angles, false);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    model.drawAt(Game::modelMatrix, &fullScale);
    return 1;
}

s32 BallAndChain::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 176;
    activeSize.y = 176;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 176;
    renderSize.y = 176;
    turnSpeed = turnSpeeds[(settings & SETTING_CLOCKWISE) >> SETTING_CLOCKWISE_SHIFT];
    rotation.z = startAngles[settings & SETTING_START_ANGLE];
    for (s32 i = 0; i < PLACE_COUNT; i++)
        places[i].z = position.z;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    updatePlaces();
    return 1;
}

bool BallAndChain::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

BallAndChain::~BallAndChain()
{
}

BallAndChain::BallAndChain()
{
    updateFunction = NULL;
    lastFunction = NULL;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
}

bool BallAndChain::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* BallAndChain::construct()
{
    return new BallAndChain;
}
