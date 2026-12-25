// ov088
#include "Actors/Swing.hpp"
#include "Game/Game.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_SWING_MODEL = 0x5D9 };

// The seat, from where it hangs, at full size.
#define SEAT_Y FX32(-112)
#define SEAT_HALF_WIDTH FX32(64)

const ActorProfile Swing::profile = { Swing::construct, 0xE4, 0xBF, Swing::loadResources };

bool Swing::loadResources()
{
    FS::Cache::loadFile(FILE_SWING_MODEL, false);
    return true;
}

bool Swing::updateMain()
{
    swingAngle += swingSpeed;
    rotation.z = FX_Mul(reach, FX_Sin(swingAngle));
    platform.angle = rotation.z;
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 Swing::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::rotateY(Game::modelMatrix, angle.y);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

void Swing::onCleanupResources()
{
}

s32 Swing::onDestroy()
{
    platform.unlink();
    return 1;
}

bool Swing::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_SWING_MODEL), 0, 0);
}

s32 Swing::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    fx32 size = (settings >> SETTING_SCALE_SHIFT) << 11;
    if (size == 0)
        size = FX32(0.5);
    scale.x = size;
    scale.y = size;
    scale.z = size;
    reach = (settings >> SETTING_REACH_SHIFT & 0xF) << 10;
    swingSpeed = (settings >> SETTING_SPEED_SHIFT & 0xF) << 6;
    swingAngle = swingSpeed * Game::actorTimer + ((settings >> SETTING_START_SHIFT & 0xF) << 12);
    rotation.z = FX_Mul(reach, FX_Sin(swingAngle));
    platform.init(this, 0, 0, SEAT_Y, SEAT_HALF_WIDTH, -SEAT_HALF_WIDTH, rotation.z, 0, &scale);
    platform.link();
    collisionType = COLLISION_UNK1;
    return 1;
}

Object* Swing::construct()
{
    return new Swing;
}
