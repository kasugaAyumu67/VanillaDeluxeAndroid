#pragma once

#include "Types.hpp"

// Things only touch others of their own layer: a stage's fences have two sides.
enum CollisionLayer {
    LAYER_FRONT,
    LAYER_BACK,
    LAYER_ANY = 0xFF
};

inline bool isSameLayer(u8 a, u8 b)
{
    return a == b || a == LAYER_ANY || b == LAYER_ANY;
}
