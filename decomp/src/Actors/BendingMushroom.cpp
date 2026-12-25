// ov090
#include "Actors/BendingMushroom.hpp"
#include "Game/Game.hpp"
#include "Graphics/QuadStrip.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_STEM = 0x53C };

#define SEGMENT_LENGTH FX32(12.5)
#define STEM_LENGTH (BendingMushroomStem::SEGMENT_COUNT * SEGMENT_LENGTH)
#define STEM_HALF_WIDTH FX32(12)
#define PICTURE_SCALE FX32(256)
static inline fx16 toPoint(fx32 value) { return value >> 8; }

// From where the last segment begins.
#define CAP_HEIGHT SEGMENT_LENGTH
#define SURFACE_HEIGHT (CAP_HEIGHT + FX32(12))
#define SLOPE_WIDTH FX32(8)

#define PLAYER_DISTANCE FX32(12)
#define MAX_BEND_SPEED 0x180
#define MAX_ANGLE 0x3000
#define ANGLE_UNSET (-0x7FFF)

const ActorProfile BendingMushroom::profile = {
    BendingMushroom::construct, 0x69, 0xA5, BendingMushroom::loadResources
};

// Both sides of an edge, that many segments below the stem's end.
#define EDGE(segments) (segments) * 200 << 16, 24 << 4 | (segments) * 200 << 16

const u32 BendingMushroom::stemTexCoords[BendingMushroomStem::VERTEX_COUNT] = {
    EDGE(8), EDGE(7), EDGE(6), EDGE(5), EDGE(4), EDGE(3), EDGE(2), EDGE(1), EDGE(0)
};

inline void BendingMushroom::setBendAccel()
{
    const s16 accels[] = { 3, 6, 12, MAX_BEND_SPEED };
    bendAccel = accels[settings & SETTING_BEND_SPEED];
}

s32 BendingMushroom::onDestroy()
{
    return 1;
}

void BendingMushroom::onCleanupResources()
{
}

s32 BendingMushroom::onRender()
{
    cap.render(pictureOrigin, angle);
    stem.render(pictureOrigin);
    return 1;
}

bool BendingMushroom::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 BendingMushroom::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    angle = 0;
    lastAngle = ANGLE_UNSET;
    side = BendingMushroomCap::SIDE_NONE;
    bendSpeed = 0;
    setBendAccel();
    pictureOrigin.x = position.x;
    pictureOrigin.y = position.y - STEM_LENGTH / 2;
    pictureOrigin.z = position.z;
    stem.setup();
    u32 middles = (settings & SETTING_WIDTH) >> 4;
    cap.middles = middles;
    cap.setup();
    cap.cap.setup(CAP_HEIGHT, middles);
    switchState(&BendingMushroom::mainState, NULL);
    return 1;
}

bool BendingMushroom::updateState(void* arg)
{
    if (!isSet(updateFunction))
        return false;
    return (this->*updateFunction)(arg);
}

void BendingMushroom::bend(s32 newSide)
{
    switch (newSide) {
    case BendingMushroomCap::SIDE_NONE:
        if (side != BendingMushroomCap::SIDE_NONE) {
            bendAccel = bendSpeed >> 3;
            if (bendAccel < 0)
                bendAccel = -bendAccel;
            bendSpeed = 0;
        }
        bendSpeed += bendAccel;
        if (bendSpeed > MAX_BEND_SPEED)
            bendSpeed = MAX_BEND_SPEED;
        if (angle > 0) {
            angle -= bendSpeed;
            if (angle < 0)
                angle = 0;
        } else if (angle < 0) {
            angle += bendSpeed;
            if (angle > 0)
                angle = 0;
        } else {
            bendSpeed = 0;
        }
        side = BendingMushroomCap::SIDE_NONE;
        break;
    case BendingMushroomCap::SIDE_LEFT:
        if (side == BendingMushroomCap::SIDE_NONE)
            setBendAccel();
        bendSpeed += bendAccel;
        if (bendSpeed > MAX_BEND_SPEED)
            bendSpeed = MAX_BEND_SPEED;
        angle += bendSpeed;
        if (angle > MAX_ANGLE)
            angle = MAX_ANGLE;
        side = BendingMushroomCap::SIDE_LEFT;
        break;
    case BendingMushroomCap::SIDE_RIGHT:
        if (side == BendingMushroomCap::SIDE_NONE)
            setBendAccel();
        bendSpeed += bendAccel;
        if (bendSpeed > MAX_BEND_SPEED)
            bendSpeed = MAX_BEND_SPEED;
        angle -= bendSpeed;
        if (angle < -MAX_ANGLE)
            angle = -MAX_ANGLE;
        side = BendingMushroomCap::SIDE_RIGHT;
        break;
    }
}

bool BendingMushroom::mainState(void*)
{
    if (updateStep == 0) {
        cap.initPlatforms(this);
        updateStep++;
    } else if (updateStep != -1) {
        bend(cap.getPlayerSide(position.x));
        if (angle != lastAngle) {
            Vec3 end;
            stem.bend(end, angle);
            cap.offset.x = end.x;
            cap.offset.y = end.y;
            cap.offset.z = end.z;
            cap.initPlatforms(this);
            lastAngle = angle;
        } else {
            cap.updatePlatforms(this);
        }
    }
    return true;
}

bool BendingMushroom::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool BendingMushroom::onPrepareResources()
{
    if (!stem.texture.load(FS::Cache::getFile(FILE_STEM)))
        return false;
    return cap.cap.load(MushroomCap::TYPE_PURPLE);
}

bool BendingMushroom::loadResources()
{
    FS::Cache::loadFile(FILE_STEM, false);
    MushroomCap::loadFile(MushroomCap::TYPE_PURPLE);
    return true;
}

void BendingMushroomCap::render(const Vec3& stemPlace, u16 angle)
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_PushMtx();
    cap.render(Vec3(stemPlace.x + offset.x, stemPlace.y + offset.y, stemPlace.z + offset.z), angle);
    G3_PopMtx(1);
}

s32 BendingMushroomCap::getPlayerSide(fx32 x)
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++) {
        for (PlatformMgr* manager = platforms[i].managers; manager != NULL; manager = manager->next) {
            StageActor* rider = manager->owner;
            if (rider->actorType != ACTOR_PLAYER)
                continue;
            fx32 distance = rider->position.x - x;
            if (distance > PLAYER_DISTANCE)
                return SIDE_RIGHT;
            if (distance < -PLAYER_DISTANCE)
                return SIDE_LEFT;
        }
    }
    return SIDE_NONE;
}

void BendingMushroomCap::rotatePoints(Vec2* turned, s16 angle)
{
    fx16 sin = FX_Sin(angle);
    fx16 cos = FX_Cos(angle);
    for (u32 i = 0; i < POINT_COUNT; i++) {
        turned[i].x = (points[i].x * cos - points[i].y * sin) >> 12;
        turned[i].y = (points[i].x * sin + points[i].y * cos) >> 12;
    }
}

// Platforms go where their owner is, so it is moved to the cap for a moment.
void BendingMushroomCap::updatePlatforms(BendingMushroom* owner)
{
    if (owner == NULL)
        return;
    Vec3 ownerPosition(owner->position);
    Vec2 turned[POINT_COUNT];
    rotatePoints(turned, owner->angle);     // for nothing: the platforms have them already
    for (s32 i = 0; i < PLATFORM_COUNT; i++) {
        owner->position.x = owner->pictureOrigin.x + offset.x;
        owner->position.y = owner->pictureOrigin.y + offset.y;
        owner->position.z = owner->pictureOrigin.z + offset.z;
        platforms[i].update();
    }
    owner->position.x = ownerPosition.x;
    owner->position.y = ownerPosition.y;
    owner->position.z = ownerPosition.z;
}

void BendingMushroomCap::initPlatforms(BendingMushroom* owner)
{
    if (owner == NULL)
        return;
    Vec3 ownerPosition(owner->position);
    Vec2 turned[POINT_COUNT];
    rotatePoints(turned, owner->angle);
    for (s32 i = 0; i < PLATFORM_COUNT; i++) {
        owner->position.x = owner->pictureOrigin.x + offset.x;
        owner->position.y = owner->pictureOrigin.y + offset.y;
        owner->position.z = owner->pictureOrigin.z + offset.z;
        platforms[i].init(owner, Vec2(turned[i]), Vec2(turned[i + 1]));
        platforms[i].link();
    }
    owner->position.x = ownerPosition.x;
    owner->position.y = ownerPosition.y;
    owner->position.z = ownerPosition.z;
}

void BendingMushroomCap::setup()
{
    fx32 halfWidth = (middles + 2) * FX32(16);
    points[0].x = -halfWidth;
    points[0].y = CAP_HEIGHT;
    points[1].x = -halfWidth + SLOPE_WIDTH;
    points[1].y = SURFACE_HEIGHT;
    points[2].x = halfWidth - SLOPE_WIDTH;
    points[2].y = SURFACE_HEIGHT;
    points[3].x = halfWidth;
    points[3].y = CAP_HEIGHT;
}

void BendingMushroomStem::render(const Vec3& position)
{
    QuadStrip::texCoords = BendingMushroom::stemTexCoords;
    QuadStrip::vertexCount = VERTEX_COUNT;
    QuadStrip::scale.x = PICTURE_SCALE;
    QuadStrip::scale.y = PICTURE_SCALE;
    QuadStrip::scale.z = PICTURE_SCALE;
    QuadStrip::vertices = vertices;
    QuadStrip::texImageParam = textureParams;
    QuadStrip::texPlttBase = paletteParams;
    QuadStrip::draw(Vec3(position));
}

void BendingMushroomStem::bend(Vec3& end, s16 angle)
{
    s16 step = angle / (SEGMENT_COUNT - 1);
    s16 turn = 0;
    fx32 x = 0;
    fx32 y = -STEM_LENGTH / 2;
    vertices[0].x = toPoint(-STEM_HALF_WIDTH);
    vertices[0].y = toPoint(-STEM_LENGTH / 2);
    vertices[1].x = toPoint(STEM_HALF_WIDTH);
    vertices[1].y = toPoint(-STEM_LENGTH / 2);
    for (s32 i = 1; i <= SEGMENT_COUNT; i++) {
        x += FX_Mul(FX_Cos(turn + 0x4000), SEGMENT_LENGTH);
        y += FX_Mul(FX_Sin(turn + 0x4000), SEGMENT_LENGTH);
        if (i == SEGMENT_COUNT - 1) {
            end.x = x;
            end.y = y;
            end.z = FX32(1);
        }
        fx32 sideX = FX_Mul(FX_Cos(turn), STEM_HALF_WIDTH);
        fx32 sideY = FX_Mul(FX_Sin(turn), STEM_HALF_WIDTH);
        vertices[i * 2].x = toPoint(x - sideX);
        vertices[i * 2].y = toPoint(y - sideY);
        vertices[i * 2 + 1].x = toPoint(x + sideX);
        vertices[i * 2 + 1].y = toPoint(y + sideY);
        turn += step;
    }
}

void BendingMushroomStem::setup()
{
    u32 params;
    texture.getTextureParams(params, 0);
    textureParams = params & ~GX_TEXREPEAT_MASK;
    texture.getPaletteParams(params, 0);
    paletteParams = params;
}

Object* BendingMushroom::construct()
{
    return new BendingMushroom;
}
