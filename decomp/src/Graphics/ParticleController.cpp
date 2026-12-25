#include "Graphics/Particle.hpp"
#include "Physics/CollisionMgr.hpp"

namespace Particle {

static inline void endParticles(SPLParticle* particle)
{
    for (; particle; particle = particle->next)
        particle->age = particle->lifeTime;
}

static inline void endParticlesOutsideLiquid(SPLParticle* particle)
{
    for (; particle; particle = particle->next) {
        if (CollisionMgr::getLiquidCollision(particle->position.x + particle->emitterPosition.x,
                                             particle->position.y + particle->emitterPosition.y, NULL, -1) == LIQUID_NONE)
            particle->age = particle->lifeTime;
    }
}

ControllerManual* ControllerManual::getHandlerController()
{
    return Handler::pHandler ? &Handler::pHandler->controllerManual : NULL;
}

bool ControllerManual::destroy(SPLEmitter* emitter, bool generate)
{
    if (generate)
        return true;
    endParticles(emitter->particles.first);
    endParticles(emitter->childParticles.first);
    return false;
}

bool ControllerManualLiquid::destroy(SPLEmitter* emitter, bool generate)
{
    SPLParticle* particle = emitter->particles.first;
    if (generate) {
        emitter->state &= ~SPL_EMITTER_STOP_EMISSION;
    } else {
        emitter->state |= SPL_EMITTER_STOP_EMISSION;
        if (particle == NULL)
            return false;
    }
    endParticlesOutsideLiquid(particle);
    return true;
}

bool ControllerLiquid::destroy(SPLEmitter* emitter, bool generate)
{
    endParticlesOutsideLiquid(emitter->particles.first);
    return Controller::destroy(emitter, generate);
}

}
