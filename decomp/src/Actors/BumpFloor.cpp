// ov097
#include "Actors/BumpFloor.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"

enum {
    FILE_MIDDLE = 0x546,
    FILE_LEFT = 0x547,
    FILE_RIGHT = 0x548
};

enum { OBJECT_COIN = 0x42 };

enum {
    END_HEIGHTS = 4,                        // the steps of an end of the floor
    HIT_COOLDOWN = 8
};

#define STEP_WIDTH FX32(4)
#define BUMP_RADIUS FX32(16)
#define BUMP_VELOCITY FX32(1)
#define BUMP_GRAVITY FX32(0.125)
#define PLAYER_OFFSET FX32(3)               // from the player's position to where it hits

// Vertices are in units of 64 pixels.
#define VERTEX(value) ((value) >> 6)
#define SURFACE_TOP VERTEX(FX32(5))
#define SURFACE_BOTTOM VERTEX(FX32(-11))

const u16 BumpFloorRenderer::textureFiles[PART_COUNT] = { FILE_MIDDLE, FILE_LEFT, FILE_RIGHT };

const CollisionMgr::PointSensor BumpFloor::defaultTopSensor(
    CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_THROUGH_BROKEN | CollisionMgr::SENSOR_BUMP_COINS, 0, FX32(12));

const ActorProfile BumpFloor::profile = { construct, 0xBC, 0xEA, loadResources };

bool FloorBump::start(fx32 x, s8 playerID)
{
    if (!isIdle())
        return false;
    this->x = x;
    this->playerID = playerID;
    beginMove();
    return true;
}

void FloorBump::update()
{
    (this->*updateFunction)();
}

void FloorBump::create(fx32 x)
{
    this->x = x;
    playerID = -1;
    beginIdle();
}

void FloorBump::beginMove()
{
    velocity = BUMP_VELOCITY;
    updateFunction = &FloorBump::moveState;
}

void FloorBump::beginIdle()
{
    height = 0;
    updateFunction = &FloorBump::idleState;
}

void FloorBump::moveState()
{
    velocity -= BUMP_GRAVITY;
    height += velocity;
    if (height <= 0)
        beginIdle();
}

void FloorBump::idleState()
{
}

static inline void sendEdge(fx32 s, fx32 x, fx32 height)
{
    G3_TexCoord(s, 0);
    G3_VtxXY(x, height + SURFACE_TOP);
    G3_TexCoord(s, FX32(16));
    G3_VtxXY(x, height + SURFACE_BOTTOM);
}

static inline void sendQuad(fx32 left, fx32 right, fx32 height, fx32 width)
{
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, height + SURFACE_TOP);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, height + SURFACE_BOTTOM);
    G3_TexCoord(width, FX32(16));
    G3_VtxXY(right, height + SURFACE_BOTTOM);
    G3_TexCoord(width, 0);
    G3_VtxXY(right, height + SURFACE_TOP);
    G3_End();
}

// From height to last. Where the floor is level the edges between are left out.
static inline void sendStrip(const TextureInfo& info, const fx16*& height, const fx16* last, fx32& x, bool first)
{
    if (height >= last)
        return;
    TextureHelper::bindTexture(info);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx16 previous = *height++;
    if (first) {
        G3_TexCoord(0, 0);
        G3_Vtx(x, previous + SURFACE_TOP, 0);
        G3_TexCoord(0, FX32(16));
        G3_VtxXY(x, previous + SURFACE_BOTTOM);
    } else {
        sendEdge(0, x, previous);
    }
    x += VERTEX(STEP_WIDTH);
    fx32 s = STEP_WIDTH;
    for (; height < last; height++) {
        fx16 current = height[0];
        if (current != previous || current != height[1])
            sendEdge(s, x, current);
        previous = current;
        s += STEP_WIDTH;
        x += VERTEX(STEP_WIDTH);
    }
    sendEdge(s, x, *height);
    G3_End();
}

void BumpFloorRenderer::render(const Vec3& position, const fx16* heights, s32 count, fx32 left, bool flat)
{
    if (flat) {
        s32 steps = count - 1;
        fx32 height = heights[0];
        fx32 x = VERTEX(left);
        TextureHelper::beginRender(position, TextureHelper::vertexScale);

        TextureHelper::bindTexture(infos[PART_LEFT]);
        s32 endSteps = count <= END_HEIGHTS ? steps : END_HEIGHTS;
        fx32 middle = x + VERTEX(endSteps * STEP_WIDTH);
        G3_Begin(GX_BEGIN_QUADS);
        G3_TexCoord(0, 0);
        G3_Vtx(x, height + SURFACE_TOP, 0);
        G3_TexCoord(0, FX32(16));
        G3_VtxXY(x, height + SURFACE_BOTTOM);
        G3_TexCoord(endSteps * STEP_WIDTH, FX32(16));
        G3_VtxXY(middle, height + SURFACE_BOTTOM);
        G3_TexCoord(endSteps * STEP_WIDTH, 0);
        G3_VtxXY(middle, height + SURFACE_TOP);
        G3_End();

        TextureHelper::bindTexture(infos[PART_MIDDLE]);
        fx32 middleWidth = (steps - 2 * END_HEIGHTS) * STEP_WIDTH;
        fx32 right = middle + VERTEX(middleWidth);
        sendQuad(middle, right, height, middleWidth);

        TextureHelper::bindTexture(infos[PART_RIGHT]);
        sendQuad(right, right + VERTEX(FX32(16)), height, FX32(16));
        return;
    }
    if (count < 2)
        return;
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    const fx16* end = heights + count;
    fx32 x = VERTEX(left);
    sendStrip(infos[PART_LEFT], heights, count <= END_HEIGHTS ? end - 1 : heights + END_HEIGHTS, x, true);
    sendStrip(infos[PART_MIDDLE], heights, end - 1 - END_HEIGHTS, x, false);
    sendStrip(infos[PART_RIGHT], heights, end - 1, x, false);
}

void BumpFloorRenderer::create()
{
    for (u32 i = 0; i < PART_COUNT; i++)
        TextureHelper::setupTexture(textures[i], infos[i], GX_TEXREPEAT_S, 0, 0);
}

bool BumpFloorRenderer::prepareTextures()
{
    for (u32 i = 0; i < PART_COUNT; i++) {
        if (!textures[i].load(FS::Cache::getFile(textureFiles[i])))
            return false;
    }
    return true;
}

void BumpFloorRenderer::loadTextures()
{
    for (u32 i = 0; i < PART_COUNT; i++)
        FS::Cache::loadFile(textureFiles[i], false);
}

inline bool BumpFloor::isFlat() const
{
    for (const FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++) {
        if (!bump->isIdle())
            return false;
    }
    return true;
}

inline void BumpFloor::raise(s32 index, u32 count, s16 angle, fx32 height)
{
    if ((u32)index >= count)
        return;
    fx32 raised = FX_Mul(FX_Sin(angle) + FX32(1), height) >> 6;
    if (heights[index] < raised)
        heights[index] = raised;
}

BumpFloor::~BumpFloor()
{
}

s32 BumpFloor::onDestroy()
{
    collider.unlink();
    return true;
}

s32 BumpFloor::onRender()
{
    updateHeights();
    bool flat = isFlat();
    NNS_G3dGeFlushBuffer();
    Vec3 place(position);
    wrapPosition(place, NULL, true);
    G3_LoadMtx43(&Game::viewMatrix);
    renderer.render(place, heights, heightCount, left, flat);
    if (Game::wrapType == 1) {              // at the other end of the area, too
        if (place.x >> 19 != 0)
            place.x -= FX32(256);
        else
            place.x += FX32(256);
        G3_LoadMtx43(&Game::viewMatrix);
        renderer.render(place, heights, heightCount, left, flat);
    }
    return true;
}

// Each bump is a wave, from its lowest point to the next.
void BumpFloor::updateHeights()
{
    u32 count = heightCount;
    MI_CpuClear16(heights, count * sizeof(fx16));
    for (FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++) {
        s16 angle = -0x3000;
        if (Game::wrapType != 0) {
            fx32 x = (((bump->x & Game::wrapX) - (left & Game::wrapX)) & Game::wrapX) - BUMP_RADIUS;
            for (s32 i = 0; i < BUMP_HEIGHTS; i++) {
                x &= Game::wrapX;
                raise(x / STEP_WIDTH, count, angle, bump->height);
                angle += 0x2000;
                x += STEP_WIDTH;
            }
        } else {
            s32 index = (bump->x - left - BUMP_RADIUS) / STEP_WIDTH;
            s32 end = index + BUMP_HEIGHTS;
            for (; index < end; index++) {
                raise(index, count, angle, bump->height);
                angle += 0x2000;
            }
        }
    }
}

bool BumpFloor::updateMain()
{
    if (destroyInactive(0))
        return true;
    checkActors();
    for (FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++) {
        if (!bump->isIdle())
            collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        bump->update();
    }
    collider.updatePosition();
    return true;
}

s32 BumpFloor::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    renderer.create();
    u32 tiles = (settings & SETTING_WIDTH) + 1;
    left = -(s32)(tiles * FX32(8));
    fx32 colliderLeft = left + FX32(2);
    collider.initEx(this, colliderLeft, FX32(4), -colliderLeft, FX32(-8), NULL, NULL, NULL, 0, LAYER_FRONT, NULL);
    collider.link();
    heightCount = tiles * HEIGHTS_PER_TILE + 1;
    topSensor = defaultTopSensor;
    renderSize.x = tiles * 16;
    renderSize.y = 32;
    for (FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++)
        bump->create(0);
    return true;
}

inline void BumpFloor::startBump(const CollisionMgr& manager)
{
    s8 playerID = manager.playerID;
    if ((u32)playerID >= 2)
        return;
    fx32 x = manager.linkedPosition->x + PLAYER_OFFSET;
    for (FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++) {
        if (bump->start(x - position.x, playerID)) {
            topSensor.x = x - position.x;
            collisionMgr.init(this, NULL, &topSensor, NULL, NULL);
            collisionMgr.playerID = playerID;
            linkedPlayerID = playerID;
            break;
        }
    }
}

inline void BumpFloor::throwOff(StageActor& actor)
{
    for (FloorBump* bump = bumps; bump < bumps + BUMP_COUNT; bump++) {
        if (bump->isIdle())
            continue;
        fx32 distance = actor.position.x - (bump->x + position.x);
        if (distance < -BUMP_RADIUS || distance >= BUMP_RADIUS)
            continue;
        if (actor.actorType == ACTOR_PLAYER) {
            static_cast<Player&>(actor).doPlayerBump(Vec2(distance < 0 ? FX32(-0.75) : FX32(0.75), FX32(3)), false);
            break;
        }
        if (actor.actorType == ACTOR_STAGE_ENTITY) {
            StageEntity& entity = static_cast<StageEntity&>(actor);
            if (entity.updateStateID == UPDATE_CARRIED || entity.id == OBJECT_COIN || entity.cooldownC != 0)
                continue;
            entity.properties &= ~PROPERTY_1;
            entity.cooldownC = HIT_COOLDOWN;
            entity.linkPlayer(bump->playerID);
            entity.collisionType |= COLLISION_BLOCK;
            entity.blockHitDirection = getDirectionOf(distance);
            break;
        }
    }
}

void BumpFloor::checkActors()
{
    for (CollisionMgr* manager = collider.managers[Collider::SIDE_BOTTOM]; manager != NULL;
            manager = manager->next[Collider::SIDE_BOTTOM]) {
        if (manager->owner != NULL && manager->owner->actorType == ACTOR_PLAYER)
            startBump(*manager);
    }
    for (CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL;
            manager = manager->next[Collider::SIDE_TOP]) {
        if (manager->owner != NULL)
            throwOff(*manager->owner);
    }
}

bool BumpFloor::onPrepareResources()
{
    return renderer.prepareTextures();
}

bool BumpFloor::loadResources()
{
    BumpFloorRenderer::loadTextures();
    return true;
}

Object* BumpFloor::construct()
{
    return new BumpFloor;
}
