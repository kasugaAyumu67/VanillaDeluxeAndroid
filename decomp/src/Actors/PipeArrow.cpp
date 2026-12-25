// ov117
#include "Actors/PipeArrow.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteFiles.hpp"

enum { PICTURE_FILES = 0x18 };              // for OAM::loadFilesToVRAM()

enum { LAYER = 3 };                         // of the sprites

const u8 PipeArrow::priorities[4] = { OAM::PRIORITY_0, OAM::PRIORITY_1, OAM::PRIORITY_2, OAM::PRIORITY_3 };
const u8 PipeArrow::pictures[8] = { 0, 4, 2, 6, 1, 7, 3, 5 };

const ActorProfile PipeArrow::profile = { PipeArrow::construct, 0x7D, 0xB6, PipeArrow::loadResources };

s32 PipeArrow::onDestroy()
{
    return 1;
}

void PipeArrow::onCleanupResources()
{
}

bool PipeArrow::loadResources()
{
    OAM::loadFilesToVRAM(PICTURE_FILES);
    return true;
}

s32 PipeArrow::onRender()
{
    Vec2 size(FX32(1), FX32(1));
    const GXOamAttr* picture = SpriteFiles::pipeArrowPictures[pictures[settings >> SETTING_DIRECTION_SHIFT & 7]];
    OAM::drawSprite(picture, position.x, position.y, (OAM::Flags)spriteFlags, 0, LAYER, &size, angle, NULL,
                    OAM::SETTINGS_NONE);
    return 1;
}

bool PipeArrow::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 PipeArrow::onCreate()
{
    spriteFlags = priorities[settings >> SETTING_PRIORITY_SHIFT & 3];
    activeSize.x = 256;
    activeSize.y = 96;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 0;
    renderSize.y = 0;
    return 1;
}

bool PipeArrow::updateState(void* arg)
{
    if (!isSet(updateFunction))
        return true;
    return (this->*updateFunction)(arg);
}

Object* PipeArrow::construct()
{
    return new PipeArrow;
}
