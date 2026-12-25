// ov010
#include "Game/Fireball.hpp"

bool FireballHandler::spawn(s8 ownerType, const Vec3& position, u8 direction, const Vec3* unused)
{
    for (s32 i = 0; i < FIREBALL_COUNT; i++) {
        if (!fireballs[i].active)
            return fireballs[i].create(ownerType, position, direction, unused, i);
    }
    return false;
}

void FireballHandler::destroyEnemy()
{
    for (s32 i = 0; i < FIREBALL_COUNT; i++) {
        if (fireballs[i].active)
            fireballs[i].destroyEnemy();
    }
}

void FireballHandler::update()
{
    for (s32 i = 0; i < FIREBALL_COUNT; i++) {
        if (fireballs[i].active)
            fireballs[i].update();
    }
}

void FireballHandler::render()
{
    s16 pivot[2] = { 0, 0 };
    for (s32 i = 0; i < FIREBALL_COUNT; i++) {
        Fireball& fireball = fireballs[i];
        if (!fireball.active)
            continue;
        Vec2 scale(fireball.scale.x, fireball.scale.y);
        OAM::Flags flags = (OAM::Flags)(u8)(fireball.drawFlags | (fireball.direction ^ OAM::FLIP_X));
        fireball.anim.drawSprite(fireball.position.x, fireball.position.y + FX32(4), flags, 0, 3, &scale, 0, pivot,
                                 OAM::SETTINGS_NONE);
    }
}

bool FireballHandler::init() const
{
    return true;
}

FireballHandler::~FireballHandler()
{
    Fireballs::fireballHandler = NULL;
}

FireballHandler::FireballHandler()
{
    Fireballs::fireballHandler = this;
    for (s32 i = 0; i < Fireball::OWNER_FIRE_BRO; i++)
        Fireballs::activeFireballs[i] = 0;
}
