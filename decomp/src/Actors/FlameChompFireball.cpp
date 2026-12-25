// ov070
#include "Actors/FlameChomp.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_MODEL = 0x56D,                     // both a Flame Chomp's too
    FILE_PATTERN = 0x56E
};

enum {
    PARTICLE_BURST_1 = 0xAC,
    PARTICLE_BURST_2 = 0xAD
};

enum { FRAME_COUNT = 8 };

#define START_SPEED FX32(3)
#define SPEED FX32(1)                       // it soon slows down to it

const AcConfig FlameChompFireball::acConfig = {
    { 0, 0, FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, damagePlayerCallback
};

const ActorProfile FlameChompFireball::profile = { construct, FLAME_CHOMP_FIREBALL, 0x7D, loadResources };

void FlameChompFireball::onMegaHit()
{
    burst();
}

void FlameChompFireball::onBlueShellHit()
{
    burst();
}

void FlameChompFireball::onStarmanHit()
{
    burst();
}

void FlameChompFireball::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable())
        return;
    if (player.getShellState() == SHELL_IDLE)
        burst();
    else
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void FlameChompFireball::setDirection(u16 angle)
{
    directionX = FX_Cos(angle);
    directionY = FX_Sin(angle);
}

s32 FlameChompFireball::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

bool FlameChompFireball::updateMain()
{
    if (destroyInactive(0))
        return true;
    speed = Math::atLeast(speed - FX32(0.125), SPEED);
    fx32 velocityX = FX_Mul(speed, directionX);
    fx32 velocityY = FX_Mul(speed, directionY);
    velocity.x = velocityX;
    velocity.y = velocityY;
    targetVelocity.x = velocityX;
    targetVelocity.y = velocityY;
    applyVelocity();
    frame++;
    pattern.setFrame((frame % FRAME_COUNT) << 12);
    return true;
}

s32 FlameChompFireball::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 16;
    renderSize.y = 16;
    properties = SURVIVES_GOAL | NO_GROUND_POUND | NO_SLIDING;
    spawnSettings = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    speed = START_SPEED;
    setDirection(0);
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = 0;
    targetVelocity.z = 0;
    accelV = 0;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    frame = 0;
    return true;
}

void FlameChompFireball::burst()
{
    Particle::Handler::createParticle(PARTICLE_BURST_1, position);
    Particle::Handler::createParticle(PARTICLE_BURST_2, position);
    Base::destroy();
}

bool FlameChompFireball::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    if (!pattern.create(&model.renderObj, FS::Cache::getFile(FILE_PATTERN), 0, model.texture))
        return false;
    pattern.setFrame(0);
    return true;
}

bool FlameChompFireball::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_PATTERN, false);
    return true;
}

Object* FlameChompFireball::construct()
{
    return new FlameChompFireball;
}
