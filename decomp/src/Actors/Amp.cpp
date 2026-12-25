// ov068
#include "Actors/Amp.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x4C0,
    FILE_MODEL = 0x4C1,
    FILE_EFFECT_MODEL = 0x4F9,
    FILE_EFFECT_ANIMATION = 0x4FA,
    FILE_EFFECT_PATTERN = 0x4FB
};

const AcConfig Amp::acConfig = {
    { 0, 0, FX32(10), FX32(10) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    0, 0, damagePlayerCallback
};

const ActorProfile Amp::profile = { construct, 0x6E, 0x80, loadResources };

s32 Amp::onDestroy()
{
    return true;
}

void Amp::onCleanupResources()
{
}

s32 Amp::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    place.y += bobPosition;
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    applyFireballWiggle();
    bodyModel.drawAt(Game::modelMatrix, &wiggleScale);
    if (isInState(&Amp::idleState))
        effectModel.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

void Amp::damagePlayer(ActiveCollider& self, Player& player)
{
    if (isInState(&Amp::idleState) && player.dealDamage(*this, 0, FX32(4), DAMAGE_ELECTRIC))
        switchState(&Amp::electrocuteState, NULL);
}

bool Amp::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 Amp::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    if (settings & SETTING_HALF_TILE_RIGHT)
        position.x += HALF_TILE;
    if (settings & SETTING_HALF_TILE_DOWN)
        position.y -= HALF_TILE;
    activeSize.x = 336;
    activeSize.y = 336;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 48;
    renderSize.y = 48;
    backLayer = settings & SETTING_BACK_LAYER;
    position.z = layerPosition[backLayer];
    currentAcConfig = acConfig;
    activeCollider.init(this, currentAcConfig, 0);
    activeCollider.link();
    activeCollider.layerID = layerFlag[backLayer];
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    bobTimer = 0;
    bobPosition = 0;
    rotation.y = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    switchState(&Amp::idleState, NULL);
    return true;
}

bool Amp::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!bodyModel.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!effectModel.create(FS::Cache::getFile(FILE_EFFECT_MODEL), 0, 0))
        return false;
    if (!effectPattern.createCtrl(&effectModel.renderObj, FS::Cache::getFile(FILE_EFFECT_PATTERN), 0, effectModel.texture))
        return false;
    if (!effectAnimation.create(&effectModel.renderObj, FS::Cache::getFile(FILE_EFFECT_ANIMATION), 0, NULL))
        return false;
    return true;
}

bool Amp::electrocuteState(void* arg)
{
    if (updateStep == 0) {
        bodyModel.init(ANIMATION_SHOCK, FrameCtrl::ONCE, FX32(0.5), 0);
        freezeTimer = SHOCK_TIME;
        SND::playSFX(SFX_SHOCK, &position);
        updateStep++;
    } else if (updateStep != -1) {
        updateBobbing();
        bodyModel.update();
        if (bodyModel.finished()) {
            freezeTimer--;
            if (freezeTimer == 0)
                switchState(&Amp::idleState, NULL);
        }
    }
    return true;
}

bool Amp::idleState(void* arg)
{
    if (updateStep == 0) {
        bodyModel.init(ANIMATION_IDLE, FrameCtrl::LOOPING, FX32(0.5), 0);
        effectPattern.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateBobbing();
        bodyModel.update();
        effectPattern.update();
        effectAnimation.setFrame(effectPattern.frameController.currentFrame);
    }
    return true;
}

void Amp::updateBobbing()
{
    bobTimer++;
    if (bobTimer & 0x20)
        bobPosition -= FX32(0.125);
    else
        bobPosition += FX32(0.125);
}

void Amp::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Amp::idleState, NULL);
    (this->*updateFunction)(arg);
}

bool Amp::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool Amp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_EFFECT_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_EFFECT_PATTERN, false);
    FS::Cache::loadFile(FILE_EFFECT_ANIMATION, false);
    return true;
}

Object* Amp::construct()
{
    return new Amp;
}
