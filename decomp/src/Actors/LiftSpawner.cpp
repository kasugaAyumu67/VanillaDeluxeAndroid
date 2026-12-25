// ov020
#include "Actors/LiftSpawner.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"

enum { OBJECT_PASSING_LIFT = 0xB2 };

enum {
    SPAWN_TIME = 128,
    FIRST_COUNT = 4                         // at once, as if they had been there before
};

#define LIFT_WIDTH FX32(64)
#define PLATFORM_MARGIN FX32(4)

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const LiftSpawner::Kind LiftSpawner::kinds[KIND_COUNT] = {
    { PassingLift::DIRECTION_UP, PassingLift::DIRECTION_UP },
    { PassingLift::DIRECTION_DOWN, PassingLift::DIRECTION_DOWN },
    { PassingLift::DIRECTION_RIGHT, PassingLift::DIRECTION_RIGHT },
    { PassingLift::DIRECTION_LEFT, PassingLift::DIRECTION_LEFT }
};
const PassingLift::Movement PassingLift::movements[DIRECTION_COUNT] = {
    { 0, FX32(-16), 0, FX32(1) },
    { 0, FX32(16), 0, FX32(-1) },
    { FX32(64), 0, FX32(-1), 0 },
    { FX32(-64), 0, FX32(1), 0 }
};

const ActorProfile LiftSpawner::profile = { LiftSpawner::construct, 0xB1, 0xD8, Lift::loadResources };
const ActorProfile PassingLift::profile = { PassingLift::construct, OBJECT_PASSING_LIFT, 0xD9, Lift::loadResources };

LiftSpawner::~LiftSpawner()
{
}

bool LiftSpawner::updateMain()
{
    if (!keepsActive && destroyInactive(0))
        return true;
    timer--;
    if (timer == 0) {
        timer = SPAWN_TIME;
        spawnActor(OBJECT_PASSING_LIFT, kind->settings | keepsActive << 28, &position, NULL, NULL, NULL);
    }
    return true;
}

s32 LiftSpawner::onCreate()
{
    visible = false;
    collisionType = COLLISION_UNK1;
    keepsActive = (settings & SETTING_KEEP_ACTIVE) >> 28;
    kind = &kinds[(settings & SETTING_KIND) >> 16];
    timer = SPAWN_TIME;
    Vec3 place = position;
    const PassingLift::Movement& movement = PassingLift::movements[kind->direction];
    fx32 stepX = movement.velocityX * SPAWN_TIME;
    fx32 stepY = movement.velocityY * SPAWN_TIME;
    u32 liftSettings = kind->settings | (settings & SETTING_KEEP_ACTIVE);
    for (s32 i = 0; i < FIRST_COUNT; i++) {
        spawnActor(OBJECT_PASSING_LIFT, liftSettings, &place, NULL, NULL, NULL);
        place.x += stepX;
        place.y += stepY;
    }
    return 1;
}

Object* LiftSpawner::construct()
{
    return new LiftSpawner;
}

PassingLift::~PassingLift()
{
}

s32 PassingLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 PassingLift::onRender()
{
    static const Vec3 offset(0, 0, 0);
    NNS_G3dGeFlushBuffer();
    Vec3 place = position;
    wrapPosition(place, NULL, true);
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, offset, LIFT_WIDTH, 0);
    return 1;
}

bool PassingLift::updateMain()
{
    if (!keepsActive && destroyInactive(0))
        return true;
    updateVerticalVelocity();
    applyVelocity();
    platform.follow();
    if (velocity.y > 0) {
        // One that rises goes away above the highest place that a player's camera can show.
        fx32 top = 0x7FFFFFFF;
        u32 mask = Game::getPlayerSpawnMask();
        for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
            if (mask & 1 && Stage::scrollLimitTop[i] < top)
                top = Stage::scrollLimitTop[i];
            mask >>= 1;
        }
        if (position.y >= -top + FX32(32)) {
            Base::destroy();
            return true;
        }
    }
    FxRect box;
    box.x = viewOffset.x << 12;
    box.y = viewOffset.y << 12;
    box.halfWidth = LIFT_WIDTH / 2;
    box.halfHeight = FX32(8);
    if (isOutOfView(position, box, viewID))
        Base::destroy();
    return true;
}

s32 PassingLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    keepsActive = (settings & SETTING_KEEP_ACTIVE) >> 28;
    const Movement& movement = movements[settings & SETTING_DIRECTION];
    position.x += movement.offsetX;
    position.y += movement.offsetY;
    picture.setup(0);
    activeSize.x = 64;
    activeSize.y = 384;
    viewOffset.x = 32;
    viewOffset.y = -8;
    renderSize.x = 64;
    renderSize.y = 16;
    platform.init(this, 0, 0, 0, LIFT_WIDTH + PLATFORM_MARGIN, -PLATFORM_MARGIN, 0, LAYER_FRONT, NULL);
    platform.link();
    velocity.x = movement.velocityX;
    velocity.y = movement.velocityY;
    velocity.z = 0;
    targetVelocity.x = movement.velocityX;
    targetVelocity.y = movement.velocityY;
    targetVelocity.z = 0;
    accelV = 0;
    return 1;
}

Object* PassingLift::construct()
{
    return new PassingLift;
}
