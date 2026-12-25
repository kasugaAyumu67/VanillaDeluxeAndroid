// ov010
#include "Actors/Actor22.hpp"

const ActorProfile Actor22::profile = { Actor22::construct, 0x16, 0x1D, NULL };

Object* Actor22::construct()
{
    return new Actor22;
}

Actor22::~Actor22()
{
}
