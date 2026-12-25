// ov010
#include "Game/StagePath.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Nitro/Fx.hpp"

// They have pixels, y downward.
#define TO_FX32(x) ((x) << 12)

bool PathFollower::update(const fx32* speedFactor)
{
    bool reached = false;
    nodeFlags = 0;
    if (nodes == NULL || (flags & STOPPED))
        return reached;
    flags &= ~WAITS;
    if (delay != 0) {
        delay--;
        flags |= WAITS;
        return reached;
    }

    *position += *velocity;
    fx64 distanceX = target.x - position->x;
    fx64 distanceY = target.y - position->y;
    if (distanceY * distanceY + distanceX * distanceX < (fx64)*speed * *speed) {
        nodeFlags = nodes[nextNode].flags;
        if (nodeFlags & Stage::PATH_NODE_STOPS) {
            flags |= STOPPED | WAITS;
        } else {
            delay = nodes[nextNode].delay;
            lastNode = nextNode;
            setNextNode();
            aim();
        }
        reached = true;
    }
    updateVelocity(speedFactor);
    return reached;
}

void PathFollower::updateVelocity(const fx32*)
{
    if (nodes == NULL)
        return;
    const StagePathNode& node = nodes[lastNode];
    if (node.accel == 0)
        *speed = node.speed;
    else if (*speed < node.speed)
        *speed = MATH_MIN(*speed + node.accel, node.speed);
    else
        *speed = MATH_MAX(*speed - node.accel, node.speed);

    if (turnTimer != 0) {
        turnTimer--;
    } else {
        turnTimer = TURN_INTERVAL;
        angle = Math::atan2(target.y - position->y, target.x - position->x);
    }
    velocity->x = FX_Mul(*speed, FX_Cos(angle));
    velocity->y = FX_Mul(*speed, FX_Sin(angle));
    velocity->z = 0;
}

void PathFollower::aim()
{
    if (nodes == NULL)
        return;
    target.x = TO_FX32(nodes[nextNode].x);
    target.y = -TO_FX32(nodes[nextNode].y);
    angle = Math::atan2(target.y - position->y, target.x - position->x);
    turnTimer = TURN_INTERVAL;
}

void PathFollower::setNextNode()
{
    if (backward) {
        nextNode--;
        if (nextNode < 0)
            nextNode = (flags & Stage::PATH_CLOSED) ? nodeCount - 1 : 1;
    } else {
        nextNode++;
        if (nextNode >= nodeCount)
            nextNode = (flags & Stage::PATH_CLOSED) ? 0 : nodeCount - 2;
    }
}

bool PathFollower::init(u32 pathID, Vec3* position_, Vec3* velocity_, fx32* speed_, u32 startNode, u8 backward_)
{
    nodeCount = 0;
    nodes = NULL;
    StagePath* path = Stage::getPath(pathID);
    if (path == NULL)
        return false;
    const StagePathNode* pathNodes = &Stage::stageBlocks.pathNodes[path->nodeOffset];
    nodeCount = path->nodeCount;
    position = position_;
    if (startNode >= nodeCount)
        startNode = 0;
    position->x = TO_FX32(pathNodes[startNode].x);
    position->y = -TO_FX32(pathNodes[startNode].y);
    velocity = velocity_;
    speed = speed_;
    nodes = pathNodes;
    lastNode = nextNode = startNode;
    delay = nodes[0].delay;
    backward = backward_;
    flags = path->unk6;
    nodeFlags = nodes[startNode].flags;
    setNextNode();
    aim();
    updateVelocity(NULL);
    return true;
}

s32 Stage::getNearestPathNode(const StagePath* path, const Vec3& position)
{
    fx32 nearest = 0x7FFFFFFF;
    s32 node = -1;
    if (path != NULL && path->nodeCount != 0) {
        Vec2 place(position.x & Game::wrapX, -position.y);
        const StagePathNode* nodes = &stageBlocks.pathNodes[path->nodeOffset];
        for (s32 i = 0; i < path->nodeCount; i++) {
            Vec2 way(TO_FX32(nodes->x) - place.x, TO_FX32(nodes->y) - place.y);
            fx32 distance = way.length();
            if (distance < nearest) {
                nearest = distance;
                node = i;
            }
            nodes++;
        }
    }
    return node;
}

static inline fx32 getLengthAt(const StagePathNode* node)
{
    Vec2 way(TO_FX32(node[1].x - node[0].x), TO_FX32(node[1].y - node[0].y));
    return way.length();
}

fx32 Stage::getPathLengthAt(const StagePath* path, s32 node)
{
    fx32 length = 0;
    if (path != NULL && path->nodeCount > 1)
        length += getLengthAt(&stageBlocks.pathNodes[path->nodeOffset] + node);
    return length;
}

fx32 Stage::getPathLengthTo(const StagePath* path, s32 node)
{
    fx32 length = 0;
    if (path != NULL && path->nodeCount > 1) {
        const StagePathNode* nodes = &stageBlocks.pathNodes[path->nodeOffset];
        for (s32 i = 1; i <= node; i++) {
            length += getLengthAt(nodes);
            nodes++;
        }
    }
    return length;
}

fx32 Stage::getPathLength(const StagePath* path)
{
    fx32 length = 0;
    if (path != NULL) {
        s32 count = path->nodeCount;
        if (count > 1) {
            const StagePathNode* nodes = &stageBlocks.pathNodes[path->nodeOffset];
            for (s32 i = 1; i < count; i++) {
                length += getLengthAt(nodes);
                nodes++;
            }
        }
    }
    return length;
}

StagePath* Stage::getProgressPath(u32 pathID)
{
    u32 count = stageBlocksElements[StageBlocks::PROGRESS_PATHS];
    StagePath* path = stageBlocks.progressPaths;
    for (u32 i = 0; i < count; i++) {
        if (path->id == pathID)
            return path;
        path++;
    }
    return NULL;
}

StagePath* Stage::getPath(u32 pathID)
{
    u32 count = stageBlocksElements[StageBlocks::PATHS];
    StagePath* path = stageBlocks.paths;
    for (u32 i = 0; i < count; i++) {
        if (path->id == pathID)
            return path;
        path++;
    }
    return NULL;
}

PathFollower::~PathFollower()
{
}

PathFollower::PathFollower()
{
}
