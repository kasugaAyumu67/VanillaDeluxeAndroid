// ov086
#include "Actors/TripleWheelLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_LARGE_WHEEL = 0x585,
    FILE_SMALL_WHEEL = 0x586,
    FILE_LIFT_TEXTURES = 0x588
};

#define PLATFORM_HEIGHT FX32(8)
#define SINK_DEPTH FX32(28)                 // so far under water players come off
#define SINK_DEPTH_MEGA FX32(92)

const u8 TripleWheelLift::radii[2] = { 40, 48 };
const s16 TripleWheelLift::turnSpeeds[2][2] = { { 0x100, -0x100 }, { 0x80, -0x80 } };
const u32 TripleWheelLift::modelFiles[2] = { FILE_SMALL_WHEEL, FILE_LARGE_WHEEL };
const fx32 TripleWheelLift::platformHalfWidths[2] = { FX32(20), FX32(28) };
const fx32 TripleWheelLift::pictureOffsetsX[2] = { FX32(-16), FX32(-24) };
const fx32 TripleWheelLift::widths[2] = { FX32(32), FX32(48) };

const ActorProfile TripleWheelLift::profile = {
    TripleWheelLift::construct, 0xAF, 0xD6, TripleWheelLift::loadResources
};

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

s32 TripleWheelLift::onDestroy()
{
    removePlatforms();
    return 1;
}

s32 TripleWheelLift::onRender()
{
    NNS_G3dGeFlushBuffer();
    renderLifts();
    Vec3 place(position);
    place.z -= FX32(0.5);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, wheelAngle - 0x4000);
    wheel.matrix = Game::modelMatrix;
    static const Vec3 fullSize(FX32(1), FX32(1), FX32(1));
    wheel.draw(&fullSize);
    return 1;
}

bool TripleWheelLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    wheelAngle += turnSpeed;
    throwOffSunkPlayers();
    placePlatforms();
    updatePlatforms();
    return true;
}

s32 TripleWheelLift::onCreate()
{
    s32 size = settings & SETTING_LARGE;
    large = size;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    picture.setup(0);
    width = widths[size];
    pictureOffset.x = pictureOffsetsX[size];
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    turnSpeed = turnSpeeds[(settings & SETTING_SLOW) >> 24][(settings & SETTING_CLOCKWISE) >> 16];
    radius = radii[size];
    wheelAngle = 0;
    initPlatforms(size);
    placePlatforms();
    linkPlatforms();
    return 1;
}

void TripleWheelLift::throwOffSunkPlayers()
{
    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++) {
        for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
            StageActor* rider = manager->owner;
            if (rider->actorType == ACTOR_PLAYER) {
                Player* player = (Player*)rider;
                fx32 depth = player->isMega() ? SINK_DEPTH_MEGA : SINK_DEPTH;
                if (platform->center.y + position.y < surface - depth)
                    player->doJump(FX32(1), 0, false, true, 0);
            }
        }
    }
}

void TripleWheelLift::linkPlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->link();
}

void TripleWheelLift::placePlatforms()
{
    s16 angle = wheelAngle;
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++) {
        platform->center.x = FX_Cos(angle) * radius;
        platform->center.y = FX_Sin(angle) * radius;
        angle += 0x10000 / LIFT_COUNT;
    }
}

void TripleWheelLift::renderLifts()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++) {
        Vec3 place(position);
        place.x += platform->center.x;
        place.y += platform->center.y;
        place.x = toWholePixels(place.x);
        place.y = toWholePixels(place.y);
        G3_LoadMtx43(&Game::viewMatrix);
        picture.render(place, pictureOffset, width, 0);
    }
}

void TripleWheelLift::updatePlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->follow();
}

void TripleWheelLift::removePlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->unlink();
}

void TripleWheelLift::initPlatforms(s32 large)
{
    fx32 halfWidth = platformHalfWidths[large];
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->init(this, 0, 0, PLATFORM_HEIGHT, halfWidth, -halfWidth, 0, 0, NULL);
}

bool TripleWheelLift::onPrepareResources()
{
    if (!wheel.create(FS::Cache::getFile(modelFiles[large & 1]), 0, 0))
        return false;
    return picture.load(FILE_LIFT_TEXTURES);
}

bool TripleWheelLift::loadResources()
{
    FS::Cache::loadFile(FILE_SMALL_WHEEL, false);
    FS::Cache::loadFile(FILE_LARGE_WHEEL, false);
    LiftPicture::loadFile(FILE_LIFT_TEXTURES);
    return resetDepth();
}

Object* TripleWheelLift::construct()
{
    return new TripleWheelLift;
}
