#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/SplInternal.hpp"

bool SPL_LoadTexPlttByCallbackFunction(SPLManager* manager, SPLLoadTexPlttFunc callback)
{
    GX_BeginLoadTexPltt();
    for (s32 i = 0; i < manager->textureCount; i++) {
        SPLTexture* texture = &manager->textures[i];
        const SPLTextureResource* resource = texture->resource;
        u32 address = 0;
        if (resource->paletteSize != 0) {
            address = callback(resource->paletteSize, resource->param.format == GX_TEXFMT_PLTT4);
            GX_LoadTexPltt((const u8*)texture->resource + resource->paletteOffset, address, resource->paletteSize);
        }
        texture->paletteAddress = address;
    }
    GX_EndLoadTexPltt();
    return true;
}

bool SPL_LoadTexByCallbackFunction(SPLManager* manager, SPLLoadTexFunc callback)
{
    GX_BeginLoadTex();
    for (s32 i = 0; i < manager->textureCount; i++) {
        SPLTexture* texture = &manager->textures[i];
        const SPLTextureResource* resource = texture->resource;
        if (resource->param.usesOther) {
            texture->texelsAddress = manager->textures[resource->param.otherTexture].texelsAddress;
        } else {
            u32 address = callback(resource->texelsSize, resource->param.format == GX_TEXFMT_COMP4x4);
            GX_LoadTex(texture->resource + 1, address, resource->texelsSize);
            texture->texelsAddress = address;
        }
    }
    GX_EndLoadTex();
    return true;
}

// What comes next in a file, if the resource has it.
template <class T>
static inline const T* takePart(const u8* file, u32& offset, bool there)
{
    if (!there)
        return NULL;
    const T* part = (const T*)(file + offset);
    offset += sizeof(T);
    return part;
}

template <class T>
static inline void takeBehavior(SPLBehavior*& behavior, const u8* file, u32& offset, SPLBehaviorFunc func)
{
    behavior->data = file + offset;
    offset += sizeof(T);
    behavior->func = func;
    behavior++;
}

void SPL_Load(SPLManager* manager, const SPLArcHdr* file)
{
    const u8* start = (const u8*)file;
    u32 offset = sizeof(SPLArcHdr);
    manager->resourceCount = file->resourceCount;
    manager->textureCount = file->textureCount;
    manager->resources = (SPLResource*)manager->alloc(manager->resourceCount * sizeof(SPLResource));
    MI_CpuFill8(manager->resources, 0, manager->resourceCount * sizeof(SPLResource));
    for (s32 i = 0; i < manager->resourceCount; i++) {
        SPLResource* resource = &manager->resources[i];
        resource->header = (SPLResourceHeader*)(start + offset);
        offset += sizeof(SPLResourceHeader);
        const SPLResourceHeader& header = *resource->header;
        resource->scaleAnim = takePart<SPLScaleAnim>(start, offset, header.hasScaleAnim);
        resource->colorAnim = takePart<SPLColorAnim>(start, offset, header.hasColorAnim);
        resource->alphaAnim = takePart<SPLAlphaAnim>(start, offset, header.hasAlphaAnim);
        resource->texAnim = takePart<SPLTexAnim>(start, offset, header.hasTexAnim);
        resource->child = takePart<SPLChildResource>(start, offset, header.hasChild);
        resource->behaviorCount = header.hasGravity + header.hasRandomForce + header.hasMagnet + header.hasSpin
            + header.hasCollisionPlane + header.hasConvergence;
        if (resource->behaviorCount != 0) {
            resource->behaviors = (SPLBehavior*)manager->alloc(resource->behaviorCount * sizeof(SPLBehavior));
            SPLBehavior* behavior = resource->behaviors;
            if (header.hasGravity)
                takeBehavior<SPLGravity>(behavior, start, offset, SPLi_ApplyGravity);
            if (header.hasRandomForce)
                takeBehavior<SPLRandomForce>(behavior, start, offset, SPLi_ApplyRandomForce);
            if (header.hasMagnet)
                takeBehavior<SPLMagnet>(behavior, start, offset, SPLi_Attract);
            if (header.hasSpin)
                takeBehavior<SPLSpin>(behavior, start, offset, SPLi_Spin);
            if (header.hasCollisionPlane)
                takeBehavior<SPLCollisionPlane>(behavior, start, offset, SPLi_Collide);
            if (header.hasConvergence)
                takeBehavior<SPLConvergence>(behavior, start, offset, SPLi_Converge);
        } else {
            resource->behaviors = NULL;
        }
    }
    manager->textures = (SPLTexture*)manager->alloc(manager->textureCount * sizeof(SPLTexture));
    MI_CpuFill8(manager->textures, 0, manager->textureCount * sizeof(SPLTexture));
    for (s32 i = 0; i < manager->textureCount; i++) {
        SPLTexture* texture = &manager->textures[i];
        const SPLTextureResource* resource = (const SPLTextureResource*)(start + offset);
        texture->resource = resource;
        texture->width = 1 << (resource->param.sizeS + 3);
        texture->height = 1 << (resource->param.sizeT + 3);
        texture->param = resource->param;
        offset += resource->size;
    }
}

SPLManager* SPL_Init(SPLAllocFunc alloc, u16 maxEmitters, u16 maxParticles, u16 fixPolygonID, u16 minPolygonID,
                     u16 maxPolygonID)
{
    SPLManager* manager = (SPLManager*)alloc(sizeof(SPLManager));
    MI_CpuFill8(manager, 0, sizeof(SPLManager));
    manager->maxEmitters = maxEmitters;
    manager->maxParticles = maxParticles;
    manager->minPolygonID = minPolygonID;
    manager->maxPolygonID = maxPolygonID;
    manager->nextPolygonID = manager->minPolygonID;
    manager->fixedPolygonID = fixPolygonID;
    manager->drawBackwards = false;
    manager->unk39 = 0;
    manager->alloc = alloc;
    manager->activeEmitters.count = 0;
    manager->inactiveEmitters.count = 0;
    manager->inactiveParticles.count = 0;
    manager->activeEmitters.first = NULL;
    manager->inactiveEmitters.first = NULL;
    manager->inactiveParticles.first = NULL;
    manager->polygonAttr = 0;
    manager->cycle = 0;

    SPLEmitter* emitter = (SPLEmitter*)alloc(maxEmitters * sizeof(SPLEmitter));
    MI_CpuFill8(emitter, 0, maxEmitters * sizeof(SPLEmitter));
    for (s32 i = 0; i < maxEmitters; i++)
        SPLi_PushFront(&manager->inactiveEmitters, emitter++);
    SPLParticle* particle = (SPLParticle*)alloc(maxParticles * sizeof(SPLParticle));
    MI_CpuFill8(particle, 0, maxParticles * sizeof(SPLParticle));
    for (s32 i = 0; i < maxParticles; i++)
        SPLi_PushFront(&manager->inactiveParticles, particle++);

    manager->resources = NULL;
    manager->textures = NULL;
    manager->textureCount = 0;
    manager->resourceCount = manager->textureCount;
    return manager;
}

u32 SPLi_AllocPlttVram(u32 size, bool is4Pltt)
{
    return (NNS_GfdDefaultFuncAllocPlttVram(size, is4Pltt, false) & 0xFFFF) << 3;
}

u32 SPLi_AllocTexVram(u32 size, bool is4x4)
{
    return (NNS_GfdDefaultFuncAllocTexVram(size, is4x4, false) & 0xFFFF) << 3;
}
