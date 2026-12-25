// ov071
#include "Actors/PhantomHand.hpp"
#include "Actors/Podoboo.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x500,
    FILE_MODEL = 0x501
};

enum { PICTURE_FILES = 21 };                // of OAM::fileEntries

enum HandAnimation {
    ANIMATION_CHECK,                        // the target is right in front of it
    ANIMATION_WAIT
};

enum { BLEND_TIME = 10 };                   // frames

#define NEAR_DISTANCE FX32(32)
#define TARGET_RANGE FX32(96)

const ActorProfile PhantomHand::profile = { PhantomHand::construct, 0x98, 0xB0, PhantomHand::loadResources };

const fx32 PhantomHandsTarget::velocities[2] = { FX32(1), FX32(-1) };
const AcConfig PhantomHandsTarget::acConfig = {
    { 0, 0, FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL), 0, 0,
    damagePlayerCallback
};

const ActorProfile PhantomHandsTarget::profile = {
    PhantomHandsTarget::construct, 0x99, 0xB1, PhantomHandsTarget::loadResources
};

bool PhantomHand::mainState(void*)
{
    Vec3 target(Stage::phantomHandsTarget);
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        Vec2 distance(target.x - position.x, target.y - position.y);
        Math::lerp(rotation.y, (s16)(Math::atan2(-distance.y, -distance.x) - 0x4000), 16, 0x2000, 0x100);
        if (Stage::phantomHandsTargetEnabled && MATH_ABS(distance.x) < NEAR_DISTANCE) {
            if (model.currentAnimID != ANIMATION_CHECK)
                model.pushAnimation(ANIMATION_CHECK, BLEND_TIME, FrameCtrl::LOOPING, FX32(1), 0);
        } else if (model.currentAnimID != ANIMATION_WAIT) {
            model.pushAnimation(ANIMATION_WAIT, BLEND_TIME, FrameCtrl::LOOPING, FX32(1), 0);
        }
    }
    return true;
}

bool PhantomHand::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&PhantomHand::mainState, NULL);
    return (this->*updateFunction)(arg);
}

bool PhantomHand::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    lastUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool PhantomHand::updateMain()
{
    updateState(NULL);
    model.update();
    destroyInactive(INACTIVE_IN_VIEW);
    return true;
}

s32 PhantomHand::onRender()
{
    Vec3 drawPosition(position);
    Vec3s drawRotation(rotation);
    wrapPosition(drawPosition, &drawRotation, false);
    MTX::setTranslation(Game::modelMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    MTX::rotateY(Game::modelMatrix, drawRotation.y);
    MTX::rotateX(Game::modelMatrix, drawRotation.x);
    MTX::rotateZ(Game::modelMatrix, drawRotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

s32 PhantomHand::onCreate()
{
    u32 disableBit = settings & SETTING_DISABLE_BIT;
    if (disableBit != 0 && (1 << disableBit & Stage::phantomHandsDisableMask) != 0)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    rotation.x = 0x2000;
    position.z = FX32(-256);
    return 1;
}

bool PhantomHand::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, ANIMATION_WAIT, 0);
}

PhantomHand::~PhantomHand()
{
}

PhantomHand::PhantomHand() : updateFunction(NULL), lastUpdateFunction(NULL)
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
}

bool PhantomHand::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* PhantomHand::construct()
{
    return new PhantomHand;
}

bool PhantomHandsTarget::waitState(void*)
{
    if (functionStep == 0) {
        functionStep++;
        velocity.x = 0;
        velocity.y = 0;
        accelH = 0;
        accelV = 0;
        waitTimer = 60;
        visible = true;
    } else if (functionStep != -1) {
        if (Math::tick(waitTimer) == 0)
            switchState(&PhantomHandsTarget::moveState, NULL);
    }
    return true;
}

bool PhantomHandsTarget::moveState(void*)
{
    if (functionStep == 0) {
        functionStep++;
        targetVelocity.x = velocities[direction];
        accelH = FX32(0.0625);
        accelV = FX32(-0.0625);
        visible = false;
    } else if (functionStep != -1) {
        if (direction == LEFT) {
            if (left > position.x) {
                direction = RIGHT;
                targetVelocity.x = velocities[direction];
            }
        } else if (right < position.x) {
            direction = LEFT;
            targetVelocity.x = velocities[direction];
        }
    }
    return true;
}

bool PhantomHandsTarget::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&PhantomHandsTarget::moveState, NULL);
    return (this->*updateFunction)(arg);
}

bool PhantomHandsTarget::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        functionStep = -1;
        (this->*updateFunction)(arg);
    }
    lastUpdateFunction = updateFunction;
    updateFunction = function;
    functionStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool PhantomHandsTarget::updateMain()
{
    updateHorizontalVelocity();
    updateVerticalVelocityClamped();
    applyMovement();
    updateState(NULL);
    destroyInactive(0);
    Stage::phantomHandsTarget = position;
    Stage::phantomHandsTargetEnabled = true;
    return true;
}

void PhantomHandsTarget::damagePlayer(ActiveCollider&, Player& player)
{
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        switchState(&PhantomHandsTarget::waitState, NULL);
}

s32 PhantomHandsTarget::onRender()
{
    Vec3 drawPosition(position.x, position.y, 0);
    OAM::drawSprite(Podoboo::pictures[0], drawPosition.x, drawPosition.y, OAM::FLAGS_NONE, 0, 3, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
    return 1;
}

s32 PhantomHandsTarget::onCreate()
{
    left = position.x - TARGET_RANGE;
    right = position.x + TARGET_RANGE;
    top = position.y + FX32(8);
    bottom = position.y - FX32(8);
    accelH = FX32(0.0625);
    targetVelocity.x = velocities[direction];
    accelV = 0;
    targetVelV = 0;
    Stage::phantomHandsTarget = position;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    viewOffset.x = 0;
    viewOffset.y = 0;
    activeSize.x = 256;
    activeSize.y = 192;
    switchState(&PhantomHandsTarget::moveState, NULL);
    return 1;
}

bool PhantomHandsTarget::onPrepareResources()
{
    return true;
}

PhantomHandsTarget::~PhantomHandsTarget()
{
    Stage::phantomHandsTargetEnabled = false;
}

PhantomHandsTarget::PhantomHandsTarget() : updateFunction(NULL), lastUpdateFunction(NULL)
{
    direction = position.x >= getClosestPlayer(NULL, NULL)->getCenteredPosition().x ? LEFT : RIGHT;
    spawnPosition = position;
    unk42C = 1;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
}

bool PhantomHandsTarget::loadResources()
{
    OAM::loadFilesToVRAM(PICTURE_FILES);
    return true;
}

Object* PhantomHandsTarget::construct()
{
    return new PhantomHandsTarget;
}
