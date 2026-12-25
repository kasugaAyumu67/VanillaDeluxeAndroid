// ov116
#include "Actors/SnowFloor.hpp"
#include "Game/Game.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Math/Curve.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_SNOW_TEXTURES = 0x55B };

// Points of the picture are in units of 64 pixels.
static inline fx16 toPoint(fx32 value) { return value >> 6; }
static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

#define SNOW_HEIGHT FX32(16)
#define PICTURE_HEIGHT FX32(35)
#define PICTURE_BOTTOM (SNOW_HEIGHT - PICTURE_HEIGHT)
#define END_WIDTH FX32(16)

#define FLOOR_Z FX32(384)
#define FIRST_POINT_X FX32(-132)
#define POINT_DISTANCE FX32(8)
#define SLOPE_MAX FX32(10)                  // from a point to the next
#define FIXED_POINTS 3                      // at each end, for those that sink

#define SURFACE_FALL FX32(0.1875)           // of the way to go, for each frame
#define SURFACE_SPEED_MIN FX32(0.03125)
#define SURFACE_SPEED_MAX FX32(1)
#define PLATFORM_FALL FX32(0.75)
#define PLATFORM_SPEED_MIN FX32(0.125)
#define PLATFORM_FALL_SPEED_MAX FX32(4)
#define RISE_SHIFT 5

const fx32 SnowFloor::miniSurface[2] = { FX32(14.75), FX32(14.75) };
const fx32 SnowFloor::smallSurface[2] = { FX32(13.5), FX32(13.5) };
const fx32 SnowFloor::superSurface[2] = { FX32(11), FX32(11) };
const fx32 SnowFloor::miniPlatform[2] = { FX32(11), FX32(11) };
const fx32 SnowFloor::smallPlatform[3] = { FX32(6), FX32(6), FX32(6) };
const fx32 SnowFloor::superPlatform[5] = { FX32(6), FX32(-4), FX32(-4), FX32(-4), FX32(6) };
const fx32 SnowFloor::megaPlatform[7] = { FX32(6), FX32(-4), FX32(-4), FX32(-4), FX32(-4), FX32(-4), FX32(6) };
const fx32 SnowFloor::megaSurface[7] = {
    FX32(13.5), FX32(11), FX32(11), FX32(11), FX32(11), FX32(11), FX32(13.5)
};

const ActorProfile SnowFloor::profile = { SnowFloor::construct, 0xC8, 0xF7, SnowFloor::loadResources };

void SnowFloorPicture::render(const Vec3& position, const Vec2* points, const Vec2* pointsEnd, Vec2* curve)
{
    const Vec2* curveEnd = Curve::bendPoints(points, pointsEnd, curve, SnowFloor::CURVE_POINTS,
                                             FX32(1) / SnowFloor::CURVE_POINTS);
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    renderSurface(curve, curveEnd);
    s32 topVertex = curve->y >> 6;
    renderLeftEnd(curve->x, topVertex);
    renderRightEnd(curveEnd[-1].x, topVertex);
}

void SnowFloorPicture::setupTextures()
{
    TextureHelper::setupTexture(texture, surface, GX_TEXREPEAT_S, 0, 0);
    TextureHelper::setupTexture(texture, leftEnd, 0, 1, 1);
    TextureHelper::setupTexture(texture, rightEnd, 0, 2, 2);
}

static inline void renderEnd(fx32 leftX, s32 topVertex)
{
    fx16 left = toPoint(leftX);
    fx16 right = toPoint(leftX + END_WIDTH);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, topVertex);
    G3_TexCoord(0, PICTURE_HEIGHT);
    G3_VtxXY(left, toPoint(PICTURE_BOTTOM));
    G3_TexCoord(END_WIDTH, PICTURE_HEIGHT);
    G3_VtxXY(right, toPoint(PICTURE_BOTTOM));
    G3_TexCoord(END_WIDTH, 0);
    G3_VtxXY(right, topVertex);
    G3_End();
}

void SnowFloorPicture::renderRightEnd(fx32 x, s32 topVertex)
{
    TextureHelper::bindTexture(rightEnd);
    renderEnd(x, topVertex);
}

void SnowFloorPicture::renderLeftEnd(fx32 x, s32 topVertex)
{
    TextureHelper::bindTexture(leftEnd);
    renderEnd(x - END_WIDTH, topVertex);
}

void SnowFloorPicture::renderSurface(const Vec2* point, const Vec2* curveEnd)
{
    TextureHelper::bindTexture(surface);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx16 x = toPoint(point->x);
    G3_TexCoord(point->x, 0);
    G3_Vtx(x, toPoint(point->y), 0);
    G3_TexCoord(point->x, PICTURE_HEIGHT);
    G3_VtxXY(x, toPoint(PICTURE_BOTTOM));
    point++;
    do {
        x = toPoint(point->x);
        G3_TexCoord(point->x, 0);
        G3_VtxXY(x, toPoint(point->y));
        G3_TexCoord(point->x, PICTURE_HEIGHT);
        G3_VtxXY(x, toPoint(PICTURE_BOTTOM));
        point++;
    } while (point < curveEnd);
    G3_End();
}

bool SnowFloorPicture::load()
{
    return texture.load(FS::Cache::getFile(FILE_SNOW_TEXTURES));
}

void SnowFloorPicture::loadFile()
{
    FS::Cache::loadFile(FILE_SNOW_TEXTURES, false);
}

s32 SnowFloor::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place(position);
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    picture.render(place, surfacePoints, surfacePointsEnd, curve);
    return 1;
}

bool SnowFloor::updateMain()
{
    if (destroyInactive(0))
        return true;
    MIi_CpuClear32(SNOW_HEIGHT, platformTargets, targetsSize);
    MIi_CpuClear32(SNOW_HEIGHT, surfaceTargets, targetsSize);
    resetPlatformFlags();
    sinkUnderPlayers();
    limitSlopes();
    movePlatformPoints();
    moveSurfacePoints();
    setPlatformPoints();
    updatePlatforms();
    return true;
}

s32 SnowFloor::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = FLOOR_Z;
    playerOn[0] = false;
    playerOn[1] = false;
    u32 width = settings & SETTING_WIDTH;
    picture.setupTextures();
    u32 count = (width + 1) * 2;
    segmentCount = count;
    targetsSize = (count + 2) * sizeof(fx32);
    platformPointsEnd = &platformPoints[count + 2];
    surfacePointsEnd = &surfacePoints[count + 2];
    platformsEnd = &platforms[count + 1];
    initPoints();
    initPlatforms();
    return 1;
}

void SnowFloor::updatePlatforms()
{
    SegmentPlatform* platform = platforms;
    SegmentPlatform* end = platformsEnd;
    do {
        platform->follow();
        platform++;
    } while (platform < end);
}

void SnowFloor::setPlatformPoints()
{
    SegmentPlatform* platform = platforms;
    SegmentPlatform* last = platformsEnd - 1;
    const Vec2* point = platformPoints;
    do {
        platform->setPoints(point[0].x, point[0].y, point[1].x, point[1].y);
        if (point[0].y != point[1].y) {
            platform[0].flags |= Platform::BURSTS_FIREBALLS;
            platform[1].flags |= Platform::BURSTS_FIREBALLS;
        }
        platform++;
        point++;
    } while (platform < last);
    platform->setPoints(point[0].x, point[0].y, point[1].x, point[1].y);
    if (point[0].y != point[1].y)
        platform->flags |= Platform::BURSTS_FIREBALLS;
}

void SnowFloor::moveSurfacePoints()
{
    const fx32* target = surfaceTargets;
    Vec2* point = surfacePoints;
    Vec2* end = surfacePointsEnd;
    do {
        fx32 distance = *target - point->y;
        if (distance < 0) {
            fx32 step = FX_Mul(distance, SURFACE_FALL) - SURFACE_SPEED_MIN;
            if (step < -SURFACE_SPEED_MAX)
                step = -SURFACE_SPEED_MAX;
            point->y += step;
            if (*target - point->y > 0)
                point->y = *target;
        } else {
            fx32 step = (distance >> RISE_SHIFT) + SURFACE_SPEED_MIN;
            if (step > SURFACE_SPEED_MAX)
                step = SURFACE_SPEED_MAX;
            point->y += step;
            if (*target - point->y < 0)
                point->y = *target;
        }
        target++;
        point++;
    } while (point < end);
}

void SnowFloor::movePlatformPoints()
{
    const fx32* target = platformTargets;
    Vec2* point = platformPoints;
    Vec2* end = platformPointsEnd;
    do {
        fx32 distance = *target - point->y;
        if (distance < 0) {
            fx32 step = FX_Mul(distance, PLATFORM_FALL);
            if (step > -PLATFORM_SPEED_MIN)
                step = -PLATFORM_SPEED_MIN;
            else if (step < -PLATFORM_FALL_SPEED_MAX)
                step = -PLATFORM_FALL_SPEED_MAX;
            point->y += step;
            if (*target - point->y > 0)
                point->y = *target;
        } else {
            fx32 step = distance >> RISE_SHIFT;
            if (step < PLATFORM_SPEED_MIN)
                step = PLATFORM_SPEED_MIN;
            point->y += step;
            if (*target - point->y < 0)
                point->y = *target;
        }
        target++;
        point++;
    } while (point < end);
}

void SnowFloor::limitSlopes()
{
    fx32 lowest = SNOW_HEIGHT;
    u32 end = segmentCount - FIXED_POINTS;
    for (u32 i = FIXED_POINTS; i < end; i++) {
        lowest -= SLOPE_MAX;
        if (platformTargets[i] < lowest)
            platformTargets[i] = lowest;
    }
    lowest = SNOW_HEIGHT;
    for (u32 i = segmentCount - FIXED_POINTS + 1; i > FIXED_POINTS; i--) {
        lowest -= SLOPE_MAX;
        if (platformTargets[i] < lowest)
            platformTargets[i] = lowest;
    }
}

void SnowFloor::sinkUnderPlayers()
{
    u8 nowOn[PLAYER_COUNT] = { false, false };
    s32 i = 0;
    do {
        for (PlatformMgr* rider = platforms[i].managers; rider != NULL; rider = rider->next) {
            if (rider->owner->actorType != ACTOR_PLAYER)
                continue;
            Player* player = (Player*)rider->owner;
            u32 groundPounds = player->actionFlag & PlayerBase::ACTION_GROUND_POUNDING;
            if (player->isMini() && !groundPounds) {
                player->transitionFlag |= PlayerBase::TRANSITION_IN_SNOW;
                continue;
            }
            s32 id = player->linkedPlayerID;
            if ((u32)id >= PLAYER_COUNT)
                continue;
            nowOn[id] = true;
            if (!playerOn[id])
                player->spawnSnowParticles();

            s32 platformPoint = i;
            s32 surfacePoint = i;
            s32 platformEnd;
            s32 surfaceEnd;
            const fx32* platformHeight;
            const fx32* surfaceHeight;
            if (player->isMega()) {
                platformPoint -= 2;
                surfacePoint -= 1;
                platformHeight = megaPlatform;
                platformEnd = platformPoint + 7;
                surfaceHeight = megaSurface;
                surfaceEnd = surfacePoint + 7;
            } else if (player->isMini()) {
                platformHeight = miniPlatform;
                platformEnd = i + 2;
                surfaceHeight = miniSurface;
                surfaceEnd = i + 2;
            } else if (player->currentPowerup == POWERUP_SMALL) {
                platformPoint -= 1;
                platformHeight = smallPlatform;
                platformEnd = platformPoint + 3;
                surfaceHeight = smallSurface;
                surfaceEnd = i + 2;
            } else {
                platformPoint -= 2;
                platformHeight = superPlatform;
                platformEnd = platformPoint + 5;
                surfaceHeight = superSurface;
                surfaceEnd = i + 2;
            }

            for (; platformPoint < platformEnd; platformPoint++, platformHeight++) {
                if (platformPoint >= FIXED_POINTS && platformPoint < segmentCount - 1) {
                    platformTargets[platformPoint] = *platformHeight;
                    if (groundPounds)               // at once
                        platformPoints[platformPoint].y = *platformHeight;
                }
            }
            for (; surfacePoint < surfaceEnd; surfacePoint++, surfaceHeight++) {
                if (surfacePoint >= FIXED_POINTS && surfacePoint < segmentCount - 1) {
                    surfaceTargets[surfacePoint] = *surfaceHeight;
                    if (groundPounds)
                        surfacePoints[surfacePoint].y = *surfaceHeight;
                }
            }
        }
        i++;
    } while (i < segmentCount + 1);
    playerOn[0] = nowOn[0];
    playerOn[1] = nowOn[1];
}

void SnowFloor::resetPlatformFlags()
{
    SegmentPlatform* platform = platforms;
    SegmentPlatform* end = platformsEnd;
    do {
        platform->flags &= ~Platform::BURSTS_FIREBALLS;
        platform++;
    } while (platform < end);
}

void SnowFloor::initPlatforms()
{
    SegmentPlatform* platform = platforms;
    SegmentPlatform* end = platformsEnd;
    const Vec2* point = platformPoints;
    do {
        platform->init(this, point[0].x, point[0].y, point[1].x, point[1].y);
        platform->flags |= Platform::CATCH_FROM_BELOW;
        platform->modifier = TILE_MODIFIER_SLOW;
        platform->link();
        platform++;
        point++;
    } while (platform < end);
}

void SnowFloor::initPoints()
{
    MI_CpuClear32(platformPoints, sizeof(platformPoints));
    Vec2* end = platformPointsEnd;
    fx32 x = FIRST_POINT_X;
    Vec2* point = platformPoints;
    do {
        point->x = x;
        point->y = SNOW_HEIGHT;
        point++;
        x += POINT_DISTANCE;
    } while (point < end);
    MIi_CpuCopy32(platformPoints, surfacePoints, sizeof(platformPoints));
}

bool SnowFloor::onPrepareResources()
{
    return picture.load();
}

bool SnowFloor::loadResources()
{
    SnowFloorPicture::loadFile();
    return true;
}

Object* SnowFloor::construct()
{
    return new SnowFloor;
}
