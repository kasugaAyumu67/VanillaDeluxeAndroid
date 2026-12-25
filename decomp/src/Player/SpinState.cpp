// ov010
#include "Player/PlayerBase.hpp"

SpinState::~SpinState()
{
}

SpinState::SpinState()
{
    radius = 0;
    rotationTimer = 0;
    unk1E = 0;
    spinning = false;
    enable = false;
}
