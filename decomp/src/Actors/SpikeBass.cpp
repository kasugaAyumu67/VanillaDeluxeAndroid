// ov058
#include "Actors/SpikeBass.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x5E8,
    FILE_MODEL = 0x5E9
};

enum { SPLASH_1 = 0x10E, SPLASH_2 = 0x10F, SPLASH_3 = 0x113 };     // particles
enum { RIPPLE_STRENGTH = 2 };

#define SWIM_DEPTH FX32(16)                 // below the surface
#define EDGE_DISTANCE FX32(64)              // from the side of the picture, where it turns
#define SWIM_ACCEL FX32(0.0625)
#define DIVING_ACCEL FX32(0.078125)
#define JUMP_VELOCITY FX32(4.875)

enum { JUMP_COOLDOWN = 66 };

const fx32 SpikeBass::velocitiesX[2] = { FX32(2.5), FX32(-2.5) };
const AcConfig SpikeBass::acConfig = {
    { 0, 0, FX32(16), FX32(16) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile SpikeBass::profile = { SpikeBass::construct, 0x96, 0xAE, SpikeBass::loadResources };

inline void SpikeBass::turnTowardsVelocity(s16 step)
{
    s16 slope = Math::atan2(-velocity.y, velocity.x * unitDirection[direction]);
    Math::stepFx<s16>(rotation.x, slope, step);
}

s32 SpikeBass::onDestroy()
{
    if (settings & SETTING_SPAWNED) {
        StageEntity* spawner = (StageEntity*)ProcessManager::getObjectByID(spawnerGUID);
        if (spawner != NULL)
            spawner->cooldownA = 255;
    }
    return 1;
}

void SpikeBass::onCleanupResources()
{
}

s32 SpikeBass::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    applyFireballWiggle();
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

bool SpikeBass::updateMain()
{
    updateState();
    updateEffects();
    if (inactiveDestroyFlag)
        destroyInactive(0);
    else
        destroyInactive(INACTIVE_IN_VIEW);
    return true;
}

void SpikeBass::updateEffects()
{
    fx32 lastSurface = Stage::lastLiquidPosition[Game::localPlayerID];
    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    if ((lastPosition.y <= lastSurface && position.y > surface) || (position.y < surface && lastPosition.y >= lastSurface)) {
        Liquid::addRipple(position.x, RIPPLE_STRENGTH);
        Vec3 place(position.x, surface, position.z);
        Particle::Handler::createParticle(SPLASH_1, place);
        Particle::Handler::createParticle(SPLASH_2, place);
        Particle::Handler::createParticle(SPLASH_3, place);
        SND::playSFX(SFX_SPLASH, &position);
    }
}

s32 SpikeBass::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(2);
    scale.y = FX32(2);
    scale.z = FX32(2);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    turnCount = 0;
    diving = false;
    velocity.x = velocitiesX[direction];
    targetVelocity.x = velocity.x;
    switchState(&SpikeBass::swimState);
    return 1;
}

bool SpikeBass::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool SpikeBass::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

bool SpikeBass::jumpState()
{
    getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        velocity.y = JUMP_VELOCITY;
        targetVelV = -JUMP_VELOCITY;
        jumpStartVelocityX = velocity.x;
        velocity.x = unitDirection[direction] * FX32(2);
        accelV = FX32(-0.1875);
        updateStep++;
    } else if (updateStep == -1) {
        velocity.x = jumpStartVelocityX;
        targetVelV = 0;
        accelV = 0;
    } else {
        applyVelocity();
        updateVerticalVelocityClamped();
        turnTowardsVelocity(0x200);
        if (velocity.y < 0 && position.y + SWIM_DEPTH < Stage::liquidPosition[Game::localPlayerID]) {
            velocity.y = FX32(-1.5);
            diving = true;
            switchState(&SpikeBass::swimState);
            return true;
        }
        model.update();
    }
    return true;
}

bool SpikeBass::beginJumpState()
{
    Player* player = getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        accelV = FX32(-0.25);
        targetVelV = FX32(-2);
        updateStep++;
    } else if (updateStep != -1) {
        s8 playerID = player->linkedPlayerID;
        applyVelocity();
        updateVerticalVelocityClamped();
        position.x += Stage::cameraSpeed[playerID].x;
        if (position.y + SWIM_DEPTH > Stage::liquidPosition[Game::localPlayerID]) {
            switchState(&SpikeBass::jumpState);
            return true;
        }
        if (velocity.y == targetVelV)
            targetVelV = JUMP_VELOCITY;
        turnTowardsVelocity(0x400);
        model.update();
    }
    return true;
}

bool SpikeBass::swimState()
{
    if (updateStep == 0) {
        accelH = diving ? DIVING_ACCEL : SWIM_ACCEL;
        model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
        applyVelocity();
        updateHorizontalVelocity();
        position.x += Stage::cameraSpeed[playerID].x;
        fx32 surface = Stage::liquidPosition[Game::localPlayerID];
        if (position.y + SWIM_DEPTH < surface) {
            velocity.y += FX32(0.125);
            if (velocity.y > FX32(0.25))
                velocity.y = FX32(0.25);
        } else {
            position.y = surface - SWIM_DEPTH;
            velocity.y = 0;
            diving = false;
            accelH = SWIM_ACCEL;
        }

        if (!inactiveDestroyFlag && targetVelocity.x == velocity.x) {
            fx32 left = Stage::cameraX[playerID];
            if ((velocity.x > 0 && left + Stage::cameraWidth[playerID] - EDGE_DISTANCE < position.x)
                    || (velocity.x < 0 && left + EDGE_DISTANCE > position.x)) {
                targetVelocity.x = -targetVelocity.x;
                turnCount++;
                if (turnCount % 2 == 0)
                    jumpCooldown = JUMP_COOLDOWN;
            }
        }
        direction = getDirectionOf(velocity.x);

        // Around once it hardly moves the old way any more.
        if (targetVelocity.x > 0 && velocity.x > FX32(-0.125)) {
            rotation.y += 0x400;
            if (rotation.y > directionalRotationY[RIGHT])
                rotation.y = directionalRotationY[RIGHT];
        } else if (targetVelocity.x < 0 && velocity.x < FX32(0.125)) {
            rotation.y -= 0x400;
            if (rotation.y < directionalRotationY[LEFT])
                rotation.y = directionalRotationY[LEFT];
        }
        turnTowardsVelocity(0x180);
        model.update();
        if (jumpCooldown != 0) {
            jumpCooldown--;
            if (jumpCooldown == 0)
                switchState(&SpikeBass::beginJumpState);
        }
    }
    return true;
}

void SpikeBass::updateState()
{
    (this->*updateFunction)();
}

bool SpikeBass::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    prevUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* SpikeBass::construct()
{
    return new SpikeBass;
}
