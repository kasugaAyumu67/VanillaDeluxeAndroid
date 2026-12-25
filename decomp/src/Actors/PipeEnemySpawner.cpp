// ov022
#include "Actors/PipeEnemySpawner.hpp"
#include "Actors/BobOmb.hpp"
#include "Actors/Goomba.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/FS.hpp"
#include "System/Cache.hpp"

enum {
    FILE_BOB_OMB_ANIMATION = FS_EXT_FILE_ID(0x4D0, 0xC708),
    FILE_BOB_OMB_MODEL = FS_EXT_FILE_ID(0x4D1, 0xC709)
};

enum { OBJECT_BOB_OMB = 0x23 };
enum { STAGE_OBJECT_BOB_OMB = 0x1C, STAGE_OBJECT_GOOMBA = 0x94 };

enum { ENEMY_MAX = 8 };                     // of one kind in the whole stage
enum { FIRST_COOLDOWN = 60, BOB_OMB_COOLDOWN = 339 };

#define BOB_OMB_DEPTH FX32(-256)

const PipeEnemySpawner::StateFunction PipeEnemySpawner::sMain = &PipeEnemySpawner::mainState;

const u16 PipeEnemySpawner::goombaCooldowns[GOOMBA_COOLDOWN_COUNT] = { 113, 113, 226 };
const fx32 PipeEnemySpawner::goombaOffsetsX[PIPE_DIRECTION_COUNT] = { FX32(16), FX32(16), FX32(8), FX32(24) };
const fx32 PipeEnemySpawner::bobOmbOffsetsY[PIPE_DIRECTION_COUNT] = { FX32(-16), FX32(-32), FX32(-24), FX32(-24) };
const fx32 PipeEnemySpawner::goombaOffsetsY[PIPE_DIRECTION_COUNT] = { FX32(-16), FX32(-32), FX32(-24), FX32(-24) };
const fx32 PipeEnemySpawner::bobOmbOffsetsX[PIPE_DIRECTION_COUNT] = { FX32(16), FX32(16), FX32(8), FX32(24) };

const ActorProfile PipeEnemySpawner::profile = { PipeEnemySpawner::construct, 0x40, 0x4E, PipeEnemySpawner::loadResources };

s32 PipeEnemySpawner::onUpdate()
{
    updateState();
    return 1;
}

s32 PipeEnemySpawner::onCreate()
{
    u32 bits = settings;
    direction = bits & SETTING_DIRECTION;
    enemyType = (EnemyType)(bits >> SETTING_ENEMY_SHIFT & 0xF);
    visible = false;
    collisionType = COLLISION_UNK1;
    centerOffset.x = FX32(16);
    centerOffset.y = FX32(-16);
    centerOffset.z = 0;
    switchState(sMain);
    return 1;
}

inline bool PipeEnemySpawner::isBlocked() const
{
    s32 distanceX;
    s32 distanceY;
    getClosestPlayer(&distanceX, &distanceY);
    if (direction == PIPE_UP)
        return MATH_ABS(distanceX) < 28;
    if (distanceY >= 24 || distanceY <= -15)
        return false;
    if (direction == PIPE_LEFT)
        return distanceX == -25 || distanceX == -24;
    if (direction == PIPE_RIGHT)
        return distanceX == 24 || distanceX == 25;
    return false;
}

bool PipeEnemySpawner::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        spawnTimer = FIRST_COOLDOWN;
        goombaCount = 0;
        return true;
    }
    if (updateStep == -1)
        return true;
    if (CollisionMgr::getTileType(position.x + FX32(8), position.y - FX32(8)) == TILE_EMPTY) {
        StageEntity::destroy(true);         // a mega player broke the pipe
        return true;
    }
    if (isBlocked())
        return true;
    s32 playerID = Game::localPlayerID;
    if (Stage::liquidType[playerID] == LIQUID_LAVA && position.y - FX32(24) < Stage::liquidPosition[playerID]) {
        StageEntity::destroy(true);
        return true;
    }
    if (spawnTimer != 0)
        spawnTimer--;
    if (spawnTimer == 0) {
        if (enemyType != ENEMY_GOOMBA) {
            spawnTimer = BOB_OMB_COOLDOWN;
            spawnBobOmb();
        } else {
            goombaCount++;
            if (goombaCount >= GOOMBA_COOLDOWN_COUNT)
                goombaCount = 0;
            spawnTimer = goombaCooldowns[goombaCount];
            spawnGoomba();
        }
    }
    return true;
}

void PipeEnemySpawner::spawnBobOmb()
{
    if ((s32)getActorCount(OBJECT_BOB_OMB) >= ENEMY_MAX)
        return;
    Vec3 place(position);
    place.x += bobOmbOffsetsX[direction];
    place.y += bobOmbOffsetsY[direction];
    place.z = BOB_OMB_DEPTH;
    Stage::spawnStageObject(STAGE_OBJECT_BOB_OMB, direction | BobOmb::SETTING_FROM_PIPE, &place);
}

void PipeEnemySpawner::spawnGoomba()
{
    if ((s32)getActorCount(Goomba::GOOMBA) >= ENEMY_MAX)
        return;
    Vec3 place(position);
    place.x += goombaOffsetsX[direction];
    place.y += goombaOffsetsY[direction];
    Stage::spawnStageObject(STAGE_OBJECT_GOOMBA, direction << Goomba::SETTING_PIPE_SHIFT | Goomba::ORIGIN_PIPE, &place);
}

void PipeEnemySpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool PipeEnemySpawner::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool PipeEnemySpawner::loadResources()
{
    FS::Cache::loadFile(FILE_BOB_OMB_MODEL, false);
    FS::Cache::loadFile(FILE_BOB_OMB_ANIMATION, false);
    return true;
}

Object* PipeEnemySpawner::construct()
{
    return new PipeEnemySpawner;
}
