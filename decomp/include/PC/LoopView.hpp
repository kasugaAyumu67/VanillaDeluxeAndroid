#pragma once

#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"

// In a part that the player goes through again and again, a wide view shows the part's start behind its end or its end in front of
// its start (pc/screen/level.cpp). What the level has at such a place isn't there then.
inline bool PC_behindLoop(fx32 x)
{
    u8 number = StageLayout::currentLoops[0];
    if (number == 0)
        return false;
    const StageLayout& layout = *Stage::stageLayout;
    const LoopPart& part = layout.loops[layout.viewIDs[0]].parts[number - 1];
    if (StageLayout::loopRepeats[0] != 0)
        return x > part.box.right;
    return part.cameBack == 1 && x < part.startX;
}
