#pragma once

#include "Game/StageLayout.hpp"
#include "Math/Vec.hpp"

// The lines an area's file has for objects to follow, and for the bar with the way through the level.
namespace Stage {

enum PathFlag {                     // StagePath::unk6
    PATH_CLOSED = 2                 // the first node follows the last one
};

enum PathNodeFlag {                 // the others are for the object
    PATH_NODE_STOPS = 1
};

StagePath* getProgressPath(u32 pathID);                             // NULL when there is none with the number
fx32 getPathLength(const StagePath* path);
fx32 getPathLengthTo(const StagePath* path, s32 node);
fx32 getPathLengthAt(const StagePath* path, s32 node);              // from it to the next one
s32 getNearestPathNode(const StagePath* path, const Vec3& position);    // -1 without a path

}

// Takes something along a path. Each node has the speed for the way to the next one.
class PathFollower {
public:
    enum Flag {                             // with Stage::PathFlag
        WAITS = 4,
        STOPPED = 8
    };

    enum { TURN_INTERVAL = 8 };             // frames

    const StagePathNode* nodes;
    Vec2 target;                            // the next node
    Vec3* position;                         // of what it moves
    Vec3* velocity;
    fx32* speed;
    u16 nodeCount;
    s16 lastNode;
    s16 nextNode;
    u16 delay;                              // frames until it goes on
    s16 angle;                              // where it goes
    u16 flags;
    u16 nodeFlags;                          // of the node it has got to in this frame
    u8 backward;
    u8 turnTimer;

    PathFollower();
    ~PathFollower();

    bool init(u32 pathID, Vec3* position, Vec3* velocity, fx32* speed, u32 startNode, u8 backward);
    bool update(const fx32* speedFactor);           // every frame: true when it got to a node
    virtual void updateVelocity(const fx32* speedFactor);       // here nothing uses the factor

private:
    void setNextNode();
    void aim();
};
CHECK_SIZEOF(PathFollower, 0x30);
