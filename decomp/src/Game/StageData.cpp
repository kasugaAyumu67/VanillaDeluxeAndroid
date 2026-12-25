#include "Game/StageData.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageProgress.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

#define OBJECT_KINDS 326
#define NO_OBJECT 0xFFFF
#define OBJECT_BATTLE_STAR_POINT 0xD2
#define BATTLE_STAR_POINTS 32
#define ACTOR_HAMMER_BRO 0x45
#define ACTOR_FLYING_BLOCK 0x105
#define BEHIND_CHECKPOINT 0x10              // of those two's settings: it waits after the checkpoint, not before

// The progress bar's paths (ov010).

namespace Stage {

StageBlocks stageBlocks;
u32 stageBlocksSize[StageBlocks::BLOCK_COUNT];
u32 stageBlocksElements[StageBlocks::BLOCK_COUNT];
StageObject* viewObjects[VIEW_COUNT];
s32 viewObjectCounts[VIEW_COUNT];
s32 viewObjectIndices[VIEW_COUNT];
u8 areaMusic[4];

u8 stageGroup;
u8 stageID;
u8 actID;
u8 loadedArea;
s32 loadedAreaID;
bool levelStarting;
u8 status;
u8 challengeMode;
u8 challengeModeEnabled;
u8 starCoins;
u8 checkpointStarCoins;
u8 newStarCoins;

const u32 stageBlockUnitSize[StageBlocks::BLOCK_COUNT] = {
    sizeof(StageHeader),
    sizeof(StageCameraInfo),
    sizeof(StageScreen),
    sizeof(StageScreen),
    sizeof(StageScreen),
    sizeof(StageEntrance),
    sizeof(StageObject),
    sizeof(StageView),
    sizeof(StageZone),
    sizeof(StagePath),
    sizeof(StagePath),
    sizeof(StagePathNode),
    sizeof(StagePathNode),
    16
};

const char* const stageGroupNames[] = {
    "A W1-", "B W2-", "C W3-", "D W4-", "E W5-", "F W6-", "G W7-", "H W8-", "I KINOKO-", "J VS"    // the first letter counts
};
const u16 mapItemActorIDs[2] = { ACTOR_HAMMER_BRO, ACTOR_FLYING_BLOCK };
const u8 groupStageCounts[GROUP_COUNT] = { 9, 10, 10, 11, 11, 12, 11, 12, 4, 5, 0 };

const u8 stageAreaCounts[STAGE_COUNT] = {
    3, 3, 1, 3, 2, 2, 3, 3, 1,    // World 1
    3, 2, 2, 2, 2, 2, 3, 3, 3, 1,    // World 2
    2, 2, 3, 3, 2, 2, 3, 2, 2, 1,    // World 3
    1, 2, 2, 2, 3, 2, 2, 3, 2, 2, 1,    // World 4
    1, 2, 2, 1, 2, 1, 2, 3, 2, 2, 1,    // World 5
    2, 2, 2, 1, 2, 3, 2, 1, 2, 2, 2, 1,    // World 6
    1, 2, 2, 1, 3, 3, 1, 2, 3, 2, 2,    // World 7
    2, 3, 2, 2, 2, 2, 1, 2, 2, 2, 2, 3,    // World 8
    1, 1, 1, 1,    // Toad houses
    1, 1, 1, 1, 1    // Mario vs. Luigi
};

const u8 areaChallengeModes[AREA_COUNT] = {
    // World 1
    1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 2, 0, 1, 1, 1, 0, 0,
    // World 2
    1, 1, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 2, 2, 0, 1, 1, 0, 0,
    // World 3
    1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 2, 0, 1, 0, 0,
    // World 4
    1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 2, 2, 1, 2, 0, 1, 0, 0,
    // World 5
    1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0,
    // World 6
    1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 2, 0, 2, 0, 1, 0, 0,
    // World 7
    1, 1, 0, 0, 1, 2, 1, 1, 0, 1, 1, 1, 0, 1, 2, 1, 1, 1, 2, 0, 1, 0,
    // World 8
    1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 2, 1, 1, 1, 0, 2, 0, 2, 0, 1, 0, 0, 0, 0,
    // Toad houses
    0, 0, 0, 0,
    // Mario vs. Luigi
    0, 0, 0, 0, 0
};

const u8 areaChallengeMarks[AREA_COUNT] = {
    // World 1
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    // World 2
    1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    // World 3
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    // World 4
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    // World 5
    1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0,
    // World 6
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    // World 7
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // World 8
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
    // Toad houses
    0, 0, 0, 0,
    // Mario vs. Luigi
    0, 0, 0, 0, 0
};

// /course/A01_1_bgdat.bin and so on.
const u32 areaTileFileIDs[AREA_COUNT] = {
    // World 1
    0x2B4, 0x2B6, 0x2B8, 0x2BA, 0x2BC, 0x2BE, 0x2C0, 0x2C2, 0x2C4, 0x2C6, 0x2C8, 0x2CA, 0x2CC, 0x2CE,
    0x2D1, 0x2D3, 0x2D5, 0x2D7, 0x2D9, 0x2DB, 0x2DD,
    // World 2
    0x2DF, 0x2E1, 0x2E3, 0x2E5, 0x2E7, 0x2E9, 0x2EB, 0x2ED, 0x2EF, 0x2F1, 0x2F3, 0x2F5, 0x2F7, 0x2F9,
    0x2FB, 0x2FD, 0x2FF, 0x301, 0x303, 0x305, 0x307, 0x309, 0x30B,
    // World 3
    0x30D, 0x30F, 0x311, 0x313, 0x315, 0x317, 0x319, 0x31B, 0x31D, 0x31F, 0x321, 0x323, 0x325, 0x327,
    0x329, 0x32B, 0x32D, 0x32F, 0x331, 0x333, 0x335, 0x337,
    // World 4
    0x339, 0x33B, 0x33D, 0x33F, 0x341, 0x343, 0x345, 0x347, 0x349, 0x34B, 0x34D, 0x34F, 0x351, 0x353,
    0x355, 0x357, 0x359, 0x35B, 0x35D, 0x35F, 0x361, 0x363,
    // World 5
    0x365, 0x367, 0x369, 0x36B, 0x36D, 0x36F, 0x371, 0x373, 0x375, 0x377, 0x379, 0x37B, 0x37D, 0x37F,
    0x381, 0x383, 0x385, 0x387, 0x389,
    // World 6
    0x38B, 0x38D, 0x38F, 0x391, 0x393, 0x395, 0x397, 0x399, 0x39B, 0x39D, 0x39F, 0x3A1, 0x3A3, 0x3A5,
    0x3A7, 0x3A9, 0x3AB, 0x3AD, 0x3AF, 0x3B1, 0x3B3, 0x3B5,
    // World 7
    0x3B7, 0x3B9, 0x3BB, 0x3BD, 0x3BF, 0x3C1, 0x3C3, 0x3C5, 0x3C7, 0x3C9, 0x3CB, 0x3CD, 0x3CF, 0x3D1,
    0x3D3, 0x3D5, 0x3D7, 0x3D9, 0x3DB, 0x3DD, 0x3DF, 0x3E1,
    // World 8
    0x3E3, 0x3E5, 0x3E7, 0x3E9, 0x3EB, 0x3ED, 0x3EF, 0x3F1, 0x3F3, 0x3F5, 0x3F7, 0x3F9, 0x3FB, 0x3FD,
    0x3FF, 0x401, 0x403, 0x405, 0x407, 0x409, 0x40B, 0x40D, 0x40F, 0x411, 0x413,
    // Toad houses
    0x415, 0x417, 0x419, 0x41B,
    // Mario vs. Luigi
    0xC203041D, 0xC104041F, 0xC4030421, 0xC6020423, 0xC3030425
};

// /course/A01_1.bin and so on.
const u32 areaFileIDs[AREA_COUNT] = {
    // World 1
    0x2B3, 0x2B5, 0x2B7, 0x2B9, 0x2BB, 0x2BD, 0x2BF, 0x2C1, 0x2C3, 0x2C5, 0x2C7, 0x2C9, 0x2CB, 0x2CD,
    0x2D0, 0x2D2, 0x2D4, 0x2D6, 0x2D8, 0x2DA, 0x2DC,
    // World 2
    0x2DE, 0x2E0, 0x2E2, 0x2E4, 0x2E6, 0x2E8, 0x2EA, 0x2EC, 0x2EE, 0x2F0, 0x2F2, 0x2F4, 0x2F6, 0x2F8,
    0x2FA, 0x2FC, 0x2FE, 0x300, 0x302, 0x304, 0x306, 0x308, 0x30A,
    // World 3
    0x30C, 0x30E, 0x310, 0x312, 0x314, 0x316, 0x318, 0x31A, 0x31C, 0x31E, 0x320, 0x322, 0x324, 0x326,
    0x328, 0x32A, 0x32C, 0x32E, 0x330, 0x332, 0x334, 0x336,
    // World 4
    0x338, 0x33A, 0x33C, 0x33E, 0x340, 0x342, 0x344, 0x346, 0x348, 0x34A, 0x34C, 0x34E, 0x350, 0x352,
    0x354, 0x356, 0x358, 0x35A, 0x35C, 0x35E, 0x360, 0x362,
    // World 5
    0x364, 0x366, 0x368, 0x36A, 0x36C, 0x36E, 0x370, 0x372, 0x374, 0x376, 0x378, 0x37A, 0x37C, 0x37E,
    0x380, 0x382, 0x384, 0x386, 0x388,
    // World 6
    0x38A, 0x38C, 0x38E, 0x390, 0x392, 0x394, 0x396, 0x398, 0x39A, 0x39C, 0x39E, 0x3A0, 0x3A2, 0x3A4,
    0x3A6, 0x3A8, 0x3AA, 0x3AC, 0x3AE, 0x3B0, 0x3B2, 0x3B4,
    // World 7
    0x3B6, 0x3B8, 0x3BA, 0x3BC, 0x3BE, 0x3C0, 0x3C2, 0x3C4, 0x3C6, 0x3C8, 0x3CA, 0x3CC, 0x3CE, 0x3D0,
    0x3D2, 0x3D4, 0x3D6, 0x3D8, 0x3DA, 0x3DC, 0x3DE, 0x3E0,
    // World 8
    0x3E2, 0x3E4, 0x3E6, 0x3E8, 0x3EA, 0x3EC, 0x3EE, 0x3F0, 0x3F2, 0x3F4, 0x3F6, 0x3F8, 0x3FA, 0x3FC,
    0x3FE, 0x400, 0x402, 0x404, 0x406, 0x408, 0x40A, 0x40C, 0x40E, 0x410, 0x412,
    // Toad houses
    0x414, 0x416, 0x418, 0x41A,
    // Mario vs. Luigi
    0xC202041C, 0xC103041E, 0xC4020420, 0xC6010422, 0xC3020424
};

u8 startChallengeMode(s32 areaID)
{
    u8 mode = getAreaChallengeMode(areaID);
    if (!challengeModeEnabled)
        mode = CHALLENGE_NONE;
    else {
        u8 node = Save::mainSave.currentWorldmapNode;
        if (mode == CHALLENGE_NONE
            || !(Save::mainSave.nodeFlags[Save::mainSave.currentWorld][node] & MainSave::NODE_COMPLETED))
            mode |= CHALLENGE_DISABLED;
    }
    challengeMode = mode;
    return mode;
}

bool hasChallengeMark(s32 areaID)
{
    if ((u32)areaID >= AREA_COUNT)
        return false;
    return areaChallengeMarks[areaID] != 0;
}

u8 getAreaChallengeMode(s32 areaID)
{
    return (u32)areaID < AREA_COUNT ? areaChallengeModes[areaID] : CHALLENGE_NONE;
}

bool loadAreaTiles(s32 areaID, void* dest)
{
    if ((u32)areaID >= AREA_COUNT)
        return false;
    u32 fileID = areaTileFileIDs[areaID];
    if (fileID == NO_AREA_FILE)
        return false;
    FS::loadExtFile(fileID, dest);
    return true;
}

void loadObjectResources()
{
    u8 used[OBJECT_KINDS];
    for (s32 i = 0; i < OBJECT_KINDS; i++)
        used[i] = false;
    const StageObject* object = stageBlocks.objects;
    s32 count = stageBlocksElements[StageBlocks::OBJECTS];
    for (s32 i = 0; i < count; i++, object++)
        used[object->id] = true;
    for (s32 i = 0; i < OBJECT_KINDS; i++) {
        if (!used[i])
            continue;
        const ActorProfile* profile = (const ActorProfile*)Game::currentProcessTable[StageEntity::getActorID(i)];
        if (profile->loadResources != NULL)
            profile->loadResources();
    }
}

bool splitAreaID(s32 areaID, s32* group, s32* stage, s32* area)
{
    s32 end = 0, start = 0;
    for (s32 i = 0; i < GROUP_COUNT; i++) {
        s32 stages = getStageCount(i);
        for (s32 j = 0; j < stages; j++) {
            end += getAreaCount(i, j);
            if (areaID < end) {
                if (group != NULL)
                    *group = i;
                if (stage != NULL)
                    *stage = j;
                if (area != NULL)
                    *area = areaID - start;
                return true;
            }
            start = end;
        }
    }
    return false;
}

u8 getStartEntranceID(s32 playerID)
{
    return playerID == 0 ? stageBlocks.header->entrances[0] : stageBlocks.header->entrances[1];
}

u32 getAreaID(s32 group, s32 stage, s32 act)
{
    s32 stagesBefore = getStagesBefore(group) + stage;
    s32 areaID = 0;
    for (s32 i = 0; i < stagesBefore; i++)
        areaID += stageAreaCounts[i];
    return areaID + act;
}

s32 getAreaCount(s32 group, s32 stage)
{
    return stageAreaCounts[getStagesBefore(group) + stage];
}

s32 getStagesBefore(s32 group)
{
    s32 count = 0;
    for (s32 i = 0; i < group; i++)
        count += getStageCount(i);
    return count;
}

s32 getGroupLetter(s32 group)
{
    return stageGroupNames[group][0];
}

s32 getStageCount(s32 group)
{
    return groupStageCounts[group];
}

bool unloadArea(s32 areaID)
{
    return FS::Cache::unloadFile(areaFileIDs[areaID]);
}

// Whether an object of the area's file is there in this game; the ones that aren't are taken out.
static inline bool isObjectUsed(const StageObject& object, s32& starPoint, const u16 mapActors[2])
{
    const ObjectBank& bank = getObjectBank(object.id);
    if (bank.choice != 0 && bank.choice != stageBlocks.objectBanks[bank.slot])
        return false;
    if (object.id == OBJECT_BATTLE_STAR_POINT) {
        if (starPoint < BATTLE_STAR_POINTS && object.settings != 0) {
            battleStarPoints[starPoint].x = object.x << 16;
            battleStarPoints[starPoint].y = -object.y << 16;
            battleStarPoints[starPoint].number = object.settings;
            starPoint++;
        }
        return false;
    }

    u16 spawnSettings = objectInfos[object.id].spawnSettings;
    if (spawnSettings & StageEntity::SINGLE_PLAYER_ONLY && Game::isVS())
        return false;
    if (spawnSettings & StageEntity::VERSUS_ONLY && !Game::isVS())
        return false;

    // The ones that walk about on the map only wait in the stage they stand at.
    u16 actorID = StageEntity::getActorID(object.id);
    if (actorID != ACTOR_HAMMER_BRO && actorID != ACTOR_FLYING_BLOCK)
        return true;
    for (s32 i = 0; i < 2; i++) {
        if (actorID == mapActors[i] && Game::checkpointCollected == ((object.settings & BEHIND_CHECKPOINT) != 0))
            return true;
    }
    return false;
}

static inline void sortObjectsByView(StageObject* objects, u8* views, u32 count)
{
    for (u32 i = 0; i < count - 1; i++) {
        for (s32 j = 0; j < (s32)(count - 1 - i); j++) {
            if (views[j] <= views[j + 1])
                continue;
            StageObject object = objects[j];
            u8 view = views[j];
            objects[j] = objects[j + 1];
            views[j] = views[j + 1];
            objects[j + 1] = object;
            views[j + 1] = view;
        }
    }
}

bool loadArea(s32 areaID, bool sortObjects)
{
    u16 mapActors[2] = { 0, 0 };
    if (!Game::isVS()) {
        const MainSave::WorldmapActor* actors = Save::mainSave.wmActors[Save::mainSave.currentWorld];
        for (s32 i = 0; i < 2; i++) {
            if (actors[i].node == (u8)Save::mainSave.currentWorldmapNode)
                mapActors[i] = mapItemActorIDs[actors[i].type];
        }
    }
    if (!loadAreaFile(areaID))
        return false;
    if (!sortObjects)
        return true;

    for (s32 i = 0; i < VIEW_COUNT; i++) {
        viewObjects[i] = NULL;
        viewObjectCounts[i] = 0;
        viewObjectIndices[i] = 0;
    }
    u32 count = stageBlocksElements[StageBlocks::OBJECTS];
    if (count != 0) {
        StageObject* object = stageBlocks.objects;
        u8* views = new u8[count];
        s32 starPoint = 0;
        for (u32 i = 0; i < count; i++, object++) {
            if (!isObjectUsed(*object, starPoint, mapActors)) {
                views[i] = NO_VIEW;
                object->id = NO_OBJECT;
                continue;
            }
            if (objectInfos[object->id].spawnSettings & StageEntity::IGNORE_VIEW)
                views[i] = VIEW_COUNT - 1;
            else
                views[i] = StageView::getAt(Vec3(object->x << 16, -object->y << 16, 0));
            if (views[i] < VIEW_COUNT)
                viewObjectCounts[views[i]]++;
            else
                object->id = NO_OBJECT;
        }
        sortObjectsByView(stageBlocks.objects, views, count);

        object = stageBlocks.objects;
        s32 index = 0;
        for (s32 i = 0; i < VIEW_COUNT; i++) {
            viewObjects[i] = object;
            viewObjectIndices[i] = index;
            object += viewObjectCounts[i];
            index += viewObjectCounts[i];
        }
        count = 0;
        for (s32 i = 0; i < VIEW_COUNT; i++)
            count += viewObjectCounts[i];
        stageBlocksElements[StageBlocks::OBJECTS] = count;
        operator delete(views);     // not delete[]: so does the game
    }

    // The nodes of both kinds of paths stand one after the other.
    StagePath* path = stageBlocks.paths;
    s32 pathCount = stageBlocksElements[StageBlocks::PATHS];
    for (s32 i = 0; i < pathCount; i++, path++)
        path->nodeOffset += stageBlocksElements[StageBlocks::PROGRESS_PATH_NODES];
    return true;
}

struct StageFileBlock {
    u32 offset;
    u32 size;
};

bool loadAreaFile(s32 areaID)
{
    u8* file = NULL;
    if (areaID < AREA_COUNT) {
        u32 fileID = areaFileIDs[areaID];
        if (fileID != NO_AREA_FILE)
            file = (u8*)FS::Cache::loadFile(fileID, false);
    }
    void** blocks = (void**)&stageBlocks;
    if (file == NULL) {
        for (s32 i = 0; i < StageBlocks::BLOCK_COUNT; i++)
            blocks[i] = NULL;
        return false;
    }
    const StageFileBlock* info = (const StageFileBlock*)file;
    for (s32 i = 0; i < StageBlocks::BLOCK_COUNT; i++) {
        blocks[i] = file + info[i].offset;
        stageBlocksSize[i] = info[i].size;
        stageBlocksElements[i] = stageBlocksSize[i] / stageBlockUnitSize[i];
    }
    return true;
}

s32 prepareStage(s32 areaID)
{
    for (s32 i = 0; i < 4; i++)
        areaMusic[i] = NO_AREA_MUSIC;
    ProgressBarObject::resetPaths();
    if (Game::isVS())
        return areaID;

    s32 start = areaID;
    s32 group, stage, area;
    if (splitAreaID(areaID, &group, &stage, &area)) {
        s32 count = getAreaCount(group, stage);
        if (count > 4)
            count = 4;
        s32 first = areaID - area;
        getGroupLetter(group);
        for (s32 i = 0; i < count; i++) {
            s32 id = first + i;
            if (!loadAreaFile(id))
                continue;
            areaMusic[i] = stageBlocks.views->bgmID;
            ProgressBarObject::measurePaths();
            if (Game::getStageCheckpoint() && stageBlocks.header->entrances[1] != 0)
                start = id;
            unloadArea(id);
        }
        ProgressBarObject::joinPaths();
    }
    return start;
}

}
