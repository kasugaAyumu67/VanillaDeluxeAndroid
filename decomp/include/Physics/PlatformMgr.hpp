#pragma once

#include "Physics/Platform.hpp"

class CollisionMgr;
class RoundPlatform;
class DeformingPlatform;

// Lets an actor stand on platforms.
class PlatformMgr {
public:
    enum Flag {
        RISING = 1,                 // it moves up
        IGNORE_DEFORMING = 2,
        NOT_CARRIED = 4,            // the platform doesn't move it
        NOT_CARRIED_SIDEWAYS = 8
    };

    // Puts the actor on a platform if it touches it. onGround: a tile holds it already, so only a platform above that
    // counts. wide: it is 8 pixels wider to both sides.
    typedef bool (PlatformMgr::*CheckFunction)(Platform& platform, u32 onGround, u32 flags, u32 wide);
    typedef bool (PlatformMgr::*TypeFunction)(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);

    StageActor* owner;
    Vec3* linkedPosition;           // the actor's
    PlatformMgr* next;              // on the same platform
    Platform* head;                 // the one it stood on when platforms moved last
    Platform* platform;             // the one it stands on
    CollisionMgr* linkedCollisionMgr;
    Vec2 roundOffset;               // on a round one: from its middle
    fx32 distance;                  // on others: from its left end
    s16 angle;                      // of the ground
    u16 unk2E;
    u8 groupID;                     // CollisionLayer
    u8 platformType;                // PlatformType of the one it stood on last
    u8 flags;                       // Flag
    bool anonymous;                 // no actor, only a position

    PlatformMgr();
    virtual ~PlatformMgr();

    void init(StageActor* owner, u8 groupID);
    void init(Vec3* position, u8 groupID);
    void setPlatform(Platform* platform);
    Platform* getPlatform();
    bool update(u32 onGround, u32 flags, u32 wide);
    bool updateCurrent(u32 onGround, u32 flags, u32 wide);  // only tries the one it stands on
    void releasePlatform();
    bool acquirePlatform();         // and be moved with it; false: it was already
    bool isNearLedge(fx32 distance, s32 leftwards);
    u16 getPlatformFlags(u32 mask);

    bool check(Platform& platform, u32 onGround, u32 flags, u32 wide);
    bool checkWrap(Platform& platform, u32 onGround, u32 flags, u32 wide);
    bool checkByHeight(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    bool checkByDistance(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    bool checkDeforming(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    bool checkRound(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    bool checkRoundInside(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    bool checkFlat(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide);
    void setAngle(s16 angle, u32 platformFlags);
    void land(Platform& platform);              // after one of the checks

    static void initFunctions(u32 wrapType);

    static Platform* lastPlatform;          // the one the actor being checked stood on in the frame before
    static fx32 highestSurface;             // of the round ones found so far
    static CheckFunction checkFunction;
    static CheckFunction checkFunctions[3];                         // by Game::wrapType
    static TypeFunction typeFunctions[PLATFORM_TYPE_COUNT][2];      // the second ones while entities stand still
};
CHECK_SIZEOF(PlatformMgr, 0x34);
