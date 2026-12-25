#pragma once

#include "Actors/HitBlock.hpp"
#include "Entity/Process.hpp"

// A block that gets a block taller each time it is hit from below, up to four: object 0x52. One kind shrinks back when
// nobody hits it for a while, the other becomes four used blocks when it is full.
class GrowingBlock : public HitBlockBase {
public:
    typedef bool (GrowingBlock::*StateFunction)();

    enum Kind {
        KIND_SHRINKS
    };

    enum { SETTING_KIND = 0xF };
    enum { GROWTH_MAX = 3 };                // in blocks

    Collider collider;
    ColliderInfo colliderInfo;
    Vec3 colliderScale;
    const StateFunction* updateFunction;
    fx32 growth;                            // how much taller than one block
    fx32 startY;
    fx32 unk4C0;
    fx32 unk4C4;
    s32 kind;                               // Kind
    s32 shrinkTimer;                        // until it shrinks
    u16 targetGrowth;                       // in blocks
    u16 lastGrowth;                         // before the hit
    u8 unk4D4[2];
    u8 picture;                             // from the first of its pictures
    u8 hitterID;                            // the player below
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~GrowingBlock() {}
    virtual bool updateMain();

    bool waitState();
    bool growState();
    bool restState();
    void updateCollider();
    bool updateHits();                      // always false

    bool updateState();
    bool switchState(const StateFunction& function);

    static Object* construct();

    static const StateFunction restFunction;
    static const StateFunction waitFunction;
    static const StateFunction growFunction;
    static const fx32 growths[GROWTH_MAX + 1];
    static const ActorProfile profile;

private:
    void stretch();
    void finishGrowing();
};
CHECK_SIZEOF(GrowingBlock, 0x4DC);
