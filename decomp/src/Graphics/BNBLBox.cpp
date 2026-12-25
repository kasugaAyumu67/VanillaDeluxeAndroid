#include "Graphics/UI.hpp"

s32 BNBL::Box::getAlignedY(AlignedCoordinate y, u32 height)
{
    s32 position = y.position;
    switch (y.alignment) {
    case CENTER:
        return position - (s32)(height + 1) / 2;
    case END:
        return position - height;
    }
    return position;
}

s32 BNBL::Box::getAlignedX(AlignedCoordinate x, u32 width)
{
    s32 position = x.position;
    switch (x.alignment) {
    case CENTER:
        return position - (s32)(width + 1) / 2;
    case END:
        return position - width;
    }
    return position;
}
