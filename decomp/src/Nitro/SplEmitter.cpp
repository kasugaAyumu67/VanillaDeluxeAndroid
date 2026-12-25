#include "Nitro/SplInternal.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#ifdef NSMB_PC
#define TAG_PARTICLE(particle) PC_tag3D(PC_OWNER_PARTICLE | ((u32)particle & 0x0FFFFFFF), particle->age)
#else
#define TAG_PARTICLE(particle) (void)0
#endif

void SPLi_EmitFrom(SPLManager* manager, SPLEmitter* emitter, SPLParticleList* from)
{
    SPLi_EmitParticles(emitter, from, manager->viewMatrix);
}

void SPLi_DrawEmitter(SPLManager* manager)
{
    const SPLResourceHeader* header = manager->currentEmitter->resource->header;
    if (header->childrenBehind) {
        SPLi_DrawChildren(manager);
        if (!header->hideParent)
            SPLi_DrawParticles(manager);
    } else {
        if (!header->hideParent)
            SPLi_DrawParticles(manager);
        SPLi_DrawChildren(manager);
    }
}

void SPLi_DrawChildren(SPLManager* manager)
{
    SPLEmitter* emitter = manager->currentEmitter;
    const SPLResource* resource = emitter->resource;
    if (!resource->header->hasChild)
        return;
    SPLi_SetTexture(&manager->textures[resource->child->texture]);
    SPLDrawFunc draw = NULL;
    switch (resource->child->drawType) {
    case SPL_DRAW_BILLBOARD:
        draw = SPLi_DrawChildBillboard;
        break;
    case SPL_DRAW_DIRECTIONAL_BILLBOARD:
        draw = SPLi_DrawChildDirectionalBillboard;
        break;
    case SPL_DRAW_POLYGON:
        draw = SPLi_DrawChildPolygon;
        break;
    case SPL_DRAW_DIRECTIONAL_POLYGON:
        draw = SPLi_DrawChildDirectionalPolygon;
        break;
    }
    for (SPLParticle* child = emitter->childParticles.first; child != NULL; child = child->next) {
        TAG_PARTICLE(child);
        draw(manager, child);
    }
}

void SPLi_DrawParticles(SPLManager* manager)
{
    SPLEmitter* emitter = manager->currentEmitter;
    const SPLResourceHeader* header = emitter->resource->header;
    SPLi_SetTexture(&manager->textures[header->texture]);
    SPLDrawFunc draw = NULL;
    switch (header->drawType) {
    case SPL_DRAW_BILLBOARD:
        draw = SPLi_DrawBillboard;
        break;
    case SPL_DRAW_DIRECTIONAL_BILLBOARD:
        draw = SPLi_DrawDirectionalBillboard;
        break;
    case SPL_DRAW_POLYGON:
        draw = SPLi_DrawPolygon;
        break;
    case SPL_DRAW_DIRECTIONAL_POLYGON:
        draw = SPLi_DrawDirectionalPolygon;
        break;
    }
    void (*setTexture)(const SPLTexture* texture) = header->hasTexAnim ? SPLi_SetTexture : SPLi_KeepTexture;
    for (SPLParticle* particle = emitter->particles.first; particle != NULL; particle = particle->next) {
        TAG_PARTICLE(particle);
        setTexture(&manager->textures[particle->texture]);
        draw(manager, particle);
    }
}

typedef void (*SPLAnimateFunc)(SPLParticle* particle, const SPLResource* resource, s32 rate);

struct SPLAnimation {
    SPLAnimateFunc animate;
    s32 loop;                       // which of the two rates
};

struct SPLAnimationList {
    SPLAnimation animations[4];
    s32 count;

    void add(SPLAnimateFunc animate, s32 loop)
    {
        animations[count].animate = animate;
        animations[count++].loop = loop;
    }

    void run(SPLParticle* particle, const SPLResource* resource, const u8* rates) const
    {
        for (s32 i = 0; i < count; i++)
            animations[i].animate(particle, resource, rates[animations[i].loop]);
    }
};

static inline void givePolygonID(SPLManager* manager, SPLParticle* particle, bool fixed)
{
    if (fixed) {
        particle->polygonID = manager->fixedPolygonID;
    } else {
        particle->polygonID = manager->nextPolygonID;
        manager->nextPolygonID++;
        if (manager->nextPolygonID > manager->maxPolygonID)
            manager->nextPolygonID = manager->minPolygonID;
    }
}

// extraY is for children, which have gravity of their own.
static inline void moveParticle(SPLEmitter* emitter, SPLParticle* particle, const SPLResource* resource, s32 behaviorCount,
                                s32 airResistance, fx32 extraY)
{
    VecFx32 acceleration;
    acceleration.x = acceleration.y = acceleration.z = 0;
    for (s32 i = 0; i < behaviorCount; i++)
        resource->behaviors[i].func(resource->behaviors[i].data, particle, &acceleration, emitter);

    particle->rotation += particle->angularVelocity;
    particle->velocity.x = particle->velocity.x * airResistance >> 9;
    particle->velocity.y = particle->velocity.y * airResistance >> 9;
    particle->velocity.z = particle->velocity.z * airResistance >> 9;
    particle->velocity.x += acceleration.x;
    particle->velocity.y += acceleration.y + extraY;
    particle->velocity.z += acceleration.z;
    particle->position.x += particle->velocity.x + emitter->velocity.x;
    particle->position.y += particle->velocity.y + emitter->velocity.y;
    particle->position.z += particle->velocity.z + emitter->velocity.z;
}

void SPLi_CalcEmitter(SPLManager* manager, SPLEmitter* emitter)
{
    const SPLResource* resource = emitter->resource;
    const SPLResourceHeader* header = resource->header;
    const SPLChildResource* childResource = resource->child;
    s32 behaviorCount = resource->behaviorCount;
    s32 airResistance = header->airResistance + 0x180;
    if (emitter->callback != NULL)
        emitter->callback(emitter, SPL_BEFORE_FRAME);

    if ((header->emitterLifeTime == 0 || emitter->age < header->emitterLifeTime)
        && emitter->age % emitter->emissionInterval == 0 && !(emitter->state & SPL_EMITTER_TERMINATE)
        && !(emitter->state & SPL_EMITTER_STOP_EMISSION) && emitter->state & SPL_EMITTER_STARTED)
        SPLi_EmitParticles(emitter, &manager->inactiveParticles, manager->viewMatrix);

    SPLAnimationList animations;
    animations.count = 0;
    if (header->hasScaleAnim)
        animations.add(SPLi_AnimateScale, resource->scaleAnim->loop);
    if (header->hasColorAnim && !resource->colorAnim->random)
        animations.add(SPLi_AnimateColor, resource->colorAnim->loop);
    if (header->hasAlphaAnim)
        animations.add(SPLi_AnimateAlpha, resource->alphaAnim->loop);
    if (header->hasTexAnim && !resource->texAnim->random)
        animations.add(SPLi_AnimateTexture, resource->texAnim->loop);

    SPLParticle* next;
    for (SPLParticle* particle = emitter->particles.first; particle != NULL; particle = next) {
        next = particle->next;
        u8 rates[2];
        rates[false] = particle->lifeRateStep * particle->age >> 8;
        rates[true] = particle->loopRateOffset + (particle->loopRateStep * particle->age >> 8);
        animations.run(particle, resource, rates);
        if (header->followEmitter)
            particle->emitterPosition = emitter->position;
        moveParticle(emitter, particle, resource, behaviorCount, airResistance, 0);

        if (header->hasChild) {
            fx32 delay = FX_Mul(particle->lifeTime << 12, childResource->emissionDelay << 12) >> 8;
            fx32 sinceDelay = (particle->age << 12) - delay;
            if (sinceDelay >= 0 && (sinceDelay >> 12) % childResource->emissionInterval == 0)
                SPLi_EmitChildren(particle, emitter, &manager->inactiveParticles);
        }
        givePolygonID(manager, particle, emitter->resource->header->fixedPolygonID);
        particle->age++;
        if (particle->age > particle->lifeTime)
            SPLi_PushFront(&manager->inactiveParticles, SPLi_Remove(&emitter->particles, particle));
    }

    if (header->hasChild) {
        SPLAnimationList childAnimations;
        childAnimations.count = 0;
        if (childResource->hasScaleAnim)
            childAnimations.add(SPLi_AnimateChildScale, false);
        if (childResource->fadesOut)
            childAnimations.add(SPLi_AnimateChildAlpha, false);
        if (!childResource->usesBehaviors)
            behaviorCount = 0;
        for (SPLParticle* child = emitter->childParticles.first; child != NULL; child = next) {
            next = child->next;
            u8 rate = (child->age << 8) / child->lifeTime;
            childAnimations.run(child, resource, &rate);
            if (childResource->followEmitter)
                child->emitterPosition = emitter->position;
            moveParticle(emitter, child, resource, behaviorCount, airResistance, childResource->gravity);
            givePolygonID(manager, child, emitter->resource->header->childFixedPolygonID);
            child->age++;
            if (child->age > child->lifeTime)
                SPLi_PushFront(&manager->inactiveParticles, SPLi_Remove(&emitter->childParticles, child));
        }
    }

    emitter->age++;
    if (emitter->callback != NULL)
        emitter->callback(emitter, SPL_AFTER_FRAME);
}

void SPLi_InitEmitter(SPLEmitter* emitter, SPLResource* resource, const VecFx32* position)
{
    const SPLResourceHeader* header = resource->header;
    emitter->resource = resource;
    emitter->state = 0;
    emitter->position.x = position->x + header->emitterBasePosition.x;
    emitter->position.y = position->y + header->emitterBasePosition.y;
    emitter->position.z = position->z + header->emitterBasePosition.z;
    emitter->particleInitVelocity.x = 0;
    emitter->particleInitVelocity.y = 0;
    emitter->particleInitVelocity.z = 0;
    emitter->velocity.x = emitter->velocity.y = emitter->velocity.z = 0;
    emitter->age = 0;
    emitter->emissionFraction = 0;
    emitter->axis = header->axis;
    emitter->angle = header->initAngle;
    emitter->emissionCount = header->emissionCount;
    emitter->radius = header->radius;
    emitter->length = header->length;
    emitter->depth = header->depth;
    emitter->initVelocityPosition = header->initVelocityPosition;
    emitter->initVelocityAxis = header->initVelocityAxis;
    emitter->baseScale = header->baseScale;
    emitter->particleLifeTime = header->particleLifeTime;
    emitter->color = 0x7FFF;
    emitter->emissionInterval = header->emissionInterval;
    emitter->baseAlpha = header->baseAlpha;
    emitter->updateCycle = 0;
    emitter->unk84 = 0;
    emitter->collisionPlaneHeight = SPL_NO_COLLISION_PLANE;

    emitter->texS = FX32(1) << header->texRepeatS;
    emitter->texT = FX32(1) << header->texRepeatT;
    if (header->flipS)
        emitter->texS *= -1;
    if (header->flipT)
        emitter->texT *= -1;
    if (header->hasChild) {
        const SPLChildResource* child = resource->child;
        emitter->childTexS = FX32(1) << child->texRepeatS;
        emitter->childTexT = FX32(1) << child->texRepeatT;
        if (child->flipS)
            emitter->childTexS *= -1;
        if (child->flipT)
            emitter->childTexT *= -1;
    }

    emitter->next = emitter->prev = NULL;
    emitter->particles.first = emitter->childParticles.first = NULL;
    emitter->particles.count = emitter->childParticles.count = 0;
    emitter->callback = NULL;
    emitter->unk98 = 0;
    emitter->unk9C = 0;
    emitter->boxAngle = header->boxAngle;
    emitter->unkA2 = 0;
}
