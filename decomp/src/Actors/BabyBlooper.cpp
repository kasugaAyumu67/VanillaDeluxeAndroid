// ov025
#include "Actors/BabyBlooper.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x50B,
    FILE_MODEL = 0x50C
};

enum {                                      // animations
    ANIMATION_SWIM,
    ANIMATION_SINK
};

enum { BLINK_TIME = 48 };

const s8 BabyBlooper::swingSteps[2] = { 1, -1 };
const u8 BabyBlooper::startSwingCountsY[4] = { 0, 0, 1, 1 };
const u8 BabyBlooper::startSwingCountsX[4] = { 0, 1, 1, 0 };
const s8 BabyBlooper::startVelocitiesY[4] = { -8, 8, 8, -8 };
const s8 BabyBlooper::startVelocitiesX[4] = { 8, 8, -8, -8 };
const fx32 BabyBlooper::swingLimits[2] = { FX32(1), FX32(-1) };
const u8 BabyBlooper::bobOffsetsY[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1 };
const AcConfig BabyBlooper::acConfig = {
    { 0, 0, FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile BabyBlooper::profile = { BabyBlooper::construct, BABY_BLOOPER, 0xA9, NULL };

void BabyBlooper::onBlockHit() {}

void BabyBlooper::defeat(fx32, fx32, fx32, u8)
{
    permanentDestroy = true;
    destroy(permanentDestroy);
}

s32 BabyBlooper::onDestroy()
{
    activeCollider.unlink();
    return true;
}

void BabyBlooper::onCleanupResources() {}

s32 BabyBlooper::onRender()
{
    Vec3 place(position);
    place.y -= bobOffsetsY[Game::actorTimer >> 1 & 0xF] << 12;
    Vec3s angles(rotation);
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.matrix = Game::modelMatrix;
    applyFireballWiggle();
    model.draw(&wiggleScale);
    return true;
}

bool BabyBlooper::updateMain()
{
    updateState();
    if (lifeTimer < BLINK_TIME)
        visible = (lifeTimer & 2) != 0;
    destroyInactive(0);
    return true;
}

s32 BabyBlooper::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    properties = SURVIVES_GOAL | NO_GROUND_POUND | NO_SLIDING;
    direction = settings & SETTING_WAY;
    lifeTimer = (settings & SETTING_TIME) >> SETTING_TIME_SHIFT;
    swingCountX = startSwingCountsX[direction];
    swingCountY = startSwingCountsY[direction];
    velocity.x = startVelocitiesX[direction] << 8;
    velocity.y = -startVelocitiesY[direction] << 8;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    switchState(&BabyBlooper::swimState);
    return 1;
}

bool BabyBlooper::swimState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_SWIM, FrameCtrl::ONCE, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        lifeTimer--;
        if (lifeTimer == 0) {
            destroy(true);
            return true;
        }
        if ((Game::actorTimer & 7) == 0) {
            u32 odd = swingCountY & 1;
            velocity.y += -swingSteps[odd] << 8;
            if (velocity.y == -swingLimits[odd])
                swingCountY++;
            odd = swingCountX & 1;
            velocity.x += swingSteps[odd] << 8;
            if (velocity.x == swingLimits[odd])
                swingCountX++;
        }
        applyVelocity();
        model.update();
        if (model.finished()) {
            if (model.animID == ANIMATION_SWIM)
                model.init(ANIMATION_SINK, FrameCtrl::ONCE, FX32(0.5), 0);
            else
                model.init(ANIMATION_SWIM, FrameCtrl::ONCE, FX32(0.5), 0);
        }
    }
    return true;
}

bool BabyBlooper::updateState()
{
    return (this->*updateFunction)();
}

bool BabyBlooper::switchState(StateFunction function)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)();
    }
    return true;
}

bool BabyBlooper::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

Object* BabyBlooper::construct()
{
    return new BabyBlooper;
}
