// ov042
#include "Actors/RotatingCannon.hpp"
#include "Actors/BulletBill.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {
    FILE_CANNON_MODEL = 0x5AB,
    FILE_BLOCK_MODEL = 0x5AC
};

enum { SFX_BREAK = 0x171 };

enum { MAX_BULLET_BILLS = 10 };

const s16 RotatingCannon::directionRotationsY[2] = { 0x4000, -0x4000 };
const fx32 RotatingCannon::shardVelocitiesY[MAX_COUNT] = {
    FX32(2), FX32(2.25), FX32(2.5), FX32(2.75), FX32(3), FX32(3.25), FX32(3.5), FX32(3.75)
};
const s32 RotatingCannon::shardRotationSpeedsY[MAX_COUNT] = { 0x80, 0x90, 0xD0, -0xE0, 0x70, 0xA0, -0xB0, 0xC0 };
const s32 RotatingCannon::shardRotationSpeedsX[MAX_COUNT] = {
    -0x680, 0x600, -0x580, 0x780, 0x700, -0x800, 0x500, -0x880
};
const fx32 RotatingCannon::shardVelocitiesX[MAX_COUNT] = {
    FX32(1.125), FX32(1.25), FX32(1.375), FX32(1.5), FX32(1.625), FX32(1.75), FX32(1.875), FX32(2)
};

const ActorProfile RotatingCannon::profile = { construct, 0x106, 0x23, loadResources };

static inline u8 getBit(u8 bits, s32 level)
{
    return (bits & 1 << level) >> level;
}

bool RotatingCannon::skipRender()
{
    if (permanentDestroy)
        return false;
    return StageEntity::skipRender();
}

s32 RotatingCannon::onDestroy()
{
    collider.unlink();
    return true;
}

void RotatingCannon::onCleanupResources()
{
}

s32 RotatingCannon::onRender()
{
    Vec3 place;
    Vec3s angle;
    if (permanentDestroy) {
        for (s32 i = 0; i < count; i++) {
            if (goneLevels & 1 << i)
                continue;
            place = positions[i];
            angle.x = rotationsX[i];
            angle.y = rotationsY[i];
            angle.z = 0;
            wrapPosition(place, &angle, true);
            MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
            MTX::rotateY(Game::modelMatrix, angle.y);
            MTX::translate(Game::modelMatrix, 0, FX32(8), 0);           // it turns over around its middle
            MTX::rotateX(Game::modelMatrix, angle.x);
            MTX::translate(Game::modelMatrix, 0, FX32(-8), 0);
            MTX::rotateZ(Game::modelMatrix, angle.z);
            models[getBit(blocks, i)].drawAt(Game::modelMatrix, &scale);
        }
    } else {
        place = position;
        for (s32 i = 0; i < count; i++) {
            place.y = position.y + i * TILE_SIZE;
            angle.y = rotationsY[i];
            angle.x = 0;
            angle.z = 0;
            wrapPosition(place, &angle, true);
            MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
            MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
            models[getBit(blocks, i)].drawAt(Game::modelMatrix, &scale);
        }
    }
    return true;
}

bool RotatingCannon::updateMain()
{
    for (s32 i = 0; i < count; i++)
        updateState(i);
    touched = false;
    collider.updatePosition();
    if (permanentDestroy) {
        if (goneLevels == allLevels)
            destroy(true);
    } else {
        destroyInactive(0);
    }
    return true;
}

// Mega Mario breaks all of it.
inline void RotatingCannon::collide(StageActor& other)
{
    if (Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
        return;
    if (Stage::requests & Stage::REQUEST_LOCK_PLAYER_0)
        return;
    if (other.actorType != ACTOR_PLAYER)
        return;
    touched = true;
    if (!static_cast<Player&>(other).isMega())
        return;
    for (s32 i = 0; i < count; i++)
        switchState(&RotatingCannon::brokenState, i);
}

void RotatingCannon::sideCollision(StageActor& self, StageActor& other)
{
    static_cast<RotatingCannon&>(self).collide(other);
}

void RotatingCannon::topCollision(StageActor& self, StageActor& other)
{
    static_cast<RotatingCannon&>(self).collide(other);
}

s32 RotatingCannon::onCreate()
{
    count = ((settings & SETTING_COUNT) >> SETTING_COUNT_SHIFT) + 1;
    blocks = (settings & SETTING_BLOCKS) >> SETTING_BLOCKS_SHIFT;
    direction = settings & SETTING_DIRECTIONS;
    if (settings & SETTING_RANDOM) {
        // Blocks turn like the cannon above them.
        u8 turnsLeft = Net::getRandomBelow(2);
        for (s32 i = count - 1; i >= 0; i--) {
            if (!getBit(blocks, i))
                turnsLeft = Net::getRandomBelow(2);
            if (turnsLeft)
                turnDirections |= 1 << i;
        }
    } else {
        turnDirections = (settings & SETTING_TURN_DIRECTIONS) >> SETTING_TURN_DIRECTIONS_SHIFT;
    }
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;

    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeSize.x = 16;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 64;
    renderSize.x = 24;
    renderSize.y = 128;
    colliderInfo.left = FX32(-8);
    colliderInfo.top = count * TILE_SIZE;
    colliderInfo.right = FX32(8);
    colliderInfo.bottom = 0;
    colliderInfo.topCallback = topCollision;
    colliderInfo.bottomCallback = NULL;
    colliderInfo.sideCallback = sideCollision;
    collider.init(this, colliderInfo, 0, 0, &scale);
    collider.tileType = TILE_BREAKABLE;
    collider.optionFlag = Collider::NO_BREAK_PARTICLES;
    collider.link();
    allLevels = 0;
    for (s32 i = 0; i < count; i++) {
        switchState(&RotatingCannon::shootState, i);
        allLevels |= 1 << i;
    }
    collisionType = COLLISION_UNK1;
    return true;
}

bool RotatingCannon::brokenState(s32 level)
{
    if (updateSteps[level] == 0) {
        if (level == 0) {
            collider.unlink();
            Game::addMegaDestructionScore(0, 100);
        }
        reinterpret_cast<u8&>(permanentDestroy) |= 1 << level;
        positions[level].x = position.x;
        positions[level].y = position.y + level * TILE_SIZE;
        positions[level].z = FX32(384);
        s32 index = Net::getRandomBelow(MAX_COUNT);
        velocities[level].x = shardVelocitiesX[level] + (Net::getRandomBelow(9) << 8);
        velocities[level].y = shardVelocitiesY[index];
        velocities[level].z = 0;
        SND::playSFX(SFX_BREAK, &position);
        updateSteps[level]++;
    } else if (updateSteps[level] != -1) {
        velocities[level].y -= FX32(0.21875);
        if (velocities[level].y < FX32(-6))
            velocities[level].y = FX32(-6);
        positions[level] += velocities[level];
        rotationsX[level] += shardRotationSpeedsX[level];
        rotationsY[level] += shardRotationSpeedsY[level];
        goneLevels &= ~(1 << level);
        if (positions[level].y < -(Stage::cameraY[0] + Stage::cameraHeight[0] + FX32(64)))
            goneLevels |= 1 << level;
    }
    return true;
}

bool RotatingCannon::turnState(s32 level)
{
    if (updateSteps[level] == 0) {
        direction ^= 1 << level;
        updateSteps[level]++;
    } else if (updateSteps[level] != -1) {
        if (rotationsY[level] == directionRotationsY[getBit(direction, level)]) {
            if (!touched)
                switchState(&RotatingCannon::shootState, level);
            return true;
        }
        rotationsY[level] += directionalRotationYVelocity[getBit(turnDirections, level)];
    }
    return true;
}

bool RotatingCannon::shootState(s32 level)
{
    if (updateSteps[level] == 0) {
        rotationsY[level] = directionRotationsY[getBit(direction, level)];
        if (!getBit(blocks, level)) {
            if (settings & SETTING_RANDOM)
                shootTimers[level] = Net::getRandomBelow(6) * 32 + 16;
            else
                shootTimers[level] = 32;
        }
        pauseTimers[level] = 64;
        updateSteps[level]++;
    } else if (updateSteps[level] != -1) {
        if (getBit(blocks, level)) {
            for (s32 i = level + 1; i < count; i++) {
                if (!getBit(blocks, i)) {
                    if (isInState(&RotatingCannon::turnState, i))
                        switchState(&RotatingCannon::turnState, level);
                    return true;
                }
            }
            for (s32 i = level - 1; i >= 0; i--) {
                if (!getBit(blocks, i)) {
                    if (isInState(&RotatingCannon::turnState, i))
                        switchState(&RotatingCannon::turnState, level);
                    return true;
                }
            }
        } else if (shootTimers[level] != 0) {
            shootTimers[level]--;
            if (shootTimers[level] == 0) {
                Vec3 place(position.x, position.y + level * TILE_SIZE + HALF_TILE, 0);
                if (place.y < -(Stage::cameraY[0] - FX32(8))
                    && place.y > -(Stage::cameraY[0] + Stage::cameraHeight[0] + FX32(8))) {
                    u32 bulletSettings = BulletBill::FIXED
                        | getBit(direction, level) << BulletBill::SETTING_DIRECTION_SHIFT;
                    BulletBill::spawnBulletBill(place, bulletSettings, MAX_BULLET_BILLS);
                }
            }
        } else if (pauseTimers[level] != 0) {
            pauseTimers[level]--;
            if (pauseTimers[level] == 0)
                switchState(&RotatingCannon::turnState, level);
        }
    }
    return true;
}

bool RotatingCannon::updateState(s32 level)
{
    return (this->*updateFunctions[level])(level);
}

bool RotatingCannon::switchState(StateFunction function, s32 level)
{
    if (updateFunctions[level] != function) {
        if (isSet(updateFunctions[level])) {
            updateSteps[level] = -1;
            (this->*updateFunctions[level])(level);
        }
        updateFunctions[level] = function;
        updateSteps[level] = 0;
        (this->*updateFunctions[level])(level);
    }
    return true;
}

bool RotatingCannon::onPrepareResources()
{
    if (!models[MODEL_CANNON].create(FS::Cache::getFile(FILE_CANNON_MODEL), 0, 0))
        return false;
    return models[MODEL_BLOCK].create(FS::Cache::getFile(FILE_BLOCK_MODEL), 0, 0);
}

bool RotatingCannon::loadResources()
{
    FS::Cache::loadFile(FILE_CANNON_MODEL, false);
    FS::Cache::loadFile(FILE_BLOCK_MODEL, false);
    BulletBill::loadResources();
    return true;
}

Object* RotatingCannon::construct()
{
    return new RotatingCannon;
}
