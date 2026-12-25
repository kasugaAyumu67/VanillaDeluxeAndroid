#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// A small arrow in a pipe that shows the way: object 0x7D.
class PipeArrow : public StageEntity {
public:
    typedef bool (PipeArrow::*StateFunction)(void* arg);

    enum Setting {
        SETTING_DIRECTION_SHIFT = 24,       // three bits: clockwise from up
        SETTING_PRIORITY_SHIFT = 28         // two bits
    };

    StateFunction updateFunction;           // nothing sets it
    u32 unk3FC[2];
    u8 spriteFlags;                         // OAM::Flags
    u16 angle;                              // always 0
    u32 unk408;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~PipeArrow() {}
    virtual bool updateMain();

    bool updateState(void* arg);

    static bool loadResources();
    static Object* construct();

    static const u8 priorities[4];
    static const u8 pictures[8];            // indices of SpriteFiles::pipeArrowPictures
    static const ActorProfile profile;
};
CHECK_SIZEOF(PipeArrow, 0x40C);

inline bool isSet(const PipeArrow::StateFunction& function) { return *(const u32*)&function != 0; }
