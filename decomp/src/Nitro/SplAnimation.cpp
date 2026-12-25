#include "Nitro/SplInternal.hpp"

void SPLi_AnimateChildAlpha(SPLParticle* child, const SPLResource* resource, s32 rate)
{
    child->animAlpha = (255 - rate) * 31 / 255;
}

void SPLi_AnimateChildScale(SPLParticle* child, const SPLResource* resource, s32 rate)
{
    fx32 end = resource->child->endScale;
    child->animScale = end + (end - FX32(1)) * (rate - 255) / 255;
}

void SPLi_AnimateTexture(SPLParticle* particle, const SPLResource* resource, s32 rate)
{
    const SPLTexAnim* anim = resource->texAnim;
    for (s32 i = 0; i < anim->count; i++) {
        if (rate < (i + 1) * anim->step) {
            particle->texture = anim->textures[i];
            return;
        }
    }
}

void SPLi_AnimateAlpha(SPLParticle* particle, const SPLResource* resource, s32 rate)
{
    const SPLAlphaAnim* anim = resource->alphaAnim;
    s32 alpha;
    if (rate < anim->inEnd)
        alpha = anim->start + rate * (anim->middle - anim->start) / anim->inEnd;
    else if (rate < anim->outStart)
        alpha = anim->middle;
    else
        alpha = anim->end + (rate - 255) * (anim->end - anim->middle) / (255 - anim->outStart);
    particle->animAlpha = SPLi_VaryDown(alpha, anim->variance);
}

static inline s32 mixPart(u16 from, u16 to, s32 shift, s32 time, s32 duration)
{
    s32 start = from >> shift & 31;
    s32 end = to >> shift & 31;
    return start + time * (end - start) / duration;
}

static inline u16 mixColors(u16 from, u16 to, s32 time, s32 duration)
{
    return mixPart(from, to, 0, time, duration) | mixPart(from, to, 5, time, duration) << 5
        | mixPart(from, to, 10, time, duration) << 10;
}

void SPLi_AnimateColor(SPLParticle* particle, const SPLResource* resource, s32 rate)
{
    const SPLColorAnim* anim = resource->colorAnim;
    const SPLResourceHeader* header = resource->header;
    if (rate < anim->inStart) {
        particle->color = anim->start;
    } else if (rate < anim->middle) {
        if (anim->interpolate)
            particle->color = mixColors(anim->start, header->color, rate - anim->inStart, anim->middle - anim->inStart);
        else
            particle->color = header->color & 0x7FFF;
    } else if (rate < anim->outEnd) {
        if (anim->interpolate)
            particle->color = mixColors(header->color, anim->end, rate - anim->middle, anim->outEnd - anim->middle);
        else
            particle->color = anim->end & 0x7FFF;
    } else {
        particle->color = anim->end;
    }
}

void SPLi_AnimateScale(SPLParticle* particle, const SPLResource* resource, s32 rate)
{
    const SPLScaleAnim* anim = resource->scaleAnim;
    if (rate < anim->inEnd)
        particle->animScale = anim->start + rate * (anim->middle - anim->start) / anim->inEnd;
    else if (rate < anim->outStart)
        particle->animScale = anim->middle;
    else
        particle->animScale = anim->end + (rate - 255) * (anim->end - anim->middle) / (255 - anim->outStart);
}
