// itcm
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/VBlank.hpp"
#include "Title/TitleDemo.hpp"

namespace Game {

static inline void startFrame()
{
    OS_WakeupThread(&frameQueue);
    OS_WakeupThread(&vblankQueue);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void onTitleVBlank()
{
    startFrame();
    TitleDemo::instance->sky.onVBlank();
}

void onStageVBlank()
{
    startFrame();
    Stage::stageLayout->startRaster();
}

void onDefaultVBlank()
{
    startFrame();
}

}
