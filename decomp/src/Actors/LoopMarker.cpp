// ov054
#include "Actors/LoopMarker.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"

enum {
    OBJECT_LOOP_PART = 0x11D,
    OBJECT_LOOP_TRAP = 0x11E
};

const ActorProfile LoopMarker::trapProfile = { LoopMarker::constructTrap, OBJECT_LOOP_TRAP, 0x122, NULL };
const ActorProfile LoopMarker::partProfile = { LoopMarker::constructPart, OBJECT_LOOP_PART, 0x121, NULL };

s32 LoopMarker::onCreate()
{
    StageBox box;
    if (id == OBJECT_LOOP_PART) {
        box.bottom = -position.y;
        box.top = box.bottom - ((settings & SETTING_PART_HEIGHT) << 4);
        u8 goesLeft;
        if (!(settings & SETTING_PART_GOES_LEFT)) {
            box.left = position.x;
            box.right = position.x + ((settings & SETTING_PART_WIDTH) << 12);
            goesLeft = false;
        }
        else {
            box.right = position.x;
            box.left = position.x + (((settings & SETTING_PART_WIDTH) | ~0xFFF) << 12);
            goesLeft = true;
        }
        Stage::stageLayout->addLoopPart(box, position.x, viewID, goesLeft, settings & SETTING_PART);
    }
    else {
        box.bottom = -position.y;
        box.top = box.bottom - ((settings & SETTING_TRAP_HEIGHT) << 12);
        box.left = position.x;
        box.right = position.x + FX32(16);
        Stage::stageLayout->addLoopTrap(box, viewID, settings & SETTING_PART);
    }
    if (Stage::spawningFlags != NULL)
        *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
    return 0;
}

Object* LoopMarker::constructTrap()
{
    return new LoopMarker;
}

Object* LoopMarker::constructPart()
{
    return new LoopMarker;
}
