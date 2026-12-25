#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"
#include "Physics/Platform.hpp"

// The picture of snow: its surface follows a curve; below it everything is as deep.
class SnowFloorPicture {
public:
    Texture texture;
    TextureInfo surface;
    TextureInfo leftEnd;
    TextureInfo rightEnd;

    // curve: room for the points between the points, CURVE_POINTS for each.
    void render(const Vec3& position, const Vec2* points, const Vec2* pointsEnd, Vec2* curve);
    void setupTextures();
    void renderRightEnd(fx32 x, s32 topVertex);
    void renderLeftEnd(fx32 x, s32 topVertex);
    void renderSurface(const Vec2* curve, const Vec2* curveEnd);
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(SnowFloorPicture, 0x20);

// Snow that gives way under the players: object 0xC8. Points 8 pixels apart go down where somebody stands and slowly
// come back up. There are two lines of them: one to stand on, and one that is drawn.
class SnowFloor : public StageEntity {
public:
    enum Setting { SETTING_WIDTH = 0xF };       // in tiles, less one

    enum {
        SEGMENT_MAX = 32,
        POINT_MAX = SEGMENT_MAX + 2,            // one more at each end
        CURVE_POINTS = 4,
        PLAYER_COUNT = 2
    };

    SnowFloorPicture picture;
    SegmentPlatform platforms[SEGMENT_MAX + 1];
    Vec2 platformPoints[POINT_MAX];             // from its position
    Vec2 surfacePoints[POINT_MAX];
    Vec2 curve[SEGMENT_MAX * CURVE_POINTS + 1];
    fx32 platformTargets[POINT_MAX];            // how high the points want to be
    fx32 surfaceTargets[POINT_MAX];
    u8 playerOn[PLAYER_COUNT];
    u32 targetsSize;                            // bytes of either targets that are in use
    Vec2* platformPointsEnd;
    Vec2* surfacePointsEnd;
    SegmentPlatform* platformsEnd;
    u8 segmentCount;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SnowFloor() {}
    virtual bool updateMain();

    void updatePlatforms();
    void setPlatformPoints();
    void moveSurfacePoints();
    void movePlatformPoints();
    void limitSlopes();
    void sinkUnderPlayers();
    void resetPlatformFlags();
    void initPlatforms();
    void initPoints();

    static bool loadResources();
    static Object* construct();

    // Heights of the points around a player, by size.
    static const fx32 miniSurface[2];
    static const fx32 smallSurface[2];
    static const fx32 superSurface[2];
    static const fx32 miniPlatform[2];
    static const fx32 smallPlatform[3];
    static const fx32 superPlatform[5];
    static const fx32 megaPlatform[7];
    static const fx32 megaSurface[7];
    static const ActorProfile profile;
};
CHECK_SIZEOF(SnowFloor, 0x1CE8);
