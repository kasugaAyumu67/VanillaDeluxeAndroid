// ov010
#include "Game/Projectile.hpp"

namespace Projectiles {

ProjectileHandler* projectileHandler;

void destroy()
{
    projectileHandler->destroy();
}

bool spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation)
{
    return projectileHandler->spawn(type, position, timer, param, scale, rotation);
}

bool spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale)
{
    return projectileHandler->spawn(type, position, timer, direction, scale);
}

void update()
{
    projectileHandler->update();
}

void renderSingle(Projectile& projectile)
{
    projectileHandler->renderSingle(projectile);
}

void render()
{
    projectileHandler->render();
}

bool init()
{
    return projectileHandler->init();
}

}
