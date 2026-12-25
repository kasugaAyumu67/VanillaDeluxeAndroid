// ov060
#include "Actors/CloudFloor.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

enum { PARTICLE_CLOUD = 0xA8 };

#define NODE_DISTANCE FX32(16)
#define HEIGHT FX32(16)                     // without a player on it
#define FIRST_X FX32(-280)
#define END_INSET FX32(4)                   // the ends for players are so much closer to the middle

const fx32 CloudFloor::miniNodeHeights[2] = { FX32(11), FX32(11) };
const fx32 CloudFloor::miniCornerHeights[2] = { FX32(13.5), FX32(13.5) };
const fx32 CloudFloor::cornerHeights[2] = { FX32(11), FX32(11) };
const fx32 CloudFloor::nodeHeights[4] = { FX32(6), FX32(6), FX32(6), FX32(6) };
const fx32 CloudFloor::megaNodeHeights[5] = { FX32(4), FX32(4), FX32(4), FX32(4), FX32(4) };
const fx32 CloudFloor::megaCornerHeights[5] = { FX32(10), FX32(10), FX32(10), FX32(10), FX32(10) };

const ActorProfile CloudFloor::profile = { CloudFloor::construct, 0xC9, 0xF8, CloudFloor::loadResources };

// Down faster than up.
static inline fx32 moveHeight(fx32 y, fx32 target, s32 downShift, fx32 least, fx32 most)
{
    fx32 distance = target - y;
    if (distance < 0) {
        fx32 step = (distance >> downShift) - least;
        if (step < -most)
            step = -most;
        y += step;
        if (target - y > 0)
            y = target;
    } else {
        fx32 step = (distance >> (downShift + 1)) + least;
        if (step > most)
            step = most;
        y += step;
        if (target - y < 0)
            y = target;
    }
    return y;
}

bool CloudFloor::skipRender()
{
    if (forceRender || updateStateID == UPDATE_CARRIED)
        return false;
    return Stage::isOutsideCamera(position, boundingBox, Game::localPlayerID);
}

s32 CloudFloor::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place(position);
    place.x &= ~0xFFF;
    place.y &= ~0xFFF;
    strip.draw(place, corners, cornersEnd, points);
    return 1;
}

bool CloudFloor::updateMain()
{
    if (destroyInactive(0))
        return true;
    MIi_CpuClear32(HEIGHT, nodeTargets, targetsSize);
    MIi_CpuClear32(HEIGHT, cornerTargets, targetsSize);
    updateTargets();
    moveNodes();
    moveCorners();
    setPlatforms();
    followPlatforms();
    return true;
}

s32 CloudFloor::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = FX32(384);
    playersOnIt[0] = false;
    playersOnIt[1] = false;
    u32 width = settings & SETTING_WIDTH;
    strip.setup();
    u32 segments = (width + 1) * 2 + 2;
    segmentCount = segments;
    targetsSize = (segments + 2) * sizeof(fx32);
    nodesEnd = &nodes[segments + 2];
    cornersEnd = &corners[segments + 2];
    platformsEnd = &platforms[segments + 1];
    createNodes();
    createPlatforms();
    boundingBox.x = segments * FX32(8) - FX32(272);
    boundingBox.y = 0;
    boundingBox.halfWidth = segments * FX32(8);
    boundingBox.halfHeight = FX32(16);
    return 1;
}

void CloudFloor::followPlatforms()
{
    SegmentPlatform* platform = platforms;
    do {
        platform->follow();
        platform++;
    } while (platform < platformsEnd);
}

void CloudFloor::setPlatforms()
{
    SegmentPlatform* platform = platforms;
    const Vec2* node = nodes;
    do {
        platform->setPoints(node[0].x, node[0].y, node[1].x, node[1].y);
        platform++;
        node++;
    } while (platform < platformsEnd);
}

void CloudFloor::moveCorners()
{
    const fx32* target = cornerTargets;
    Vec2* corner = corners;
    do {
        corner->y = moveHeight(corner->y, *target++, 3, FX32(0.0625), FX32(2));
        corner++;
    } while (corner < cornersEnd);
}

void CloudFloor::moveNodes()
{
    const fx32* target = nodeTargets;
    Vec2* node = nodes;
    do {
        node->y = moveHeight(node->y, *target++, 2, FX32(0.125), FX32(4));
        node++;
    } while (node < nodesEnd);
}

inline void CloudFloor::sinkNodes(s32 first, s32 count, const fx32* heights, bool atOnce)
{
    for (s32 i = 0; i < count; i++) {
        s32 node = first + i;
        if (node < 0 || node >= segmentCount + 2)
            continue;
        nodeTargets[node] = heights[i];
        if (atOnce)
            nodes[node].y = heights[i];
    }
}

inline void CloudFloor::sinkCorners(s32 first, s32 count, const fx32* heights, bool atOnce)
{
    for (s32 i = 0; i < count; i++) {
        s32 corner = first + i;
        if (corner < 0 || corner >= segmentCount + 2)
            continue;
        cornerTargets[corner] = heights[i];
        if (atOnce)
            corners[corner].y = heights[i];
    }
}

void CloudFloor::updateTargets()
{
    u8 onIt[Game::PLAYER_MAX] = { false, false };
    for (s32 i = 0; i < segmentCount + 1; i++) {
        for (PlatformMgr* manager = platforms[i].managers; manager != NULL; manager = manager->next) {
            if (manager->owner->actorType != ACTOR_PLAYER)
                continue;
            Player* player = static_cast<Player*>(manager->owner);
            bool groundPounds = (player->actionFlag & PlayerBase::ACTION_GROUND_POUNDING) != 0;
            if (player->isMini() && !groundPounds)
                continue;
            s32 playerID = player->linkedPlayerID;
            if ((u32)playerID >= Game::PLAYER_MAX)
                continue;
            onIt[playerID] = true;
            if (!playersOnIt[playerID])
                Particle::Handler::createParticle(PARTICLE_CLOUD, player->position);
            if (player->isMega()) {
                sinkNodes(i - 1, 5, megaNodeHeights, groundPounds);
                sinkCorners(i - 1, 5, megaCornerHeights, groundPounds);
            } else if (player->isMini()) {
                sinkNodes(i, 2, miniNodeHeights, groundPounds);
                sinkCorners(i, 2, miniCornerHeights, groundPounds);
            } else {
                sinkNodes(i - 1, 4, nodeHeights, groundPounds);
                sinkCorners(i, 2, cornerHeights, groundPounds);
            }
        }
    }
    playersOnIt[0] = onIt[0];
    playersOnIt[1] = onIt[1];
}

void CloudFloor::createPlatforms()
{
    SegmentPlatform* platform = platforms;
    const Vec2* node = nodes;
    do {
        platform->init(this, node[0].x, node[0].y, node[1].x, node[1].y);
        platform->modifier = TILE_MODIFIER_NO_SLIDING;
        platform->link();
        platform++;
        node++;
    } while (platform < platformsEnd);
}

void CloudFloor::createNodes()
{
    MI_CpuClear32(nodes, sizeof(nodes));
    fx32 x = FIRST_X;
    Vec2* node = nodes;
    do {
        node->x = x;
        node->y = HEIGHT;
        node++;
        x += NODE_DISTANCE;
    } while (node < nodesEnd);
    MIi_CpuCopy32(nodes, corners, sizeof(nodes));
    nodes[0].x = FIRST_X + END_INSET;
    node[-1].x = x - NODE_DISTANCE - END_INSET;
}

bool CloudFloor::onPrepareResources()
{
    return strip.load();
}

bool CloudFloor::loadResources()
{
    CloudStrip::loadFile();
    return true;
}

Object* CloudFloor::construct()
{
    return new CloudFloor;
}
