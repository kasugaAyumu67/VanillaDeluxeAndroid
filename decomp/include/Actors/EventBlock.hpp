#pragma once

#include "Actors/HitBlock.hpp"
#include "Entity/Process.hpp"

// A block that turns its event on and off with each hit. Object 0x56.
class EventBlock : public HitBlockBase {
public:
    typedef bool (EventBlock::*StateFunction)();

    Collider collider;
    const StateFunction* updateFunction;
    EventMask switchedEvent;
    Vec3 colliderScale;
    u16 eventID;                            // from 0
    u16 eventOn;
    u16 pressed;
    u8 unk4AA;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~EventBlock() {}

    void updateEventOn();
    void finish();                          // the jump
    void toggleEvent();
    bool updateHits();                      // true when somebody hit it

    bool updateState();
    bool switchState(const StateFunction& function);
    bool downState();
    bool upState();
    bool waitState();

    static Object* construct();

    static const StateFunction downFunction;
    static const StateFunction upFunction;
    static const StateFunction waitFunction;
    static const u8 pictures[2];            // of Stage::anmTilesOamTable, by pressed
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(EventBlock, 0x4AC);
