// ov008
#include "Game/Game.hpp"
#include "Player/PlayerBase.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMap.hpp"

#define WORLD_8 7
#define FINAL_CASTLE_X FX32(1056)
#define BACKGROUND_PRICE 20             // star coins for a picture on the lower screen

namespace WorldMap {

struct CameraView {
    fx32 height;
    fx32 distance;
    fx32 tilt;                          // an angle, 28.4
    fx32 halfFov;                       // degrees
};

struct CameraLimits {
    fx32 left;
    fx32 right;
};

u8 starCoinWorlds;

static const fx32 actorOrbits[2] = { 0, FX32(20) };

static const VecFx32 actorOffsets[2] = {
    { 0, 0, FX32(20) },
    { 0, FX32(18.625), 0 }
};

extern const s32 music[] = {
    BGM_WORLD1, BGM_WORLD2, BGM_WORLD3, BGM_WORLD4, BGM_WORLD5, 0x69, BGM_WORLD7, BGM_WORLD8,
    BGM_FANFARE_KINO, BGM_COUNT
};

static const CameraLimits cameraLimits[8] = {
    { FX32(-285), FX32(544) },
    { FX32(-221), FX32(544) },
    { FX32(-221), FX32(544) },
    { FX32(-221), FX32(544) },
    { FX32(-221), FX32(672) },
    { FX32(-221), FX32(544) },
    { FX32(-221), FX32(416) },
    { FX32(-221), FX32(224) }
};

#define LIGHT { -0xAE0, -0x1000, -0xDC0 }
static const VecFx32 lightDirections[8] = { LIGHT, LIGHT, LIGHT, LIGHT, LIGHT, LIGHT, LIGHT, LIGHT };

#define CAMERA_VIEWS \
    { \
        { FX32(9), FX32(336), -0x23000, FX32(18) }, \
        { FX32(-25), FX32(532), -0x2B000, FX32(20) } \
    }
static const CameraView cameraViews[8][2] = {
    CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS, CAMERA_VIEWS
};

static const u32 modelFiles[8][16] = {
    { 0x62A, 0x634, 0, 0x62B, 0x62C, 0x638, 0x637, 0, 0x636, 0x635, 0x62E, 0x62D, 0x630, 0x631, 0x632, 0x633 },
    { 0x639, 0x641, 0, 0x63A, 0x63B, 0x644, 0x643, 0, 0x642, 0x635, 0x63C, 0x62D, 0x63D, 0x63E, 0x63F, 0x640 },
    { 0x645, 0x64C, 0, 0x646, 0x647, 0x64F, 0x64E, 0, 0x64D, 0x635, 0x62E, 0x62D, 0x648, 0x649, 0x64A, 0x64B },
    { 0x650, 0x653, 0, 0x651, 0x652, 0x655, 0x654, 0, 0x642, 0x635, 0x63C, 0x62D, 0x63D, 0x63E, 0x63F, 0x640 },
    { 0x656, 0x65D, 0, 0x657, 0, 0x660, 0x65F, 0, 0x65E, 0x635, 0x658, 0x62D, 0x659, 0x65A, 0x65B, 0x65C },
    { 0x661, 0x664, 0, 0x662, 0x663, 0, 0, 0, 0x642, 0x635, 0x63C, 0x62D, 0x63D, 0x63E, 0x63F, 0x640 },
    { 0x665, 0x66D, 0, 0x666, 0x667, 0x670, 0x66F, 0, 0x66E, 0x635, 0x668, 0x62D, 0x669, 0x66A, 0x66B, 0x66C },
    { 0x672, 0x67D, 0, 0x673, 0, 0x680, 0x67F, 0, 0x67E, 0x635, 0x676, 0x62D, 0x677, 0x678, 0x679, 0x67A }
};

u8 getPathFlags(u32 world, u32 path, u32 mask)
{
    return worlds[world].paths[path].flags & mask;
}

u16 getNodeFlags(u32 world, u32 node, u32 mask)
{
    return worlds[world].nodes[node].flags & mask;
}

u16 getNodeCount(u32 world)
{
    return worlds[world].nodeCount;
}

const WorldmapLink* getLinks(u32 world, u32 node)
{
    return worlds[world].nodes[node].links;
}

bool isNextWorldOpen(u32 world)
{
    const WorldmapNode* node = worlds[world].nodes;
    u8 count = worlds[world].nodeCount;
    for (u8 i = 0; i < count; i++, node++) {
        if ((node->flags & WorldmapNode::NODE_NEXT_WORLD)
            && (Save::mainSave.nodeFlags[world][i] & MainSave::NODE_COMPLETED))
            return true;
    }
    return false;
}

void finishWorldsUntil(u32 world)
{
    for (u32 i = 0; i <= world; i++) {
        Save::mainSave.worldFlags[i] |= MainSave::BOWSER_JR_START | MainSave::BOWSER_JR_TOWER
            | MainSave::BOWSER_JR_FORTRESS | MainSave::BOWSER_JR_TOWER2 | MainSave::MARIO_EXIT;
    }
}

u32 countUnlockedPaths()
{
    s32 unlocked = 0;
    s32 total = 0;
    s32 removedSigns = 0;
    s32 totalSigns = 0;
    for (u8 world = 0; world < 8; world++) {
        const WorldmapPath* path = worlds[world].paths;
        u8 count = worlds[world].pathCount;
        for (u8 i = 0; i < count; i++, path++) {
            if (path->flags & (WorldmapPath::PATH_BOWSER_JR | WorldmapPath::PATH_DOUBLE))
                continue;
            total++;
            bool done = Save::mainSave.pathFlags[world][i] & MainSave::PATH_ACTIVATED;
            if (done)
                unlocked++;
            if (path->flags & WorldmapPath::PATH_HAS_SIGN) {
                if (done)
                    removedSigns++;
                totalSigns++;
            }
        }
    }
    if (unlocked == total)
        Save::mainSave.completion |= MainSave::ALL_PATHS_UNLOCKED;
    if (removedSigns == totalSigns)
        Save::mainSave.completion |= MainSave::ALL_STAR_SIGNS_REMOVED;
    return unlocked;
}

u32 countLevels()
{
    s32 completed = 0;
    s32 total = 0;
    s32 completedCannons = 0;
    s32 totalCannons = 0;
    for (u8 world = 0; world < 8; world++) {
        const WorldmapNode* node = worlds[world].nodes;
        u8 count = worlds[world].nodeCount;
        for (u8 i = 0; i < count; i++, node++) {
            if (node->flags & WorldmapNode::NODE_HAS_STAR_COINS) {
                total++;
                if (Save::mainSave.nodeFlags[world][i] & MainSave::NODE_COMPLETED)
                    completed++;
            }
            if (node->type == NODE_CANNON) {
                totalCannons++;
                if (Save::mainSave.nodeFlags[world][i] & MainSave::NODE_COMPLETED)
                    completedCannons++;
            }
        }
    }
    if (completed == total) {
        Save::mainSave.completion |= MainSave::STANDARD_LEVELS_COMPLETED;
        if (completedCannons == totalCannons)
            Save::mainSave.completion |= MainSave::ALL_LEVELS_COMPLETED;
    }
    return completed;
}

u32 countStarCoinsSpent()
{
    s32 spent = 0;
    s32 total = 0;
    for (u8 world = 0; world < 8; world++) {
        const WorldmapPath* path = worlds[world].paths;
        u8 count = worlds[world].pathCount;
        for (u8 i = 0; i < count; i++, path++) {
            if (path->flags & WorldmapPath::PATH_HAS_SIGN) {
                if (Save::mainSave.pathFlags[world][i] & MainSave::PATH_ACTIVATED)
                    spent += path->cost;
                total += path->cost;
            }
        }
    }
    u32 completion = Save::mainSave.completion;
    if (completion & MainSave::UNLOCKED_BG1)
        spent += BACKGROUND_PRICE;
    if (completion & MainSave::UNLOCKED_BG2)
        spent += BACKGROUND_PRICE;
    if (completion & MainSave::UNLOCKED_BG3)
        spent += BACKGROUND_PRICE;
    if (completion & MainSave::UNLOCKED_BG4)
        spent += BACKGROUND_PRICE;
    if (spent == total + 4 * BACKGROUND_PRICE)
        Save::mainSave.completion |= MainSave::TRIGGER_ALL_STAR_COINS_SPENT;
    return spent;
}

u32 countStarCoins()
{
    s32 collected = 0;
    s32 total = 0;
    for (u8 world = 0; world < 8; world++) {
        s32 worldCollected = 0;
        s32 worldTotal = 0;
        const WorldmapNode* node = worlds[world].nodes;
        u8 count = worlds[world].nodeCount;
        for (u8 i = 0; i < count; i++, node++) {
            if (!(node->flags & WorldmapNode::NODE_HAS_STAR_COINS))
                continue;
            u8 coins = Save::mainSave.nodeFlags[world][i];
            for (s32 coin = 0; coin < 3; coin++) {
                if (coins & 1 << coin) {
                    worldCollected++;
                    collected++;
                }
                worldTotal++;
                total++;
            }
        }
        if (worldCollected == worldTotal)
            starCoinWorlds |= 1 << world;
    }
    if (collected == total)
        Save::mainSave.completion |= MainSave::ALL_STAR_COINS_COLLECTED;
    return collected;
}

void updateCompletion()
{
    Save::mainSave.starCoinsCollected = countStarCoins();
    Save::mainSave.starCoinsSpent = countStarCoinsSpent();
    countLevels();
    countUnlockedPaths();
}

fx32 getActorOrbit(u32 type)
{
    return actorOrbits[type];
}

Vec3 getActorOffset(u32 type)
{
    return actorOffsets[type];
}

s32 getMusic(u32 world)
{
    return music[world];
}

fx32 getLightZ(u32 world)
{
    return lightDirections[world].z;
}

fx32 getLightY(u32 world)
{
    return lightDirections[world].y;
}

fx32 getLightX(u32 world)
{
    return lightDirections[world].x;
}

fx32 getRightLimit(u32 world)
{
    fx32 limit = cameraLimits[world].right;
    // World 8 has a second half.
    if (world == WORLD_8 && (Save::mainSave.nodeFlags[WORLD_8][6] & MainSave::NODE_COMPLETED))
        limit = FINAL_CASTLE_X;
    return limit;
}

fx32 getLeftLimit(u32 world)
{
    return cameraLimits[world].left;
}

fx32 getCameraFov(u32 world, u32 zoomedOut)
{
    return cameraViews[world][zoomedOut].halfFov;
}

fx32 getCameraTilt(u32 world, u32 zoomedOut)
{
    return cameraViews[world][zoomedOut].tilt;
}

fx32 getCameraDistance(u32 world, u32 zoomedOut)
{
    return cameraViews[world][zoomedOut].distance;
}

fx32 getCameraHeight(u32 world, u32 zoomedOut)
{
    return cameraViews[world][zoomedOut].height;
}

u32 getModelFile(u32 world, u32 file)
{
    return modelFiles[world][file];
}

}
