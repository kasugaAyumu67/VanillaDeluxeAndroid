#include "Graphics/Particle.hpp"

namespace Particle {

bool Controller::destroy(SPLEmitter* emitter, bool generate)
{
    emissionFraction = emitter->emissionFraction;
    return true;
}

void Controller::spawn(SPLEmitter* emitter)
{
    emitter->state |= SPL_EMITTER_STOP_EMISSION;
    emitter->emissionFraction = emissionFraction;
    SPL_Emit(Handler::pCurSPLManager, emitter);
}

Controller::Controller()
    : emissionFraction(0)
{
}

bool ControllerBase::destroy(SPLEmitter* emitter, bool generate)
{
    return true;
}

void ControllerBase::spawn(SPLEmitter* emitter)
{
}

}
