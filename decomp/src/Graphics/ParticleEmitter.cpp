#include "Graphics/Particle.hpp"

namespace Particle {

#define ID_BUCKET(emitterID) ((emitterID) & 0xF)

void EmitterSystem::unregisterEmitter(Emitter* emitter)
{
    Emitter* newer = emitter->newer;
    Emitter* older = emitter->older;
    if (newer)
        newer->older = older;
    else
        newestEmitters[ID_BUCKET(emitter->emitterID)] = older;
    if (older)
        older->newer = newer;
    emitter->end();
}

void EmitterSystem::registerEmitter(Emitter* emitter)
{
    Emitter*& newest = newestEmitters[ID_BUCKET(emitter->emitterID)];
    if (newest) {
        newest->newer = emitter;
        emitter->older = newest;
    }
    newest = emitter;
}

u32 EmitterSystem::startEmitter(u32 particleID, const VecFx32* position, const VecFx16* axis, const fx32* collisionY,
                                const fx16* scale, ControllerBase* controller)
{
    for (s32 i = 0; i < Handler::nMaxSystemEmitters; i++) {
        if (emitters[current].emitterID == 0) {
            lastEmitterID++;
            if (lastEmitterID == 0)
                lastEmitterID++;
            if (!emitters[current].start(lastEmitterID, particleID, position, axis, collisionY, scale, controller))
                return 0;
            registerEmitter(&emitters[current]);
            return lastEmitterID;
        }
        current = (current + 1) % Handler::nMaxSystemEmitters;
    }
    return 0;
}

Emitter* EmitterSystem::getEmitter(u32 emitterID)
{
    if (emitterID == 0)
        return NULL;
    for (Emitter* emitter = newestEmitters[ID_BUCKET(emitterID)]; emitter; emitter = emitter->older) {
        if (emitter->emitterID == emitterID)
            return emitter;
    }
    return NULL;
}

void EmitterSystem::unregisterAllEmitters()
{
    for (s32 i = 0; i < Handler::nMaxSystemEmitters; i++) {
        Emitter* emitter = &emitters[i];
        if (emitter->emitterID == 0)
            continue;
        emitter->active = false;
        unregisterEmitter(emitter);
        current = i;
    }
}

void EmitterSystem::destroyAllEmitters()
{
    for (s32 i = 0; i < Handler::nMaxSystemEmitters; i++) {
        Emitter* emitter = &emitters[i];
        if (emitter->emitterID == 0)
            continue;
        if (emitter->controller && emitter->controller->destroy(emitter->splEmitter, emitter->active))
            emitter->active = true;
        if (emitter->active == true) {
            emitter->active = false;
        } else {
            unregisterEmitter(emitter);
            current = i;
        }
    }
}

EmitterSystem::EmitterSystem()
{
    for (s32 i = 0; i < 64; i++)
        emitters[i].emitterID = 0;
    lastEmitterID = 0;
    current = 0;
    for (s32 i = 0; i < 16; i++)
        newestEmitters[i] = NULL;
}

void Emitter::end()
{
    splEmitter->state |= SPL_EMITTER_TERMINATE;
    emitterID = 0;
}

bool Emitter::start(u32 emitterID, u32 particleID, const VecFx32* position, const VecFx16* axis, const fx32* collisionY,
                    const fx16* scale, ControllerBase* controller)
{
    // Whatever the file says, this one stays until it is ended.
    SPLResourceHeader* resource = Handler::pCurSPLManager->resources[particleID].header;
    resource->flags &= ~SPL_RESOURCE_SELF_MAINTAINING;
    splEmitter = SPL_Create(Handler::pCurSPLManager, particleID, position);
    if (splEmitter == NULL)
        return false;
    resource->emitterLifeTime = 0;

    if (axis)
        splEmitter->axis = *axis;
    if (collisionY)
        splEmitter->collisionPlaneHeight = *collisionY;
    if (scale)
        splEmitter->baseScale = *scale;
    if (controller)
        controller->spawn(splEmitter);

    this->emitterID = emitterID;
    this->particleID = particleID;
    active = true;
    this->controller = controller;
    newer = NULL;
    older = NULL;
    return true;
}

}
