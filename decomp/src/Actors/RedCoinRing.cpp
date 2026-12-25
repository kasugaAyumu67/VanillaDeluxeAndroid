// ov054
#include "Actors/RedCoinRing.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_RING_MODEL = 0x5A5, FILE_RING_PATTERN = 0x5A6 };
enum { SFX_RED_RING = 0x17F };
enum { POINTS_1000 = 4 };                   // of StageEntity::regularPoints

#define RING_SCALE FX32(2)
#define RING_CENTER FX32(24)
#define RING_Z FX32(256)
#define SHRINK_STEP FX32(0.0703125)
#define TURN_STEP 0x400                     // as long as it waits
#define SPIN_SPEED_START 0xD00
#define SPIN_SPEED_END 0x300
#define SPIN_BRAKE 0x20
#define SPIN_START_TIME 9

const RedCoinRing::StateFunction RedCoinRing::waitCollectFunction = &RedCoinRing::waitCollectState;
const RedCoinRing::StateFunction RedCoinRing::collectedFunction = &RedCoinRing::collectedState;
const ActorProfile RedCoinRing::profile = { RedCoinRing::construct, 0x97, 0xAF, RedCoinRing::loadResources };

s32 RedCoinRing::onDestroy()
{
    return 1;
}

void RedCoinRing::onCleanupResources()
{
}

s32 RedCoinRing::onRender()
{
    Vec3 drawn = position;
    drawn.y += centerOffset.y;
    Vec3s turned = rotation;
    wrapPosition(drawn, &turned, true);
    MTX::setTranslation(Game::modelMatrix, drawn.x, drawn.y, drawn.z);
    MTX::rotateY(Game::modelMatrix, turned.y);
    MTX::rotateZ(Game::modelMatrix, turned.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool RedCoinRing::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 RedCoinRing::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    if (ObjectMemory::load(position.x, position.y) != 0)
        return 0;
    if (settings & SETTING_HALF_TILE_RIGHT)
        position.x += FX32(8);
    direction = getHorizontalDirectionToPlayer(position);
    scale.x = RING_SCALE;
    scale.y = RING_SCALE;
    scale.z = RING_SCALE;
    centerOffset.y = RING_CENTER;
    rotation.y = directionalRotationY[direction];
    position.z = RING_Z;
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        updateDistance(i);
        saveDistance(i);
    }
    animation.setFrame(FX32(1));
    switchState(waitCollectFunction);
    return 1;
}

void RedCoinRing::updateDistance(u32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    if (player == NULL) {
        distances[playerID].x = 0x7FFFFFFF;
        distances[playerID].y = 0x7FFFFFFF;
        return;
    }
    distances[playerID].x = player->position.x + player->centerOffset.x;
    distances[playerID].x &= Game::wrapX;
    distances[playerID].x -= position.x + centerOffset.x;
    distances[playerID].y = player->position.y + player->centerOffset.y - (position.y + centerOffset.y);
}

bool RedCoinRing::checkCollided(u32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    fx32 rangeX = FX32(16);
    fx32 rangeY = FX32(24);
    if (player->isMega()) {
        rangeX += FX32(16);
        rangeY += FX32(16);
    }
    if (MATH_ABS(distances[playerID].x) > rangeX)
        return false;
    return MATH_ABS(distances[playerID].y) <= rangeY;
}

bool RedCoinRing::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_RING_MODEL), 0, 0))
        return false;
    if (!animation.create(&model.renderObj, FS::Cache::getFile(FILE_RING_PATTERN), 0, model.texture))
        return false;
    animation.init(0, 0);
    return true;
}

bool RedCoinRing::loadResources()
{
    FS::Cache::loadFile(FILE_RING_MODEL, false);
    FS::Cache::loadFile(FILE_RING_PATTERN, false);
    return true;
}

bool RedCoinRing::collectedState()
{
    if (updateStep == 0) {
        permanentDestroy = true;
        spinSpeed = unitDirection[direction ^ 1] * SPIN_SPEED_START;
        spinTimer = SPIN_START_TIME;
        updateStep++;
    } else if (updateStep != -1) {
        if (permanentDestroy) {
            fx32 newScale = scale.x - SHRINK_STEP;
            if (newScale < 0) {
                destroy(permanentDestroy);
                return true;
            }
            scale.x = newScale;
            scale.y = newScale;
            scale.z = newScale;
        }
        rotation.y += spinSpeed;
        if (spinTimer != 0)
            spinTimer--;
        else
            easeRotation(spinSpeed, unitDirection[direction ^ 1] * SPIN_SPEED_END, SPIN_BRAKE);
    }
    return true;
}

void RedCoinRing::easeRotation(s16& speed, s16 target, s16 step)
{
    s32 next = speed;
    if (next < target) {
        next += step;
        if (next > target)
            next = target;
    } else if (next > target) {
        next -= step;
        if (next < target)
            next = target;
    }
    speed = next;
}

inline void RedCoinRing::collect(u32 playerID)
{
    ObjectMemory::store(position.x, position.y, 1);
    SND::playSFX(SFX_RED_RING, &position);
    getScorePointsRegular(POINTS_1000, 0, centerOffset.y + lastDistances[playerID].y + FX32(24), playerID);

    u8 forever = settings >> SETTING_FOREVER_SHIFT & 0xF;
    if (events.first != 0) {
        u8 eventOff = settings >> SETTING_EVENT_OFF_SHIFT & 0xF;
        setTimedEvent(events.first - 1, forever ? 0 : RED_COIN_TIME / 10, eventOff ^ 1, eventOff, !forever);
    }
    u8 switches = settings >> SETTING_SWITCHES_SHIFT & 0xF;
    if (switches != 0) {
        StageLayout::switches = switches;
        if (forever) {
            StageLayout::switchTimer = 0;
            StageLayout::switchBlinkTimer = 0xFFFF;
        } else {
            StageLayout::switchTimer = RED_COIN_TIME;
            StageLayout::switchBlinkTimer = 0;
        }
    }
    switchState(collectedFunction);
}

bool RedCoinRing::waitCollectState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        for (s32 i = 0; i < Game::getPlayerCount(); i++) {
            Player* player = Game::getPlayer(i);
            if (player == NULL || player->constrainedMovement == PlayerBase::CONSTRAINED_DAMAGED)
                continue;
            saveDistance(i);
            updateDistance(i);
            if (checkCollided(i)) {
                collect(i);
                return true;
            }
        }
    }
    return true;
}

bool RedCoinRing::updateState()
{
    if (updateStateID != UPDATE_MAIN)
        return true;
    rotation.z += TURN_STEP;
    return (this->*updateFunction)();
}

bool RedCoinRing::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* RedCoinRing::construct()
{
    return new RedCoinRing;
}
