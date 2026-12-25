#include "Minigame/Display.hpp"

namespace Minigame {

const u8 spriteWidths[3][4] = {
    { 8, 16, 32, 64 },
    { 16, 32, 32, 64 },
    { 8, 8, 16, 32 }
};

const u8 spriteHeights[3][4] = {
    { 8, 16, 32, 64 },
    { 8, 8, 16, 32 },
    { 16, 32, 32, 64 }
};

u8 getSpriteHeight(s32 shape, s32 size)
{
    return spriteHeights[shape][size];
}

u8 getSpriteWidth(s32 shape, s32 size)
{
    return spriteWidths[shape][size];
}

}
