// ov099
#include "Actors/BouncyBricks.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_TEXTURE = 0x5BD };

#define HALF_WIDTH FX32(48)
#define HEIGHT FX32(64)
#define PICTURE_SCALE FX32(256)
#define ROW_TEXTURE_HEIGHT FX32(8)
#define MOST_BULGE FX32(32)                 // to each side, if it had no height left

#define BRICK_COLOR GX_RGB(24, 24, 16)

#define THROW_VELOCITY FX32(4)
#define SCALE_STEP_MAX FX32(0.5)
#define SCALE_STEP_MIN 0x10

const ActorProfile BouncyBricks::profile = { BouncyBricks::construct, 0xE9, 0xC4, BouncyBricks::loadResources };

static inline fx16 toPicture(fx32 value) { return value >> 8; }

bool BouncyBricks::loadResources()
{
    FS::Cache::loadFile(FILE_TEXTURE, false);
    return true;
}

void BouncyBricks::updateState()
{
    (this->*updateFunction)();
}

void BouncyBricks::setType(u32 newType)
{
    static const StateFunction functions[] = { &BouncyBricks::bounceState, &BouncyBricks::sinkState };

    type = newType;
    updateFunction = functions[newType];
}

inline void BouncyBricks::throwUp()
{
    for (CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL;
         manager = manager->next[Collider::SIDE_TOP]) {
        StageActor* actor = manager->owner;
        if (actor->actorType == ACTOR_PLAYER)
            static_cast<Player*>(actor)->doBouncyBricksJump(THROW_VELOCITY, 24, true, true, 0);
        else if (actor->actorType == ACTOR_STAGE_ENTITY)
            actor->velocity.y = THROW_VELOCITY;
    }
}

// direction is where it goes: 1 is up.
void BouncyBricks::bounceState()
{
    fx32 target;
    fx32 factor;
    if (direction != 0) {
        target = FX32(1.25);
        factor = FX32(0.25);
        if (scale.y >= FX32(1))
            throwUp();
    } else {
        target = FX32(0.5);
        factor = FX32(0.0625);
    }
    if (waitTimer != 0) {
        waitTimer--;
        return;
    }
    if (Math::lerpFx32(scale.y, target, factor, SCALE_STEP_MAX, SCALE_STEP_MIN) != 0)
        return;
    waitTimer = direction != 0 ? 10 : 30;
    direction ^= 1;
}

void BouncyBricks::sinkState()
{
    fx32 target;
    fx32 factor;
    if (collider.managers[Collider::SIDE_TOP] != NULL) {
        target = FX32(0.5);
        factor = FX32(0.0625);
    } else {
        target = FX32(1);
        factor = FX32(0.25);
    }
    if (waitTimer != 0) {
        waitTimer--;
        return;
    }
    if (Math::lerpFx32(scale.y, target, factor, SCALE_STEP_MAX, SCALE_STEP_MIN) == 0)
        waitTimer = 4;
}

bool BouncyBricks::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState();
    collider.initEx(this, -HALF_WIDTH, HEIGHT, HALF_WIDTH, 0, NULL, NULL, NULL, 0, 0, &scale);
    rowHeight = toPicture(FX_Mul(scale.y, HEIGHT));
    rowHeight = FX_Div(rowHeight, FX32(ROWS));
    return true;
}

s32 BouncyBricks::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_PushMtx();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(position.x - HALF_WIDTH, position.y, position.z);
    G3_Scale(PICTURE_SCALE, PICTURE_SCALE, PICTURE_SCALE);
    G3_MaterialColorDiffAmb(BRICK_COLOR, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_TexImageParam(textureParams);
    G3_TexPlttBase(paletteParams);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx32 mostBulge = FX_Mul(FX32(1) - scale.y, MOST_BULGE);
    for (s32 i = 0; i < ROWS + 1; i++) {
        fx32 bulge = FX_Mul(mostBulge, FX_Sin(i * (0x8000 / ROWS)));
        G3_TexCoord(0, -i * ROW_TEXTURE_HEIGHT);
        G3_Vtx(toPicture(-bulge), rowHeight * i, 0);
        G3_TexCoord(HALF_WIDTH * 2, -i * ROW_TEXTURE_HEIGHT);
        G3_Vtx(toPicture(HALF_WIDTH * 2 + bulge), rowHeight * i, 0);
    }
    G3_End();
    G3_PopMtx(1);
    return 1;
}

void BouncyBricks::onCleanupResources()
{
}

s32 BouncyBricks::onDestroy()
{
    collider.unlink();
    return 1;
}

bool BouncyBricks::onPrepareResources()
{
    return texture.load(FS::Cache::getFile(FILE_TEXTURE));
}

s32 BouncyBricks::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!texture.getTextureParams(textureParams, 0))
        return 0;
    textureParams |= GX_TEXREPEAT_S | GX_TEXREPEAT_T;
    if (!texture.getPaletteParams(paletteParams, 0))
        return 0;
    setType(settings >> SETTING_TYPE_SHIFT);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collider.initEx(this, -HALF_WIDTH, HEIGHT, HALF_WIDTH, 0, NULL, NULL, NULL, 0, 0, &scale);
    collider.link();
    waitTimer = 4;
    collisionType = COLLISION_UNK1;
    return 1;
}

Object* BouncyBricks::construct()
{
    return new BouncyBricks;
}
