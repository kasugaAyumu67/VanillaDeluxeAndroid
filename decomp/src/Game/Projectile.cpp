// ov010
#include "Game/Projectile.hpp"
#include "Game/StageView.hpp"
#include "Math/Math.hpp"

ActiveCollider Projectile::activeCollider;
CollisionMgr Projectile::collisionManager;
PlatformMgr Projectile::platformManager;
Projectile::StateFunction Projectile::createTable[TYPE_COUNT] = {
    &Projectile::createBoomerang,
    &Projectile::createHammer,
    &Projectile::createSledgehammer,
    &Projectile::createMummipokeyStone,
    &Projectile::createDryBowserBone
};

void ProjectileModel::render(Projectile& projectile)
{
}

bool ProjectileModel::create()
{
    return true;
}

ProjectileModel::~ProjectileModel()
{
}

ProjectileModel::ProjectileModel()
{
}

void Projectile::applyVelocity()
{
    VEC_Add(&position, &velocity, &position);
}

void Projectile::updateVerticalVelocity()
{
    if (velocity.y < targetVelocityY) {
        fx32 speed = velocity.y - accelY;
        velocity.y = speed > targetVelocityY ? targetVelocityY : speed;
    } else if (velocity.y > targetVelocityY) {
        fx32 speed = velocity.y + accelY;
        velocity.y = speed < targetVelocityY ? targetVelocityY : speed;
    }
}

bool Projectile::switchUpdate(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

void Projectile::update()
{
    if (!isSet(updateFunction))
        return;
    Math::tick(userTimers[0]);
    Math::tick(userTimers[1]);
    (this->*updateFunction)();
}

bool Projectile::switchRender(StateFunction function)
{
    if (renderFunction == function)
        return true;
    if (isSet(renderFunction)) {
        renderStep = -1;
        (this->*renderFunction)();
    }
    renderFunction = function;
    renderStep = 0;
    (this->*renderFunction)();
    return true;
}

void Projectile::render()
{
    if (isSet(renderFunction))
        (this->*renderFunction)();
}

void Projectile::destroy()
{
    active = false;
    playerID = 0xFF;
    updateFunction = NULL;
    renderFunction = NULL;
    param = 0;
}

bool Projectile::spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation)
{
    this->type = type;
    this->position = position;
    userTimers[0] = timer;
    this->param = param;
    viewID = StageView::getAt(this->position);
    if (scale == NULL) {
        this->scale.x = FX32(1);
        this->scale.y = FX32(1);
        this->scale.z = FX32(1);
    } else {
        this->scale = *scale;
    }
    if (rotation == NULL) {
        this->rotation.x = 0;
        this->rotation.y = 0;
        this->rotation.z = 0;
    } else {
        this->rotation = *rotation;
    }
    (this->*createTable[this->type])();
    if (modelID != NO_MODEL && Projectiles::projectileHandler->models[modelID] == NULL) {
        active = false;
        return false;
    }
    active = true;
    return true;
}

bool Projectile::spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale)
{
    this->type = type;
    this->position = position;
    userTimers[0] = timer;
    this->direction = direction;
    viewID = StageView::getAt(this->position);
    if (scale == NULL) {
        this->scale.x = FX32(1);
        this->scale.y = FX32(1);
        this->scale.z = FX32(1);
    } else {
        this->scale = *scale;
    }
    (this->*createTable[this->type])();
    if (modelID != NO_MODEL && Projectiles::projectileHandler->models[modelID] == NULL) {
        active = false;
        return false;
    }
    active = true;
    return true;
}

Projectile::~Projectile()
{
}

Projectile::Projectile()
{
    destroy();
}
