#pragma once

#include "Nitro/Fx.hpp"

// The round hill far behind the castle that everybody runs over at the end of the title screen's demo.
#define TITLE_HILL_X FX32(187)
#define TITLE_HILL_Y FX32(-385)
#define TITLE_HILL_RADIUS 246               // whole pixels
#define TITLE_HILL_SPEED 0x20               // an angle, each frame
#define TITLE_HILL_END 0xC000

static inline void placeOnTitleHill(VecFx32& position, s32 angle)
{
    position.x = FX_Sin(angle) * TITLE_HILL_RADIUS + TITLE_HILL_X;
    position.y = -(FX_Cos(angle) * TITLE_HILL_RADIUS - TITLE_HILL_Y);
}
