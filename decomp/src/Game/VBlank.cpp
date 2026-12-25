#include "Game/VBlank.hpp"
#include "Game/Game.hpp"
#include "Minigame/Display.hpp"

namespace Game {

s32 vblanksPerFrame = 1;

bool vblankInitialized;
bool waitingForFrame;
s32 vblankCount;
void (*vblankCallback)();
OSThreadQueue frameQueue;
OSThreadQueue vblankQueue;

static inline void initQueues()
{
    OS_InitThreadQueue(&vblankQueue);
    OS_InitThreadQueue(&frameQueue);
}

static inline void setVBlankFunction(void (*function)())
{
    OS_DisableInterrupts_IrqAndFiq();
    OS_SetIrqFunction(OS_IE_V_BLANK, function);
    OS_EnableInterrupts_IrqAndFiq();
}

void waitVBlankIntr()
{
    waitingForFrame = true;
    OS_EnableIrqMask(OS_IE_V_BLANK);
    waitFrame();
    waitingForFrame = false;
    if (vblankCallback != NULL)
        vblankCallback();
}

void waitFrame()
{
    OS_SleepThread(&frameQueue);
}

void waitVBlank()
{
    OS_SleepThread(&vblankQueue);
}

void setVBlankCount(s32 count)
{
    vblankCount = count;
}

void initMinigameVBlank()
{
    vblankCallback = NULL;
    initQueues();
    OS_SetIrqFunction(OS_IE_V_BLANK, onMinigameVBlank);
    vblankInitialized = true;
}

void onMinigameVBlank()
{
    vblankCount++;
    if (vblankCount >= vblanksPerFrame && waitingForFrame) {
        OS_WakeupThread(&frameQueue);
        vblankCount = 0;
        Minigame::commitFrame();
    }
    OS_WakeupThread(&vblankQueue);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
    Minigame::onVBlank();
}

void setTitleVBlank()
{
    setVBlankFunction(onTitleVBlank);
}

void setStageVBlank()
{
    setVBlankFunction(onStageVBlank);
}

void setDefaultVBlank()
{
    setVBlankFunction(onDefaultVBlank);
}

void initVBlank()
{
    vblankCallback = NULL;
    initQueues();
    OS_SetIrqFunction(OS_IE_V_BLANK, onDefaultVBlank);
    vblankInitialized = true;
}

}
