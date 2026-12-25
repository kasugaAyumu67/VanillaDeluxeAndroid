// ov087
#include "Actors/SpinningLog.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x5FC };

// Of the rolling, angles a frame.
#define SPEED_LIMIT 0x400
#define START_SPEED 0x80
#define STEP 2

#define THROW_OFF_ANGLE 0x4000

const ActorProfile SpinningLog::profile = { construct, 0xE3, 0xBE, loadResources };
const RotatingPlatformInfo SpinningLog::platformInfo = { 0, 0, FX32(32), FX32(128), FX32(-128), 0, 0 };

bool SpinningLog::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

bool SpinningLog::updateMain()
{
    if (platform.managers != NULL) {
        if (velH < SPEED_LIMIT) {
            velH += STEP;
            if (velH >= START_SPEED)
                velH += STEP;
        }
        rolledAngle += velH;
        if (rolledAngle >= THROW_OFF_ANGLE)
            platform.unlink();
        ridden = true;
    } else {
        if (ridden) {
            ridden = false;
            if (velH < START_SPEED)
                velH = START_SPEED;
        }
        if (velH > 0)
            velH -= STEP;
        rolledAngle = 0;
        if (!platform.linked)
            platform.link();
    }
    rotation.x += velH;
    platform.setHeight(FX_Mul(FX_CosIdx(rolledAngle), platformInfo.height), scale.y);
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 SpinningLog::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::rotateY(Game::modelMatrix, angle.y);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

void SpinningLog::onCleanupResources()
{
}

s32 SpinningLog::onDestroy()
{
    platform.unlink();
    return true;
}

bool SpinningLog::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

s32 SpinningLog::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    platform.init(this, platformInfo, &scale);
    platform.link();
    collisionType = COLLISION_UNK1;
    ridden = false;
    return true;
}

Object* SpinningLog::construct()
{
    return new SpinningLog;
}
