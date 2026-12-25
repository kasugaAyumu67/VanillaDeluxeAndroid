// ov010
#include "Player/Player.hpp"

SpinJumpState::~SpinJumpState()
{
}

SpinJumpState::SpinJumpState(fx32 force, s16 spinForce, bool triggerSFX)
{
    this->force = force;
    this->spinForce = spinForce;
    this->triggerSFX = triggerSFX;
}

SpinJumpState::SpinJumpState()
{
    force = 0;
    spinForce = 0;
    triggerSFX = true;
}

JumpState::~JumpState()
{
}

JumpState::JumpState(fx32 force, bool triggerSFX, bool noConsecutive, bool allowZeroForce, s8 variation)
{
    this->force = force;
    this->triggerSFX = triggerSFX;
    this->noConsecutive = noConsecutive;
    this->allowZeroForce = allowZeroForce;
    this->variation = variation;
}

JumpState::JumpState()
{
    force = 0;
    triggerSFX = true;
    noConsecutive = true;
    allowZeroForce = false;
    variation = 0;
}
