// ov000
#include "Game/StageObjects.hpp"
#include "Game/Block.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

u8 Stage::exclusiveFlag;
u16 Stage::clearedWithObjects;
BOOL Stage::muteGroundPound;
u16 Stage::clearedWithObjectsArray[24];

#define OBJECT_BATTLE_STARS 0x21            // lets the stars of Mario vs. Luigi appear (ov020)

const u8 Stage::fogTable[32] = {
    96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96,
    96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96
};

u8 Stage::spawnFlags[0x100];
u16 Stage::respawnTimers[0x100];
u8 Stage::redCoinCounts[8];
u8 Stage::spawningDisabled;
u8 Stage::currentBooStackIndex;
s8 Stage::stageClearerID;
bool Stage::fenceFreezeFlag;
u8 Stage::bulletBillCount;
fx32 Stage::flagpoleX;


StageEntity* Stage::spawnStageObject(u32 objectID, u32 settings, const Vec3* position)
{
    u16 classID = objectIDTable[objectID];
    if (classID == OBJECT_NONE)
        return NULL;
    const ObjectInfo& info = objectInfos[objectID];
    StageEntity* entity = (StageEntity*)Actor::spawnActor(classID, settings, position, NULL, NULL, NULL);
    if (entity != NULL && objectID >= FIRST_ENTITY_OBJECT)
        setObjectInfo(*entity, info);
    return entity;
}

void Stage::updateRespawnTimers()
{
    u8* flags = spawnFlags;
    u16* timer = respawnTimers;
    for (const StageObject* object = stageBlocks.objects; object->id != 0xFFFF; object++, flags++, timer++) {
        if (*timer != 0) {
            (*timer)--;
            if (*timer == 1)
                *flags &= ~OBJECT_SPAWNED;
        }
    }
}

void Stage::respawnObjects(u8 playerID)
{
    if (Game::flags & Game::FLAG_NO_OBJECTS)
        return;
    lastSpawnX[playerID] = 0;
    lastSpawnY[playerID] = 0;
    lastSpawnEdgeX[playerID] = 0;
    lastSpawnEdgeY[playerID] = 0;
    spawnObjects(playerID, true);
}

void Stage::setupObjects()
{
    G3X_SetFogColor(0x001F, 31);
    G3X_SetFogTable(fogTable);
    G3X_SetFog(true, false, 6, 0);
    MIi_CpuClearFast(0, spawnFlags, sizeof(spawnFlags));
    MIi_CpuClearFast(0, respawnTimers, 0x100);              // only the first half
    for (u8 i = 0; i < Block::MULTI_COIN_BLOCKS; i++)
        Block::multiCoinBlocks[i].timerGUID = 0;
    for (u8 i = 0; i < 24; i++)
        clearedWithObjectsArray[i] = 0;
    for (u8 i = 0; i < 8; i++)
        redCoinCounts[i] = 0;
    exclusiveFlag = 0;
    flagpoleX = 0;
    clearedWithObjects = 0;
    currentBooStackIndex = 0;
    StageEntity::rowsInUse = 0;
    stageClearerID = -1;
    for (s32 i = 0; i < 2; i++) {
        lastSpawnX[i] = 0;
        lastSpawnY[i] = 0;
        lastSpawnEdgeX[i] = 0;
        lastSpawnEdgeY[i] = 0;
    }
    bulletBillCount = 0;
    StageEntity::stompGraceTimer = 0;
    muteGroundPound = false;
    spawningDisabled = false;
    fenceFreezeFlag = false;

    if (Game::flags & Game::FLAG_NO_OBJECTS)
        return;
    if (Game::isVS()) {
        Vec3 position(0, 0, 0);
        Actor::spawnActor(OBJECT_BATTLE_STARS, 0, &position, NULL, NULL, NULL);
        spawnObjects(0, false);
        spawnObjects(1, false);
    } else
        spawnObjects(Net::localAid, false);
}
