#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// For the stages that repeat until the player finds the right way: tells the stage's layout where such a part is (object
// 0x11D) and which places the player has to pass in it (object 0x11E), and is gone.
class LoopMarker : public StageEntity {
public:
    enum {
        SETTING_PART = 0xF,
        // Of a part
        SETTING_PART_WIDTH = 0xFF0,         // tiles, negative: to the left
        SETTING_PART_GOES_LEFT = 0x800,
        SETTING_PART_HEIGHT = 0xFF000,
        // Of a place
        SETTING_TRAP_HEIGHT = 0xF0
    };

    virtual s32 onCreate();
    virtual ~LoopMarker() {}

    static Object* constructTrap();
    static Object* constructPart();

    static const ActorProfile trapProfile;
    static const ActorProfile partProfile;
};
CHECK_SIZEOF(LoopMarker, 0x3F4);
