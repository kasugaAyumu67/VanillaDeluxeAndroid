#include "Nitro/SplInternal.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

void SPL_Emit(SPLManager* manager, SPLEmitter* emitter)
{
    SPLi_EmitFrom(manager, emitter, &manager->inactiveParticles);
}

SPLEmitter* SPL_CreateWithInitialize(SPLManager* manager, s32 resourceID, const VecFx32* position, void* arg,
                                     SPLInitializeFunc initialize)
{
    SPLEmitter* emitter = NULL;
    if (manager->inactiveEmitters.first != NULL) {
        emitter = SPLi_PopFront(&manager->inactiveEmitters);
        SPLi_InitEmitter(emitter, &manager->resources[resourceID], position);
        if (initialize != NULL)
            initialize(emitter, arg);
        SPLi_PushFront(&manager->activeEmitters, emitter);
        if (emitter->resource->header->selfMaintaining)
            emitter = NULL;
    }
    return emitter;
}

SPLEmitter* SPL_Create(SPLManager* manager, s32 resourceID, const VecFx32* position)
{
    SPLEmitter* emitter = NULL;
    if (manager->inactiveEmitters.first != NULL) {
        emitter = SPLi_PopFront(&manager->inactiveEmitters);
        SPLi_InitEmitter(emitter, &manager->resources[resourceID], position);
        SPLi_PushFront(&manager->activeEmitters, emitter);
        if (emitter->resource->header->selfMaintaining)
            emitter = NULL;
    }
    return emitter;
}

void SPL_Draw(SPLManager* manager, const MtxFx43* viewMatrix)
{
    G3X_AlphaBlend(true);
    manager->viewMatrix = viewMatrix;
#ifdef NSMB_PC
    PC_tagHeld = true;
#endif
    if (!manager->drawBackwards) {
        for (SPLEmitter* emitter = manager->activeEmitters.first; emitter != NULL; emitter = emitter->next) {
            manager->currentEmitter = emitter;
            if (!(emitter->state & SPL_EMITTER_STOP_DRAW))
                SPLi_DrawEmitter(manager);
        }
    } else {
        for (SPLEmitter* emitter = manager->activeEmitters.last; emitter != NULL; emitter = emitter->prev) {
            manager->currentEmitter = emitter;
            if (!(emitter->state & SPL_EMITTER_STOP_DRAW))
                SPLi_DrawEmitter(manager);
        }
    }
#ifdef NSMB_PC
    PC_tagHeld = false;
#endif
}

static inline bool isOver(const SPLEmitter* emitter, const SPLResourceHeader* header)
{
    if (header->selfMaintaining && header->emitterLifeTime != 0 && emitter->state & SPL_EMITTER_STARTED
        && emitter->age > header->emitterLifeTime)
        return true;
    return emitter->state & SPL_EMITTER_TERMINATE;
}

void SPL_Calc(SPLManager* manager)
{
    SPLEmitter* next;
    for (SPLEmitter* emitter = manager->activeEmitters.first; emitter != NULL; emitter = next) {
        SPLResourceHeader* header = emitter->resource->header;
        next = emitter->next;
        if (!(emitter->state & SPL_EMITTER_STARTED) && emitter->age >= header->startDelay) {
            emitter->state |= SPL_EMITTER_STARTED;
            emitter->age = 0;
        }
        if (!(emitter->state & SPL_EMITTER_STOP_CALC)) {
            if (emitter->updateCycle == 0 || manager->cycle == emitter->updateCycle - 1)
                SPLi_CalcEmitter(manager, emitter);
        }
        if (isOver(emitter, header) && emitter->particles.count == 0 && emitter->childParticles.count == 0)
            SPLi_PushFront(&manager->inactiveEmitters, SPLi_Remove(&manager->activeEmitters, emitter));
    }
    manager->cycle++;
    if (manager->cycle > 1)
        manager->cycle = 0;
}

bool SPL_LoadTexPlttByVRAMManager(SPLManager* manager)
{
    return SPL_LoadTexPlttByCallbackFunction(manager, SPLi_AllocPlttVram);
}

bool SPL_LoadTexByVRAMManager(SPLManager* manager)
{
    return SPL_LoadTexByCallbackFunction(manager, SPLi_AllocTexVram);
}
