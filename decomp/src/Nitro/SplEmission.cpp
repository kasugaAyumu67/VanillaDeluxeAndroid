#include "Nitro/SplInternal.hpp"

void SPLi_EmitChildren(SPLParticle* parent, SPLEmitter* emitter, SPLParticleList* from)
{
    const SPLChildResource* resource = emitter->resource->child;
    fx32 velocityRatio = resource->velocityRatio * FX32(1.0 / 256);
    for (s32 i = 0; i < resource->emissionCount; i++) {
        SPLParticle* child = SPLi_PopFront(from);
        if (child == NULL)
            break;
        SPLi_PushFront(&emitter->childParticles, child);
        child->position = parent->position;
        child->velocity.x = FX_Mul(parent->velocity.x, velocityRatio) + SPLi_RandomAround(resource->initVelocityRandom);
        child->velocity.y = FX_Mul(parent->velocity.y, velocityRatio) + SPLi_RandomAround(resource->initVelocityRandom);
        child->velocity.z = FX_Mul(parent->velocity.z, velocityRatio) + SPLi_RandomAround(resource->initVelocityRandom);
        child->emitterPosition = parent->emitterPosition;
        child->baseScale = (parent->baseScale * parent->animScale >> 12) * (resource->scaleRatio + 1) >> 6;
        child->animScale = FX32(1);
        child->color = resource->useChildColor ? resource->color : parent->color;
        child->alpha = parent->alpha * (parent->animAlpha + 1) >> 5;
        child->animAlpha = 31;
        switch (resource->rotationType) {
        case SPL_CHILD_ROTATION_NONE:
            child->rotation = 0;
            child->angularVelocity = 0;
            break;
        case SPL_CHILD_ROTATION_ANGLE:
            child->rotation = parent->rotation;
            child->angularVelocity = 0;
            break;
        case SPL_CHILD_ROTATION_VELOCITY:
            child->rotation = parent->rotation;
            child->angularVelocity = parent->angularVelocity;
            break;
        }
        child->lifeTime = resource->lifeTime;
        child->age = 0;
        child->texture = resource->texture;
        child->loopRateStep = 0xFFFF / (parent->lifeTime >> 1);
        child->lifeRateStep = 0xFFFF / parent->lifeTime;
        child->loopRateOffset = 0;
    }
}

// Whether the shape is flat or has a height, and so stands across the emitter's axis.
static inline bool hasAxis(u32 shape)
{
    switch (shape) {
    case SPL_SHAPE_CIRCLE:
    case SPL_SHAPE_CIRCLE_EVEN:
    case SPL_SHAPE_DISC:
    case SPL_SHAPE_CYLINDER_SURFACE:
    case SPL_SHAPE_CYLINDER:
    case SPL_SHAPE_HEMISPHERE_SURFACE:
    case SPL_SHAPE_HEMISPHERE:
        return true;
    default:
        return false;
    }
}

static inline void scale(VecFx32* v, fx32 factor)
{
    v->x = FX_Mul(v->x, factor);
    v->y = FX_Mul(v->y, factor);
    v->z = FX_Mul(v->z, factor);
}

// Turns a direction to the side of the emitter's axis. withPlane: also one that lies in the plane.
static inline void turnToAxisSide(VecFx32* direction, const SPLEmitter* emitter, bool withPlane)
{
    VecFx16 up;
    VEC_Fx16CrossProduct(&emitter->crossAxis1, &emitter->crossAxis2, &up);
    VecFx32 axis = { up.x, up.y, up.z };
    fx32 side = VEC_DotProduct(&axis, direction);
    if (withPlane ? side <= 0 : side < 0) {
        direction->x = -direction->x;
        direction->y = -direction->y;
        direction->z = -direction->z;
    }
}

static inline void placeOnBox(SPLEmitter* emitter, SPLParticle* particle)
{
    VecFx32 place;
    switch ((SPLi_Random() >> 20) * 6 >> 12) {
    case 0:
        place.x = emitter->radius;
        place.y = SPLi_RandomAround(emitter->length);
        place.z = SPLi_RandomAround(emitter->depth);
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    case 1:
        place.x = -emitter->radius;
        place.y = SPLi_RandomAround(emitter->length);
        place.z = SPLi_RandomAround(emitter->depth);
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    case 2:
        place.x = SPLi_RandomAround(emitter->radius);
        place.y = SPLi_RandomAround(emitter->length);
        place.z = emitter->depth;
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    case 3:
        place.x = SPLi_RandomAround(emitter->radius);
        place.y = SPLi_RandomAround(emitter->length);
        place.z = -emitter->depth;
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    case 4:
        place.x = SPLi_RandomAround(emitter->radius);
        place.y = emitter->length;
        place.z = SPLi_RandomAround(emitter->depth);
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    case 5:
        place.x = SPLi_RandomAround(emitter->radius);
        place.y = -emitter->length;
        place.z = SPLi_RandomAround(emitter->depth);
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    }
}

// Where particle number index of count comes out.
static inline void placeParticle(SPLEmitter* emitter, SPLParticle* particle, u32 shape, s32 index, s32 count)
{
    VecFx32 place;
    switch (shape) {
    case SPL_SHAPE_POINT:
        particle->position.x = particle->position.y = particle->position.z = 0;
        break;
    case SPL_SHAPE_SPHERE_SURFACE:
        SPLi_RandomDirection(&particle->position);
        scale(&particle->position, emitter->radius);
        break;
    case SPL_SHAPE_CIRCLE:
        SPLi_RandomDirectionXY(&place);
        place.x = FX_Mul(place.x, emitter->radius);
        place.y = FX_Mul(place.y, emitter->radius);
        place.z = 0;
        SPLi_ToEmitterAxes(&particle->position, &place, emitter);
        break;
    case SPL_SHAPE_CIRCLE_EVEN: {
        s32 angle = (index << 16) / count;
        place.x = FX_Mul(FX_Sin(angle), emitter->radius);
        place.y = FX_Mul(FX_Cos(angle), emitter->radius);
        place.z = 0;
        SPLi_ToEmitterAxes(&particle->position, &place, emitter);
        break;
    }
    case SPL_SHAPE_SPHERE:
        SPLi_RandomDirection(&particle->position);
        particle->position.x = FX_Mul(FX_Mul(particle->position.x, emitter->radius), SPLi_RandomAround(FX32(1)));
        particle->position.y = FX_Mul(FX_Mul(particle->position.y, emitter->radius), SPLi_RandomAround(FX32(1)));
        particle->position.z = FX_Mul(FX_Mul(particle->position.z, emitter->radius), SPLi_RandomAround(FX32(1)));
        break;
    case SPL_SHAPE_DISC:
        SPLi_RandomDirectionXY(&place);
        place.x = FX_Mul(FX_Mul(place.x, emitter->radius), SPLi_RandomAround(FX32(1)));
        place.y = FX_Mul(FX_Mul(place.y, emitter->radius), SPLi_RandomAround(FX32(1)));
        SPLi_ToEmitterAxes(&particle->position, &place, emitter);
        break;
    case SPL_SHAPE_CYLINDER_SURFACE:
        // The way it goes takes the direction from velocity.
        SPLi_RandomDirectionXY(&particle->velocity);
        place.x = FX_Mul(particle->velocity.x, emitter->radius);
        place.y = FX_Mul(particle->velocity.y, emitter->radius);
        place.z = SPLi_RandomAround(emitter->length);
        SPLi_ToEmitterAxes(&particle->position, &place, emitter);
        break;
    case SPL_SHAPE_CYLINDER:
        SPLi_RandomDirectionXY(&particle->velocity);
        place.x = FX_Mul(FX_Mul(particle->velocity.x, emitter->radius), SPLi_RandomAround(FX32(1)));
        place.y = FX_Mul(FX_Mul(particle->velocity.y, emitter->radius), SPLi_RandomAround(FX32(1)));
        place.z = SPLi_RandomAround(emitter->length);
        SPLi_ToEmitterAxes(&particle->position, &place, emitter);
        break;
    case SPL_SHAPE_HEMISPHERE_SURFACE:
        SPLi_RandomDirection(&particle->position);
        turnToAxisSide(&particle->position, emitter, true);
        scale(&particle->position, emitter->radius);
        break;
    case SPL_SHAPE_HEMISPHERE:
        SPLi_RandomDirection(&particle->position);
        turnToAxisSide(&particle->position, emitter, false);
        particle->position.x = FX_Mul(FX_Mul(particle->position.x, emitter->radius), SPLi_RandomFx());
        particle->position.y = FX_Mul(FX_Mul(particle->position.y, emitter->radius), SPLi_RandomFx());
        particle->position.z = FX_Mul(FX_Mul(particle->position.z, emitter->radius), SPLi_RandomFx());
        break;
    case SPL_SHAPE_BOX_SURFACE:
        placeOnBox(emitter, particle);
        break;
    case SPL_SHAPE_BOX:
        place.x = SPLi_RandomAround(emitter->radius);
        place.y = SPLi_RandomAround(emitter->length);
        place.z = SPLi_RandomAround(emitter->depth);
        SPLi_RotateAroundY(emitter->boxAngle, &particle->position, &place);
        break;
    }
}

// Away from the emitter's middle, or from a cylinder's middle line.
static inline void outwardDirection(const SPLEmitter* emitter, const SPLParticle* particle, u32 shape, VecFx32* out)
{
    if (shape == SPL_SHAPE_CYLINDER_SURFACE) {
        const VecFx32& around = particle->velocity;
        VecFx32 direction;
        direction.x = FX_Mul(around.x, emitter->crossAxis1.x) + FX_Mul(around.y, emitter->crossAxis2.x);
        direction.y = FX_Mul(around.x, emitter->crossAxis1.y) + FX_Mul(around.y, emitter->crossAxis2.y);
        direction.z = FX_Mul(around.x, emitter->crossAxis1.z) + FX_Mul(around.y, emitter->crossAxis2.z);
        VEC_Normalize(&direction, out);
    } else if (particle->position.x == 0 && particle->position.y == 0 && particle->position.z == 0) {
        SPLi_RandomDirection(out);
    } else {
        VEC_Normalize(&particle->position, out);
    }
}

void SPLi_EmitParticles(SPLEmitter* emitter, SPLParticleList* from, const MtxFx43* viewMatrix)
{
    const SPLResource* resource = emitter->resource;
    const SPLResourceHeader* header = resource->header;
    fx32 amount = emitter->emissionCount + emitter->emissionFraction;
    if (header->emissionCountVariance != 0)
        amount = SPLi_Vary(amount, header->emissionCountVariance);
    emitter->emissionFraction = amount & 0xFFF;
    s32 count = amount >> 12;

    if (hasAxis(header->shape)) {
        if (header->axisFromCamera) {
            emitter->axis.x = -FX_Div(viewMatrix->m[0][2], viewMatrix->m[3][2]);
            emitter->axis.y = -FX_Div(viewMatrix->m[1][2], viewMatrix->m[3][2]);
            emitter->axis.z = -FX_Div(viewMatrix->m[2][2], viewMatrix->m[3][2]);
        }
        SPLi_SetEmitterAxes(emitter);
    }

    for (s32 i = 0; i < count; i++) {
        SPLParticle* particle = SPLi_PopFront(from);
        if (particle == NULL)
            break;
        SPLi_PushFront(&emitter->particles, particle);
        placeParticle(emitter, particle, header->shape, i, count);

        fx32 outward = SPLi_Vary(emitter->initVelocityPosition, header->initVelocityVariance);
        fx32 alongAxis = SPLi_Vary(emitter->initVelocityAxis, header->initVelocityVariance);
        VecFx32 direction;
        outwardDirection(emitter, particle, header->shape, &direction);
        particle->velocity.x = emitter->particleInitVelocity.x + FX_Mul(direction.x, outward)
            + FX_Mul(emitter->axis.x, alongAxis);
        particle->velocity.y = emitter->particleInitVelocity.y + FX_Mul(direction.y, outward)
            + FX_Mul(emitter->axis.y, alongAxis);
        particle->velocity.z = emitter->particleInitVelocity.z + FX_Mul(direction.z, outward)
            + FX_Mul(emitter->axis.z, alongAxis);
        particle->emitterPosition = emitter->position;

        particle->baseScale = SPLi_Vary(emitter->baseScale, header->scaleVariance);
        particle->animScale = FX32(1);
        if (header->hasColorAnim && resource->colorAnim->random) {
            const u16 colors[3] = { resource->colorAnim->start, header->color, resource->colorAnim->end };
            particle->color = colors[(SPLi_Random() >> 20) % 3];
        } else {
            particle->color = header->color;
        }
        particle->alpha = emitter->baseAlpha;
        particle->animAlpha = 31;
        particle->rotation = header->randomAngle ? SPLi_Random() : emitter->angle;
        if (header->hasRotation) {
            s32 range = header->maxAngularVelocity - header->minAngularVelocity;
            particle->angularVelocity = (range * (SPLi_Random() >> 20) + (header->minAngularVelocity << 12)) >> 12;
        } else {
            particle->angularVelocity = 0;
        }
        particle->lifeTime = SPLi_VaryDown(emitter->particleLifeTime, header->lifeTimeVariance) + 1;
        particle->age = 0;

        if (header->hasTexAnim && resource->texAnim->random)
            particle->texture = resource->texAnim->textures[(SPLi_Random() >> 20) % resource->texAnim->count];
        else if (header->hasTexAnim)
            particle->texture = resource->texAnim->textures[0];
        else
            particle->texture = header->texture;
        particle->loopRateStep = 0xFFFF / resource->header->loopFrames;
        particle->lifeRateStep = 0xFFFF / particle->lifeTime;
        particle->loopRateOffset = 0;
        if (header->randomLoopStart)
            particle->loopRateOffset = SPLi_Random() >> 24;
    }
}

void SPLi_RotateAroundY(u16 angle, VecFx32* out, const VecFx32* v)
{
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    out->x = FX_Mul(v->x, cos) + FX_Mul(v->z, -sin);
    out->y = v->y;
    out->z = FX_Mul(v->x, sin) + FX_Mul(v->z, cos);
}

void SPLi_ToEmitterAxes(VecFx32* out, const VecFx32* v, const SPLEmitter* emitter)
{
    VecFx16 up;
    VEC_Fx16CrossProduct(&emitter->crossAxis1, &emitter->crossAxis2, &up);
    VEC_Fx16Normalize(&up, &up);
    out->x = FX_Mul(v->x, emitter->crossAxis1.x) + FX_Mul(v->y, emitter->crossAxis2.x) + FX_Mul(v->z, up.x);
    out->y = FX_Mul(v->x, emitter->crossAxis1.y) + FX_Mul(v->y, emitter->crossAxis2.y) + FX_Mul(v->z, up.y);
    out->z = FX_Mul(v->x, emitter->crossAxis1.z) + FX_Mul(v->y, emitter->crossAxis2.z) + FX_Mul(v->z, up.z);
}

static inline void setAxis(VecFx16* axis, fx16 x, fx16 y, fx16 z)
{
    axis->x = x;
    axis->y = y;
    axis->z = z;
}

static inline void crossProduct(const VecFx16* a, const VecFx16* b, VecFx16* out)
{
    out->x = FX_Mul(a->y, b->z) - FX_Mul(a->z, b->y);
    out->y = FX_Mul(a->z, b->x) - FX_Mul(a->x, b->z);
    out->z = FX_Mul(a->x, b->y) - FX_Mul(a->y, b->x);
}

void SPLi_SetEmitterAxes(SPLEmitter* emitter)
{
    VecFx16 up = { 0, FX32(1), 0 };
    VecFx16 axis;
    switch (emitter->resource->header->axisType) {
    case SPL_AXIS_Z:
        setAxis(&axis, 0, 0, FX32(1));
        break;
    case SPL_AXIS_Y:
        setAxis(&axis, 0, FX32(1), 0);
        break;
    case SPL_AXIS_X:
        setAxis(&axis, FX32(1), 0, 0);
        break;
    default:
        VEC_Fx16Normalize(&emitter->axis, &axis);
        break;
    }
    fx32 cos = VEC_Fx16DotProduct(&up, &axis);
    if (cos == FX32(1) || cos == -FX32(1))
        setAxis(&up, FX32(1), 0, 0);        // any other one will do
    crossProduct(&axis, &up, &emitter->crossAxis1);
    crossProduct(&axis, &emitter->crossAxis1, &emitter->crossAxis2);
    VEC_Fx16Normalize(&emitter->crossAxis1, &emitter->crossAxis1);
    VEC_Fx16Normalize(&emitter->crossAxis2, &emitter->crossAxis2);
}
