#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/CloudStrip.hpp"
#include "Physics/Platform.hpp"

// A layer of clouds that players sink into where they stand: object 0xC9.
class CloudFloor : public StageEntity {
public:
    enum { SETTING_WIDTH = 0xF };                   // in units of 32 pixels, less 1

    enum {
        SEGMENTS_MAX = 34,
        NODE_COUNT = SEGMENTS_MAX + 2,              // 16 pixels from each other
        PLATFORM_COUNT = NODE_COUNT - 1,
        POINT_COUNT = SEGMENTS_MAX * CloudStrip::PIECE_POINTS + 1
    };

    CloudStrip strip;
    FxRect boundingBox;
    SegmentPlatform platforms[PLATFORM_COUNT];      // between each two nodes
    Vec2 nodes[NODE_COUNT];                         // where players stand
    Vec2 corners[NODE_COUNT];                       // the picture's: it sinks less, and slower
    Vec2 points[POINT_COUNT];
    fx32 nodeTargets[NODE_COUNT];                   // the heights they go to
    fx32 cornerTargets[NODE_COUNT];
    u8 playersOnIt[Game::PLAYER_MAX];               // bools
    u32 targetsSize;                                // bytes: of those in use
    Vec2* nodesEnd;
    Vec2* cornersEnd;
    SegmentPlatform* platformsEnd;
    u8 segmentCount;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~CloudFloor() {}
    virtual bool updateMain();
    virtual bool skipRender();

    void followPlatforms();
    void setPlatforms();
    void moveCorners();
    void moveNodes();
    void updateTargets();
    void createPlatforms();
    void createNodes();

    static bool loadResources();
    static Object* construct();

    static const fx32 miniNodeHeights[2];
    static const fx32 miniCornerHeights[2];
    static const fx32 nodeHeights[4];
    static const fx32 cornerHeights[2];
    static const fx32 megaNodeHeights[5];
    static const fx32 megaCornerHeights[5];
    static const ActorProfile profile;

private:
    void sinkNodes(s32 first, s32 count, const fx32* heights, bool atOnce);
    void sinkCorners(s32 first, s32 count, const fx32* heights, bool atOnce);
};
CHECK_SIZEOF(CloudFloor, 0x1E70);
