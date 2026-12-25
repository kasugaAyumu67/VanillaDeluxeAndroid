#include "Graphics/UI.hpp"

s16 BNBL::getBox(s32 x, s32 y)
{
    const Box* box = getBoxes();
    for (s32 i = 0; i < getBoxCount(); i++, box++) {
        if (box->contains(x, y))
            return i;
    }
    return -1;
}

u16 BNBL::getBoxCount()
{
    return header.boxCount;
}
