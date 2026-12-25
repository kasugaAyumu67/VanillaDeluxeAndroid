#pragma once

#include "Minigame/Program.hpp"
#include "Nitro/G3d.hpp"

// ov127: the video memory for the games' textures and their palettes, which nobody frees again: initTextureMemory() starts
// over with each game (Minigame/Program.hpp has it and the functions for particles and other textures).
namespace Minigame {

void onTextureMemoryError();            // does nothing; the program stops then

// For textures of 4x4 blocks, which have half of their size in the second bank.
void allocateBlockTextureMemory(u32* address, u32* indexAddress, u32 size);

// For G3D, which asks these for every texture and palette it loads (NNS_GfdDefaultFuncAllocTexVram); keys as it wants them.
u32 allocateTextureKey(u32 size, BOOL is4x4, u32 fromStart);
u32 allocatePaletteKey(u32 size, BOOL is4Pltt, u32 fromStart);

}
