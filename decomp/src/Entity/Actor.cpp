// ov000
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"

const Vec3* Actor::spawnPosition;
const Vec3s* Actor::spawnRotation;
const s8* Actor::spawnPlayerLink;
const fx32* Actor::spawnScale;

Vec3 Actor::getCenteredPosition() const
{
    return Vec3(position.x + centerOffset.x, position.y + centerOffset.y, position.z + centerOffset.z);
}

void Actor::attenuateAcceleration()
{
    Math::lerpFx32(accel.x, 0, FX32(0.125), FX32(4), FX32(0.0625));
    Math::lerpFx32(accel.y, 0, FX32(0.125), FX32(4), FX32(0.0625));
    Math::lerpFx32(accel.z, 0, FX32(0.125), FX32(4), FX32(0.0625));
}

void Actor::applyDirectionalVelocity3D()
{
    setDirectionalVelocity3D();
    applyVelocity();
}

void Actor::updateVelocityClamped()
{
    updateHorizontalVelocityClamped();
    velocity.x = velH;
    updateVerticalVelocityClamped();
}

void Actor::updateHorizontalVelocityClamped()
{
    if (velH < targetVelH) {
        fx32 next = velH + accelH;
        velH = next > targetVelH ? targetVelH : next;
    } else if (velH > targetVelH) {
        fx32 next = velH - accelH;
        velH = next < targetVelH ? targetVelH : next;
    }
}

void Actor::updateVerticalVelocityClamped()
{
    if (velocity.y < targetVelV) {
        fx32 next = velocity.y - accelV;
        velocity.y = next > targetVelV ? targetVelV : next;
    } else if (velocity.y > targetVelV) {
        fx32 next = velocity.y + accelV;
        velocity.y = next < targetVelV ? targetVelV : next;
    }
}

void Actor::updateVerticalVelocity()
{
    fx32 next = velocity.y + accelV;
    if (next < targetVelocity.y)
        next = targetVelocity.y;
    velocity.y = next;
}

void Actor::updateHorizontalVelocity()
{
    fx32 next = velocity.x;
    if (next < targetVelocity.x) {
        next += accelH;
        if (next > targetVelocity.x)
            next = targetVelocity.x;
    } else if (next > targetVelocity.x) {
        next -= accelH;
        if (next < targetVelocity.x)
            next = targetVelocity.x;
    }
    velocity.x = next;
}

void Actor::setDirectionalVelocity3D()
{
    fx32 fall = velocity.y + accelV;
    if (fall < targetVelV)
        fall = targetVelV;
    velocity.x = FX_Mul(velH, FX_Sin(lastRotation.y));
    velocity.y = fall;
    velocity.z = FX_Mul(velH, FX_Cos(lastRotation.y));
}

void Actor::applyDirectionalVelocity(s16 rotation)
{
    fx32 speed = MATH_ABS(velocity.x);
    Vec3 step(FX_Mul(speed, FX_Cos(rotation)), velocity.y + FX_Mul(speed, FX_Sin(rotation)), velocity.z);
    applyVelocityToPosition(applyAcceleration(step));
}

void Actor::applyVelocity()
{
    applyVelocityToPosition(applyAcceleration(velocity));
}

void Actor::applyVelocityToPosition(const Vec3& step)
{
    VEC_Add(&position, &step, &position);
}

Vec3 Actor::applyAcceleration(const Vec3& speed) const
{
    Vec3 result;
    result.x = speed.x + accel.x;
    if (result.x < 0) {
        if (result.x < -velocityLimit.x)
            result.x = -velocityLimit.x;
    } else if (result.x > velocityLimit.x) {
        result.x = velocityLimit.x;
    }
    result.y = speed.y + accel.y;
    if (result.y < 0) {
        if (result.y < -velocityLimit.y)
            result.y = -velocityLimit.y;
    } else if (result.y > velocityLimit.y) {
        result.y = velocityLimit.y;
    }
    result.z = speed.z;
    return result;
}

void Actor::linkPlayer(s8 playerID)
{
    linkedPlayerID = playerID;
}

Actor* Actor::spawnActor(u16 objectID, u32 settings, const Vec3* position, const Vec3s* rotation, const fx32* scale, const s8* playerID)
{
    setSpawnParams(position, rotation, scale, playerID);
    Base* scene = ProcessManager::getNextObjectByObjectID(Scene::currentSceneID, NULL);
    return (Actor*)Object::spawnObject(objectID, scene, settings, OBJECT_ACTOR);
}

void Actor::setSpawnParams(const Vec3* position, const Vec3s* rotation, const fx32* scale, const s8* playerID)
{
    spawnPosition = position;
    spawnRotation = rotation;
    spawnScale = scale;
    spawnPlayerLink = playerID;
}

u32 Actor::getActorCount(u16 objectID)
{
    u32 count = 0;
    for (Base* object = ProcessManager::getNextObjectByObjectID(objectID, NULL); object != NULL;
         object = ProcessManager::getNextObjectByObjectID(objectID, object))
        count++;
    return count;
}

void Actor::postRender(BaseReturnState state)
{
    Base::postRender(state);
}

bool Actor::preRender()
{
    if (!Base::preRender())
        return false;
    if (Stage::actorHideFlag & (u8)ACTOR_CATEGORY(actorType))
        return false;
    return visible;
}

void Actor::postUpdate(BaseReturnState state)
{
    Base::postUpdate(state);
}

bool Actor::preUpdate()
{
    if (!Base::preUpdate())
        return false;
    if (Stage::actorFreezeFlag & actorCategory)
        return false;
    lastStep = Vec3::sub(position, lastPosition);
    lastPosition = position;
    return true;
}

void Actor::postDestroy(BaseReturnState state)
{
    Base::postDestroy(state);
}

bool Actor::preDestroy()
{
    if (!Base::preDestroy())
        return false;
    return true;
}

void Actor::postCreate(BaseReturnState state)
{
    Object::postCreate(state);
}

bool Actor::preCreate()
{
    if (!Base::preCreate())
        return false;
    return true;
}

Actor::~Actor()
{
}

Actor::Actor()
{
    if (spawnPosition != NULL) {
        position = *spawnPosition;
        lastPosition = *spawnPosition;
        lastStep.x = 0;
        lastStep.y = 0;
        lastStep.z = 0;
    }
    if (spawnRotation != NULL) {
        rotation = *spawnRotation;
        lastRotation = *spawnRotation;
    }
    if (spawnScale != NULL)
        scale.x = scale.y = scale.z = *spawnScale;
    else
        scale.x = scale.y = scale.z = FX32(1);
    if (spawnPlayerLink != NULL)
        linkPlayer(*spawnPlayerLink);
    else
        linkPlayer(-1);
    lastPosition = position;
    visible = true;
    actorType = ACTOR_NORMAL;
    actorCategory = ACTOR_CATEGORY(actorType);
    accel.x = accel.y = accel.z = 0;
    velocityLimit.x = velocityLimit.y = velocityLimit.z = FX32(8);
    actorCategory = ACTOR_CATEGORY_ANY;
}
