#pragma once

#include "Nitro/Os.hpp"

// The game's pace: threads sleep until the screens are redrawn, 60 times a second.
namespace Game {

extern s32 vblanksPerFrame;
extern s32 vblankCount;             // since the last frame; only counted in the minigames
extern bool waitingForFrame;        // the frame is ready
extern bool vblankInitialized;
extern OSThreadQueue frameQueue;    // threads that wait for the frame's end
extern OSThreadQueue vblankQueue;   // for the next vertical blank

void waitFrame();
void waitVBlank();
void setVBlankCount(s32 count);

// What happens at each vertical blank depends on the scene.
void initMinigameVBlank();
void onMinigameVBlank();
void setTitleVBlank();
void setStageVBlank();              // starts the DMA for the waves of water and lava
void setDefaultVBlank();
void initVBlank();
void onTitleVBlank();
void onStageVBlank();
void onDefaultVBlank();

}
