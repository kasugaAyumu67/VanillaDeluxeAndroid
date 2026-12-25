#include "Entity/Actor.hpp"

void Actor::setX(fx32 x)
{
    position.x = x;
}

void Actor::moveX(fx32 offset)
{
    position.x += offset;
}
