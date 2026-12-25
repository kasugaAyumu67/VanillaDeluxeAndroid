#include "Nitro/SplInternal.hpp"

void SPLi_Converge(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLConvergence* convergence = (const SPLConvergence*)data;
    particle->position.x += FX_Mul(convergence->force, convergence->target.x - particle->position.x);
    particle->position.y += FX_Mul(convergence->force, convergence->target.y - particle->position.y);
    particle->position.z += FX_Mul(convergence->force, convergence->target.z - particle->position.z);
}

// Whether a particle is on the other side of the plane than its emitter.
static inline bool hasPassed(const SPLParticle* particle, fx32 y)
{
    fx32 start = particle->emitterPosition.y;
    if (start < y)
        return start + particle->position.y > y;
    return start + particle->position.y < y;
}

void SPLi_Collide(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLCollisionPlane* plane = (const SPLCollisionPlane*)data;
    fx32 y = plane->y;
    if (emitter->collisionPlaneHeight != SPL_NO_COLLISION_PLANE)
        y = emitter->collisionPlaneHeight;
    switch (plane->type) {
    case SPL_COLLISION_KILL:
        if (hasPassed(particle, y)) {
            particle->position.y = y - particle->emitterPosition.y;
            particle->age = particle->lifeTime;
        }
        break;
    case SPL_COLLISION_BOUNCE:
        if (hasPassed(particle, y)) {
            particle->position.y = y - particle->emitterPosition.y;
            particle->velocity.y = -FX_Mul(particle->velocity.y, plane->elasticity);
        }
        break;
    }
}

void SPLi_Spin(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLSpin* spin = (const SPLSpin*)data;
    MtxFx33 rotation;
    switch (spin->axis) {
    case 0:
        MTX_RotX33_(&rotation, FX_Sin(spin->angle), FX_Cos(spin->angle));
        break;
    case 1:
        MTX_RotY33_(&rotation, FX_Sin(spin->angle), FX_Cos(spin->angle));
        break;
    case 2:
        MTX_RotZ33_(&rotation, FX_Sin(spin->angle), FX_Cos(spin->angle));
        break;
    }
    MTX_MultVec33(&particle->position, &rotation, &particle->position);
}

void SPLi_Attract(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLMagnet* magnet = (const SPLMagnet*)data;
    acceleration->x += magnet->force * (magnet->target.x - particle->position.x - particle->velocity.x) >> 12;
    acceleration->y += magnet->force * (magnet->target.y - particle->position.y - particle->velocity.y) >> 12;
    acceleration->z += magnet->force * (magnet->target.z - particle->position.z - particle->velocity.z) >> 12;
}

void SPLi_ApplyRandomForce(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLRandomForce* random = (const SPLRandomForce*)data;
    if (particle->age % random->interval == 0) {
        acceleration->x += SPLi_RandomAround(random->force.x);
        acceleration->y += SPLi_RandomAround(random->force.y);
        acceleration->z += SPLi_RandomAround(random->force.z);
    }
}

void SPLi_ApplyGravity(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter)
{
    const SPLGravity* gravity = (const SPLGravity*)data;
    acceleration->x += gravity->force.x;
    acceleration->y += gravity->force.y;
    acceleration->z += gravity->force.z;
}
