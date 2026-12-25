// ov017
#include "Actors/Lakithunder.hpp"
#include "Actors/BossKey.hpp"
#include "Actors/Spiny.hpp"
#include "Game/Game.hpp"
#include "Game/StageZoom.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x5E4,
    FILE_MODEL = 0x5E5
};

enum { BLINK_TIME = 8 };

const s16 Lakithunder::lookAngles[2] = { 0x4000, -0x4000 };
const CollisionMgr::LineSensorH Lakithunder::bottomSensor(CollisionMgr::SENSOR_LINE, FX32(-14), FX32(14), FX32(-8));
const CollisionMgr::LineSensorV Lakithunder::sideSensor(CollisionMgr::SENSOR_LINE, FX32(8), 0, FX32(16));
const AcConfig Lakithunder::acConfig = {
    { 0, FX32(6), FX32(14), FX32(10) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const ActorProfile Lakithunder::profile = { Lakithunder::construct, 0x81, 0x93, Lakithunder::loadResources };

const Lakithunder::StateFunction Lakithunder::sWaitState = &Lakithunder::waitState;
const Lakithunder::StateFunction Lakithunder::sIntroLightningState = &Lakithunder::introLightningState;
const Lakithunder::StateFunction Lakithunder::sAppearState = &Lakithunder::appearState;
const Lakithunder::StateFunction Lakithunder::sHurtState = &Lakithunder::hurtState;
const Lakithunder::StateFunction Lakithunder::sSwoopState = &Lakithunder::swoopState;
const Lakithunder::StateFunction Lakithunder::sIntroEndState = &Lakithunder::introEndState;
const Lakithunder::StateFunction Lakithunder::sDefeatedState = &Lakithunder::defeatedState;
const Lakithunder::StateFunction Lakithunder::sRollState = &Lakithunder::rollState;
const Lakithunder::StateFunction Lakithunder::sSquashedState = &Lakithunder::squashedState;
const Lakithunder::StateFunction Lakithunder::sStunnedState = &Lakithunder::stunnedState;
const Lakithunder::StateFunction Lakithunder::sLightningState = &Lakithunder::lightningState;
const Lakithunder::StateFunction Lakithunder::sThrowState = &Lakithunder::throwState;
const Lakithunder::StateFunction Lakithunder::sThrowPauseState = &Lakithunder::throwPauseState;
const Lakithunder::StateFunction Lakithunder::sHoverState = &Lakithunder::hoverState;

void Lakithunder::postRender3D()
{
    model.getNodePosition(NODE_RIGHT_HAND, handPosition);
    handPosition.y -= FX32(4);
    model.getNodePosition(NODE_HEAD, headPosition);
}

bool Lakithunder::updateMain()
{
    if (squashTimer != 0)
        squashTimer--;
    if (bumpCooldown != 0)
        bumpCooldown--;
    if (linkTimer != 0)
        linkTimer--;
    if (blinkTimer != 0)
        blinkTimer--;
    if (invincibleTimer != 0) {
        invincibleTimer--;
        if (invincibleTimer == 1) {
            hitByFireball = false;
            fogFlag = false;
            if (!isInState(sRollState) && !isInState(sDefeatedState))
                activeCollider.link();
        }
        updateBlinking();
    }
    if (linkTimer == 1)
        activeCollider.link();
    updateState();
    if (isWatched) {
        Vec3 place = position;
        Game::setPlayerLookAtPosition(place);
        Game::setPlayerLookingAtTarget(true);
    }
    if (keptInView) {
        Stage::addZoomPoint(position.x);
        statusFlags &= ~STATUS_UNK4;
    }
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 Lakithunder::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    s32 distanceX;
    s32 distanceY;
    getClosestPlayer(&distanceX, &distanceY);
    direction = getDirectionOf(distanceX);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    visible = false;
    forceRender = true;
    attackIndex = 0;
    boltHitPlayer = false;
    spiniesThrown = 0;
    interruptedFunction = NULL;
    linkTimer = 0;
    hitByFireball = false;
    lastAnimation = 0;
    groundY = 0;
    keptInView = false;
    groundPoundCount = 0;
    stompCount = 0;
    stompResult = STOMP_RESULT_NONE;
    isWatched = false;
    cloudEmitterID = 0;
    for (s32 i = 0; i < 2; i++) {
        chargeEmitterIDs[i] = 0;
        dischargeEmitterIDs[i] = 0;
        burnEmitterIDs[i] = 0;
    }
    rotation.y = lookAngles[direction];
    activeSize.x = 48;
    activeSize.y = 48;
    viewOffset.x = 0;
    viewOffset.y = 24;
    renderSize.x = 48;
    renderSize.y = 48;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(8);
    renderOffset.x = 0;
    renderOffset.y = 0;
    accelV = FX32(-0.1875);
    spawnY = position.y;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    collisionType = COLLISION_UNK1;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    switchState(sWaitState);
    return 1;
}

bool Lakithunder::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

void Lakithunder::updateBlinking()
{
    if (blinkTimer != 0 || invincibleTimer <= 1)
        return;
    blinkOff = (blinkOff + 1) & 1;
    fogFlag = !blinkOff;
    blinkTimer = BLINK_TIME;
}

bool Lakithunder::updateState()
{
    if (updateFunction == NULL)
        switchState(sWaitState);
    return (this->**updateFunction)();
}

void Lakithunder::resumeState(const StateFunction* function)
{
    updateFunction = function;
}

bool Lakithunder::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Lakithunder::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    Spiny::loadResources();
    BossKey::loadResources();
    return true;
}

Object* Lakithunder::construct()
{
    return new Lakithunder;
}
