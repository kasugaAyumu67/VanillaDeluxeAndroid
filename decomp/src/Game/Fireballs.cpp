// ov010
#include "Game/Fireball.hpp"

namespace Fireballs {

s8 activeFireballs[Fireball::OWNER_COUNT];
FireballHandler* fireballHandler;

bool spawnFireBroFireball(const Vec3& position, u8 direction)
{
    if (activeFireballs[Fireball::OWNER_PIRANHA_PLANT] >= ENEMY_LIMIT)      // not its own number: that isn't limited
        return false;
    Vec3 size(0x1E99, 0x1E99, 0x1E99);
    return spawn(Fireball::OWNER_FIRE_BRO, position, direction, &size);
}

bool spawnPiranhaPlantFireball(const Vec3& position, u8 direction, const Vec3* unused)
{
    if (activeFireballs[Fireball::OWNER_PIRANHA_PLANT] >= ENEMY_LIMIT)
        return false;
    return spawn(Fireball::OWNER_PIRANHA_PLANT, position, direction, unused);
}

bool spawnPlayerFireball(s8 playerID, const Vec3& position, u8 direction)
{
    if (activeFireballs[playerID] >= PLAYER_LIMIT)
        return false;
    Vec3 size(0x1E99, 0x1E99, 0x1E99);
    return spawn(playerID, position, direction, &size);
}

bool spawn(s8 ownerType, const Vec3& position, u8 direction, const Vec3* unused)
{
    return fireballHandler->spawn(ownerType, position, direction, unused);
}

void destroyEnemyFireballs()
{
    fireballHandler->destroyEnemy();
}

void update()
{
    fireballHandler->update();
}

void render()
{
    fireballHandler->render();
}

bool init()
{
    return fireballHandler->init();
}

bool loadResources()
{
    return true;
}

}
