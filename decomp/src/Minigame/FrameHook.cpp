#include "Minigame/Display.hpp"
#include "Minigame/Fader.hpp"

namespace Minigame {

bool FrameHook::onVBlank()
{
    return true;
}

bool FrameHook::commitFrame()
{
    return true;
}

bool FrameHook::endFrame()
{
    return true;
}

bool FrameHook::beginFrame()
{
    return true;
}

void updateResetFader()
{
    if (resetFader != NULL)
        resetFader->update();
}

void updateExtraFader()
{
    if (extraFader != NULL)
        extraFader->update();
}

void updateSceneFader()
{
    if (sceneFader != NULL)
        sceneFader->update();
}

}
