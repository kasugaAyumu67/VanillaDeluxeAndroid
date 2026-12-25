// ov008
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldmapActor.hpp"

// Where the Hammer Bros. and flying blocks go after a stage, and where new ones appear.

enum { NODE_LINKS = 4 };

#define BRIDGE_WORLD 7
#define BRIDGE_NODE 6
#define SCREEN_DISTANCE FX32(192)       // nobody appears so near to where the camera is

const u8 WorldmapActor::bridgeNodes[5] = { 7, 8, 9, 10, 11 };

// ---------------------------------------------------------------- new ones

u32 WorldmapActor::chooseRespawnNode()
{
    return findRespawnNode();
}

u32 WorldmapActor::findRespawnNode()
{
    u8 respawnWorld = Save::mainSave.actorRespawnWorld;
    u8 world = Save::mainSave.currentWorld;
    u32 nodeCount = WorldMap::getNodeCount(respawnWorld);
    u32 nodes = 0;                      // bits
    u32 count = 0;
    for (u32 i = 0; i < nodeCount; i++) {
        if (canRespawn(world, respawnWorld, i)) {
            nodes |= 1 << i;
            count++;
        }
    }
    if (count != 0) {
        u32 chosen = Net::getRandomBelow(count);
        u32 passed = 0;
        for (u32 i = 0; i < nodeCount; i++) {
            if (nodes >> i & 1) {
                if (passed == chosen)
                    return (u8)i;
                passed++;
            }
        }
    }
    return MainSave::WorldmapActor::NONE;
}

inline bool WorldmapActor::isActorAt(u32 world, u32 node)
{
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (node == Save::mainSave.wmActors[world][i].node)
            return true;
    }
    return false;
}

bool WorldmapActor::canRespawn(u32 world, u32 respawnWorld, u32 node)
{
    if (!WorldMap::getNodeFlags(respawnWorld, node, WorldmapNode::NODE_HAS_STAR_COINS)
        || WorldMap::getNodeFlags(respawnWorld, node, WorldmapNode::NODE_IS_CASTLE)
        || WorldMap::getNodeFlags(respawnWorld, node, WorldmapNode::NODE_IS_FINAL_CASTLE))
        return false;
    if (respawnWorld == BRIDGE_WORLD
        && !(Save::mainSave.nodeFlags[respawnWorld][BRIDGE_NODE] & MainSave::NODE_COMPLETED)) {
        for (u32 i = 0; i < sizeof bridgeNodes; i++) {
            if (bridgeNodes[i] == node)
                return false;
        }
    }
    if (isActorAt(respawnWorld, node))
        return false;
    if (world == respawnWorld) {
        fx32 distance = WorldMap::getNodeX(node) - WorldMap::cameraX;
        if (MATH_ABS(distance) < SCREEN_DISTANCE)
            return false;
    }
    s32 ways = 0;
    const WorldmapLink* link = WorldMap::getLinks(respawnWorld, node);
    for (u32 i = 0; i < NODE_LINKS && link->node != WorldmapLink::END; i++, link++) {
        if (isWayOpen(respawnWorld, link))
            ways++;
    }
    return ways != 0;
}

bool WorldmapActor::isWayOpen(u32 world, const WorldmapLink* link)
{
    if (link->flags & WorldmapLink::LINK_A_BUTTON)
        return false;
    if (!(Save::mainSave.pathFlags[world][link->path] & MainSave::PATH_UNLOCKED)
        && WorldMap::getPathFlags(world, link->path, WorldmapPath::PATH_SECRET))
        return false;
    return isEndFree(world, link);
}

// A fork, or a stage that isn't a castle.
bool WorldmapActor::isEndFree(u32 world, const WorldmapLink* link)
{
    if (!WorldMap::getNodeFlags(world, link->node, WorldmapNode::NODE_SHOWN))
        return true;
    return WorldMap::getNodeFlags(world, link->node, WorldmapNode::NODE_HAS_STAR_COINS)
        && !WorldMap::getNodeFlags(world, link->node, WorldmapNode::NODE_IS_CASTLE)
        && !WorldMap::getNodeFlags(world, link->node, WorldmapNode::NODE_IS_FINAL_CASTLE);
}

// ---------------------------------------------------------------- their walks

void WorldmapActor::chooseActorWalks()
{
    s32 nodes[WORLDMAP_ACTORS];         // where they are; then where they go
    s32 counts[WORLDMAP_ACTORS];
    u8 walks[WORLDMAP_ACTORS][WALK_CHOICES][WALK_STEPS];
    u8 ends[WORLDMAP_ACTORS][WALK_CHOICES];
    u32 world = Save::mainSave.currentWorld;
    WorldMap::events |= WorldMap::EVENT_ACTORS_WALK;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        for (s32 k = 0; k < WALK_CHOICES; k++) {
            for (s32 step = 0; step < WALK_STEPS; step++)
                walks[i][k][step] = STAYS;
            ends[i][k] = STAYS;
        }
        for (s32 step = 0; step < WALK_STEPS; step++)
            actorWalks[i][step] = STAYS;
        counts[i] = 0;
    }

    u8* allWalks = &walks[0][0][0];
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        s32 start = Save::mainSave.wmActors[world][i].node;
        nodes[i] = start;
        if (start == MainSave::WorldmapActor::NONE)
            continue;
        s32 count = 0;
        const WorldmapLink* link = WorldMap::nodes[start].links;
        for (s32 k = 0; k < NODE_LINKS && link->node != WorldmapLink::END; k++, link++) {
            if (!canActorUse(link))
                continue;
            if (canActorStay(link)) {
                allWalks[getWalkIndex(i, count, 0)] = k;
                ends[i][count] = link->node;
                count++;
                continue;
            }
            const WorldmapLink* next = WorldMap::nodes[link->node].links;
            for (s32 n = 0; n < NODE_LINKS && next->node != WorldmapLink::END; n++, next++) {
                if (canActorUse(next) && canActorStay(next) && next->node != start) {
                    allWalks[getWalkIndex(i, count, 0)] = k;
                    allWalks[getWalkIndex(i, count, 1)] = n;
                    ends[i][count] = next->node;
                    count++;
                }
            }
        }
        counts[i] = count;
    }

    if (counts[0] == 0 || counts[1] == 0) {
        s32 actor = -1;
        for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
            if (counts[i] > 0) {
                actor = i;
                break;
            }
        }
        if (actor != -1)
            chooseWalk(actorWalks[actor], actor, allWalks, ends[actor], nodes, true);
    } else if (counts[0] == 1 && counts[1] == 1) {
        for (s32 i = 0; i < WORLDMAP_ACTORS; i++)
            takeWalk(actorWalks[i], i, 0, allWalks, ends[i], nodes, i != 0);
    } else if (counts[0] == 1 || counts[1] == 1) {
        s32 actor = -1;
        for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
            if (counts[i] == 1) {
                actor = i;
                break;
            }
        }
        takeWalk(actorWalks[actor], actor, 0, allWalks, ends[actor], nodes, false);
        s32 other = actor == 0;
        chooseWalk(actorWalks[other], other, allWalks, ends[other], nodes, true);
    } else {
        for (s32 i = 0; i < WORLDMAP_ACTORS; i++)
            chooseWalk(actorWalks[i], i, allWalks, ends[i], nodes, i != 0);
    }
}

void WorldmapActor::chooseWalk(u8* walk, s32 actor, const u8* walks, u8* ends, s32* nodes, BOOL avoidOther)
{
    if (avoidOther) {
        for (s32 i = 0; i < WALK_CHOICES; i++) {
            if (ends[i] != STAYS && isOtherActorAt(ends[i], actor, nodes))
                ends[i] = STAYS;
        }
    }
    s32 count = 0;
    for (s32 i = 0; i < WALK_CHOICES; i++) {
        if (ends[i] != STAYS)
            count++;
    }
    if (count == 0)
        return;
    s32 left = Net::getRandomBelow(count);
    for (s32 i = 0; i < WALK_CHOICES; i++) {
        if (ends[i] == STAYS)
            continue;
        if (left > 0) {
            left--;
            continue;
        }
        takeWalk(walk, actor, i, walks, ends, nodes, false);
        return;
    }
}

void WorldmapActor::takeWalk(u8* walk, s32 actor, s32 choice, const u8* walks, const u8* ends, s32* nodes,
    BOOL avoidOther)
{
    u8 end = ends[choice];
    if (end == STAYS || (avoidOther && isOtherActorAt(end, actor, nodes)))
        return;
    for (s32 step = 0; step < WALK_STEPS; step++)
        walk[step] = walks[getWalkIndex(actor, choice, step)];
    nodes[actor] = end;
}

s32 WorldmapActor::getWalkIndex(s32 actor, s32 choice, s32 step)
{
    return (actor * WALK_CHOICES + choice) * WALK_STEPS + step;
}

bool WorldmapActor::isOtherActorAt(s32 node, s32 actor, const s32* nodes)
{
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (i != actor && node == nodes[i])
            return true;
    }
    return false;
}

bool WorldmapActor::canActorUse(const WorldmapLink* link)
{
    if (link->flags & WorldmapLink::LINK_A_BUTTON)
        return false;
    if (!(Save::mainSave.pathFlags[Save::mainSave.currentWorld][link->path] & MainSave::PATH_UNLOCKED)
        && WorldMap::paths[link->path].flags & WorldmapPath::PATH_SECRET)
        return false;
    return true;
}

bool WorldmapActor::canActorStay(const WorldmapLink* link)
{
    u16 flags = WorldMap::nodes[link->node].flags;
    return flags & WorldmapNode::NODE_SHOWN && flags & WorldmapNode::NODE_HAS_STAR_COINS
        && !(flags & WorldmapNode::NODE_IS_CASTLE) && !(flags & WorldmapNode::NODE_IS_FINAL_CASTLE);
}
