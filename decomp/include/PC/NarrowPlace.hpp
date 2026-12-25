#pragma once

#include "Game/Stage.hpp"
#include "PC/View.hpp"

// Where a view of this width begins that is wider than the place it stops at (left: that one's start). The place is in its
// middle, as far as the area goes on at both sides.
inline fx32 PC_narrowPlaceLeft(fx32 left, fx32 width, s32 playerID)
{
    fx32 first = Stage::viewSides[playerID].left;
    fx32 last = Stage::viewSides[playerID].right - width;
    if (last < first)
        return left;
    fx32 x = left - ((width - (Stage::scrollLimitRight[playerID] - left)) >> 1 & ~(FX32(1) - 1));
    return x < first ? first : x > last ? last : x;
}
