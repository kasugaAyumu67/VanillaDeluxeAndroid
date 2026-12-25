#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// A block that nobody sees until a player jumps against it from below. It can wait for another tile to be gone. Object
// 0x10C.
class HiddenBlock : public StageEntity {
public:
    typedef bool (HiddenBlock::*State)();

    const State* state;
    u32 unk3F8;                     // the lowest four bits of its settings, not used
    u32 tileDistanceX;              // the other tile, in tiles from it: it waits when one of them isn't 0
    u32 tileOnRight;
    u32 tileDistanceY;
    u32 tileIsBelow;
    u16 hit;                        // in this frame
    u16 timer;                      // until the next hit
    u8 waits;
    s8 step;                        // -1: the state ends

    virtual s32 onCreate();
    virtual ~HiddenBlock();
    virtual bool updateMain();

    bool updateState();
    bool switchState(const State& newState);
    bool mainState();
    bool isTileGone();

    static void hitCallback(ActiveCollider& self, ActiveCollider& other);

    static Object* construct();

    static const AcConfig acConfig;
    static State main;
    static const ActorProfile profile;
};
CHECK_SIZEOF(HiddenBlock, 0x414);
